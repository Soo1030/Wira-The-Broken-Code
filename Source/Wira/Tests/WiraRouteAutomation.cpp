#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "AI/WiraEnemyCharacter.h"
#include "Combat/WiraCombatComponent.h"
#include "Combat/WiraRifleLocker.h"
#include "Game/WiraProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Tests/WiraPoseCapture.h"
#include "Tests/WiraFeelReview.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Interaction/WiraLevelPortal.h"
#include "Interaction/WiraFieldNode.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Camera/CameraActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Characters/WiraCharacter.h"
#include "Characters/WiraVRCharacter.h"
#include "Components/WidgetInteractionComponent.h"
#include "Components/BoxComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraGuidance.h"
#include "Game/WiraMissionSetup.h"
#include "InputKeyEventArgs.h"
#include "Interaction/WiraPuzzleGateway.h"
#include "Interaction/WiraPuzzleRoom.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "UI/WiraGamePanel.h"
#include "UI/WiraPlayerController.h"
#include "UI/WiraRoomHUD.h"

#include "Tests/WiraXRFlow.h"
namespace WiraRoute
{
static bool HasText(UWorld* World, TSubclassOf<UUserWidget> Class, const FString& Fragment)
{
    if(FWiraXRFlow::Requested())
        if(auto* X=Cast<AWiraVRCharacter>(World->GetFirstPlayerController()->GetPawn()))return FWiraXRFlow::Read(X,Class,Fragment);
    TArray<UUserWidget*> Found;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Found,Class);
    if(Found.Num()!=1 || !Found[0]->WidgetTree || Found[0]->GetRenderOpacity()<=0) return false;
    TArray<UWidget*> Widgets;
    Found[0]->WidgetTree->GetAllWidgets(Widgets);
    for(auto* Widget:Widgets)
        if(auto* Text=Cast<UTextBlock>(Widget); Text && Text->IsVisible() && Text->GetText().ToString().Contains(Fragment)) return true;
    return false;
}

// Use Slate and the local player's input stack. Navigation is read-only and
// supplies waypoints only. No direct gameplay callbacks, placement or aim setters.
static bool Click(UWorld* World,const FString& Label)
{
    if(FWiraXRFlow::Requested())
        if(auto* X=Cast<AWiraVRCharacter>(World->GetFirstPlayerController()->GetPawn()))return FWiraXRFlow::Click(X,Label);
    TArray<UUserWidget*> Found;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Found,UWiraGamePanel::StaticClass());
    if(Found.Num()!=1 || !Found[0]->WidgetTree)return false;
    TArray<UWidget*> Widgets;
    Found[0]->WidgetTree->GetAllWidgets(Widgets);
    auto& App=FSlateApplication::Get();
    for(auto* W:Widgets)
    {
        auto* B=Cast<UWiraMenuButton>(W);
        if(!B || !B->GetIsEnabled())continue;
        auto* Caption=Cast<UTextBlock>(B->GetContent());
        if(!Caption || Caption->GetText().ToString()!=Label)continue;
        FWidgetPath Path;
        if(!App.GeneratePathToWidgetUnchecked(B->TakeWidget(),Path))continue;
        const auto& G=B->GetCachedGeometry();
        if(G.GetLocalSize().X<1)continue;
        const FVector2D XY=G.GetAbsolutePositionAtCoordinates(FVector2D(.5,.5));
        const TSet<FKey> Pressed{EKeys::LeftMouseButton},Released;
        FPointerEvent Down(0,XY,XY,Pressed,EKeys::LeftMouseButton,0,FModifierKeysState());
        FPointerEvent Up(0,XY,XY,Released,EKeys::LeftMouseButton,0,FModifierKeysState());
        const FWidgetPath Hit=App.LocateWindowUnderMouse(XY,{Path.GetWindow()},false,0);
        if(!Hit.IsValid() || !Hit.ContainsWidget(&B->TakeWidget().Get()))continue;
        FPointerEvent Move(0,XY,XY-FVector2D(4,2),Released,EKeys::Invalid,0,FModifierKeysState());
        App.RoutePointerMoveEvent(Hit,Move,false);
        App.RoutePointerDownEvent(Hit,Down);
        App.RoutePointerUpEvent(Hit,Up);
        UE_LOG(LogTemp,Display,TEXT("WALK_CLICK %s %s"),*Label,*XY.ToString());
        return true;
    }
    return false;
}

class FRoute : public IAutomationLatentCommand
{
    enum class EStep { Menu,Start,Pause,Resume,Street,Engage,Pad,Read,Panel,Hint,Press,Return,Loot,Exit,Travel,Finish,MenuAgain,Locked,Back,Explore,Reopen,CheckRetry,Survey,PowerView,FarStreet,FreeLook,
        Focus,LookAway,Inspect,Verify,LeaveScan,PowerScan,PowerOff,EarlyReturn,Obstruction,PauseScan,BlindPad,Repaired,Wide,Online,Rearm,TowerWalk,Drop,LoseVIP,DuelVIP,Ending };
    bool VIPRetried=false,SawPalm=false,SawAim=false,SawShield=false,SawBreak=false,SawOverload=false,SawFall=false,SawDissolve=false;
    float CollapseTime=0;
    FVector DodgeOrigin=FVector::ZeroVector;
    bool bStepping=false,bStepLeft=false;
    // Run only on the engine template in an isolated -game process. No map is authored or saved.
    const bool Lab=FParse::Param(FCommandLine::Get(),TEXT("WiraCodexLab"));
    bool SpawnLab(UWorld* W,int K)
    {
        if(W->GetOutermost()->GetName()!=TEXT("/Engine/Maps/Templates/Template_Default") || K<6 || K>8)return false;
        auto* Palette=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Rooms06/M_WiraPalette.M_WiraPalette"));
        if(!Palette)return false;
        if(K==6)
        {
            for(TActorIterator<AWiraMissionSetup> It(W);It;++It)return false;
            auto* LabSetup=W->SpawnActor<AWiraMissionSetup>();
            if(!LabSetup)return false;
            LabSetup->ConfigureCollectionStage(3);
        }
        const FVector Start=Pawn->GetActorLocation()-FVector(0,0,Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        const FTransform PadT(Start+FVector(425,(K-7)*480,0)),RoomT(FVector(2400*(K-6),1900,15500));
        const FTransform PanelT(FRotator(0,180,0),RoomT.GetLocation()+FVector(350,0,145));
        const FTransform ItemT(Start+FVector(400,K*45,85));
        auto* Item=W->SpawnActorDeferred<AWiraEvidencePickup>(AWiraEvidencePickup::StaticClass(),ItemT);
        if(!Item)return false;
        Item->CodexID=FName(*FString::Printf(TEXT("LabSphere_%d"),K));
        Item->CollectibleKind=EWiraCollectibleKind::CodexSphere;
        Item->bStartLocked=true;Item->bHideWhileLocked=true;
        Item->FallbackMaterial=Palette;
        Item->FinishSpawning(ItemT);
        auto* Chamber=W->SpawnActorDeferred<AWiraPuzzleRoom>(AWiraPuzzleRoom::StaticClass(),RoomT);
        auto* Door=W->SpawnActorDeferred<AWiraPuzzleGateway>(AWiraPuzzleGateway::StaticClass(),PadT);
        auto* Panel=W->SpawnActorDeferred<AWiraPuzzleStation>(AWiraPuzzleStation::StaticClass(),PanelT);
        if(!Chamber || !Door || !Panel)return false;
        Door->Station=Chamber->Station=Panel;
        Door->Room=Chamber;Door->EntranceNumber=K-5;
        Door->ReturnPoint=W->SpawnActor<ATargetPoint>(Start,FRotator::ZeroRotator);
        Door->CollectionStage=Chamber->CollectionStage=3;
        Door->PaletteMaterial=Chamber->PaletteMaterial=Panel->PaletteMaterial=Palette;
        const TCHAR* Titles[]={TEXT("FIREWALL"),TEXT("SIGNAL MEMORY"),TEXT("INTEGRITY")};
        Chamber->RoomTitle=FText::FromString(Titles[K-6]);
        Panel->PuzzleKind=EWiraPuzzleKind(K);
        Panel->Reward=Item;Panel->SessionGateway=Door;
        Panel->FinishSpawning(PanelT);
        Chamber->FinishSpawning(RoomT);
        Door->FinishSpawning(PadT);
        Kind=K;Gate=Door;
        UE_LOG(LogTemp,Display,TEXT("HOLO_LAB kind=%d spawn=%s"),K,*Start.ToString());
        Go(EStep::Pad);
        return true;
    }
    const bool MeasureBoards=FParse::Param(FCommandLine::Get(),TEXT("WiraBoardBench"));
    const bool MarketOnly=FParse::Param(FCommandLine::Get(),TEXT("WiraMarketProbe"));
    double SampleTime=0,PreviousFrame=0;
    TArray<double> Samples;
    int LastProfile=-1,PhotoClue=-1,Reading=0,Documented=-1;
    bool FirstFocus=false,PulsePhoto=false;
    int RangeProbe=0;
    void CheckLighting(UWorld* W,int K)
    {
        UE_LOG(LogTemp,Display,TEXT("HOLO_LIGHT map=%s board=%d unbuilt=%u"),*W->GetMapName(),K,W->NumLightingUnbuiltObjects);
        if(W->NumLightingUnbuiltObjects>0 && K<1)GEngine->Exec(W,TEXT("DumpUnbuiltLightInteractions"));
    }
    const bool BayQA=FParse::Param(FCommandLine::Get(),TEXT("WiraBayQA"));
    bool CodeExit=false,CodePaused=false,SignalSeen=false,SignalDone=false,BearingSeen=false;
    int32 LastBay=-1,ShotIndex=0,WallShot=-1,MarketCode=0,BeforeExit=0;
    double PhotoAt=0;
    TWeakObjectPtr<ACameraActor> BayCamera;
    static int32 ReadMarket(AWiraPuzzleStation* Panel)
    {
        const auto& T=Panel->GuideState().Target;
        return 100*T[0]+10*T[1]+T[2];
    }
    bool SignsMatch(AWiraPuzzleGateway* Door)
    {
        if(!Door || !Door->Room || Door->Room->Clues.Num()!=3 || MarketCode!=ReadMarket(Door->Station))return false;
        int Seen=0;
        for(auto Sign:Door->Room->Clues)
        {
            if(!Sign || Sign->Station!=Door->Station || !FMath::IsWithinInclusive(Sign->ClueIndex,0,2))return false;
            auto* Text=Cast<UTextRenderComponent>(Sign->GetDefaultSubobjectByName(TEXT("ClueText")));
            if(!Text || !Text->Text.ToString().StartsWith(Door->Station->ClueLine(Sign->ClueIndex)))return false;
            const bool Saved=(Door->Station->GuideState().Clues&(1u<<Sign->ClueIndex))!=0;
            const TCHAR* Field[]={TEXT("STALL"),TEXT("STAFF"),TEXT("CRATES")};
            const FString Expected=FString::Printf(TEXT("%d   /   %s   %s"),Sign->ClueIndex+1,Field[Sign->ClueIndex],
                Saved?*FString::FromInt(Door->Station->GuideState().Target[Sign->ClueIndex]):TEXT("ENCRYPTED"));
            if(!Text->Text.ToString().StartsWith(Expected))return false;
            Seen|=1<<Sign->ClueIndex;
        }
        return Seen==7;
    }
    int32 ProbeLeg=0;
    int32 FileIndex=0,GateFrame=0;
    bool FeederViewed=false;
    const bool PadProbe=FParse::Param(FCommandLine::Get(),TEXT("WiraPadProbe"));
    FVector ViewSite(const AWiraFieldNode* File,bool Wide=false) const
    {
        if(Stage==0 && FileIndex==1 && PadProbe && !File->DisplayOnline())return File->Gateway->GetActorLocation();
        if(Stage==2 && FileIndex==1 && Wide)return FVector(-1435,2430,90);
        if(Stage==2 && FileIndex==2 && Wide)return FVector(-1024,3030,90);
        if(Stage==1 && FileIndex==1 && !Wide && !File->DisplayOnline())return FVector(81,1445,115);
        if(Stage==1 && FileIndex==0 && Wide)return FVector(16,1770,115);
        if(Stage==1 && FileIndex==1 && Wide)return FVector(120,1070,115);
        if(Stage==2 && FileIndex==0 && Wide)return FVector(-1060,1150,90);
        if(Stage==3 && Wide)return File->GetActorLocation()+File->GetActorForwardVector()*262.;
        const double Range=Wide?363.:!Stage?127.:Stage==2 && FileIndex==1?195.:181.;
        return File->GetActorLocation()+File->GetActorForwardVector()*Range;
    }
    FVector ViewAt(const AWiraFieldNode* File,bool Wide=false) const
    {
        FVector TargetPoint=File->ScanPoint();
        if(Wide)
        {
            if(Stage==2 && FileIndex==1)TargetPoint+=FVector(0,145,98);
            else if(Stage==1 && FileIndex==1)TargetPoint+=FVector(0,156,121);
            else if(Stage==2 && FileIndex==0)TargetPoint.Z+=89;
            else TargetPoint.Z+=40;
        }
        return TargetPoint;
    }
    bool TowerRetry=false;
    bool DisruptionSeen=false,AlertSeen=false,TowerCuffs=false;
    const bool DodgeDevice=FParse::Param(FCommandLine::Get(),TEXT("WiraDodgeDevice"));
    bool LeavingDevice=false,OutsideDevice=false;
    float DeviceHP=0;
    FVector DevicePoint=FVector::ZeroVector;
    FRotator SpawnView=FRotator::ZeroRotator;
    FRotator AwayView=FRotator::ZeroRotator;
    float PausedFraction=0;
    bool Interrupted=false,ProgressSeen=false,Identified=false,EarlyExitTested=false;
    double SampleStart=0;
    uint64 SampleFrame=0;
    bool PowerRetried=false;
    TWeakObjectPtr<ACameraActor> SurveyCamera;
    EStep Step=EStep::Menu;
    int32 Stage=-1,Leg=0,Kind=-1,Index=0,Tier=0;
    double Since=FPlatformTime::Seconds(),NextLog=0,LastUse=0,NextNav=0;
    TWeakObjectPtr<UWorld> LastWorld;
    TWeakObjectPtr<AWiraPuzzleGateway> Gate;
    TWeakObjectPtr<AWiraEnemyCharacter> Target;
    TArray<int32> Buttons;
    TSet<FKey> Held;
    FVector Waypoint=FVector::ZeroVector,Goal=FVector::ZeroVector;
    bool Waiting=false,Jumped=false,Reopened=false,Retried=false,ReminderSeen=false;
    const bool Reverse=FParse::Param(FCommandLine::Get(),TEXT("WiraCodexFirst"));
    const bool Duel=FParse::Param(FCommandLine::Get(),TEXT("WiraDuel"));
    FWiraPoseCapture DuelTake;
    FWiraFeelReview Review;
    TWeakObjectPtr<ACameraActor> RideCamera;
    bool SawCharge=false,WasRiding=false,WasMoving=false,WasBraking=false,Incoming=false;
    int TestRounds=0; float HPAtTell=0;double LastImpact=0;
    TSet<FString> CombatCaptures;
    const bool RetryTest=FParse::Param(FCommandLine::Get(),TEXT("WiraRetryTest"));
    uint32 Before=0;
    FAutomationTestBase* Test;
    AWiraPlayerController* PC=nullptr;
    AWiraCharacter* Pawn=nullptr;
    AWiraVRCharacter* XR=nullptr;
    int32 PunchStep=0;
    double StrikeAt=0;
    int32 ExtraHits=0;
    float BeforeKick=0;
    float TrainingHP=-1;
    double TrainingHitAt=0;
    bool StepAway=false;
    bool EvadingVoltage=false;
    FVector VoltageStart=FVector::ZeroVector;
    float VoltageStartHealth=0;
    void Hold(FKey K,bool Down)
    {
        if(Held.Contains(K)==Down)return;
        if(Down)Held.Add(K);else Held.Remove(K);
        if(XR && K!=EKeys::P){FWiraXRFlow::Key(XR,K,Down);return;}
        PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    }
    void Tap(FKey K){Hold(K,true);Hold(K,false);LastUse=FPlatformTime::Seconds();}
    void Stop()
    {
        for(FKey K:Held.Array())Hold(K,false);
    }
    void Go(EStep To)
    {
        Stop();
        Step=To;Since=FPlatformTime::Seconds();
        NextNav=0;Waiting=false;
        UE_LOG(LogTemp,Display,TEXT("WALK_STEP map=%d step=%d puzzle=%d leg=%d pos=%s"),Stage,int32(Step),Kind,Leg,*Pawn->GetActorLocation().ToString());
    }
    bool Fail(const FString& Msg)
    {
        Test->AddError(FString::Printf(TEXT("WALK_FAIL %s map=%d step=%d puzzle=%d index=%d leg=%d goal=%s"),*Msg,Stage,int32(Step),Kind,Index,Leg,*Goal.ToString()));
        return true;
    }
    void Shot(const TCHAR* Name)
    {
        if(FApp::CanEverRender())FScreenshotRequest::RequestScreenshot(Name,true,true);
    }
    void FileShot(const TCHAR* Name)
    {
        Shot(*FString::Printf(TEXT("Case%s%d_%d"),Name,Stage,FileIndex));
    }
    // Measure elapsed wall time across whole frames, not simulated delta time.
    // Sample only the untouched opening scene, between camera settling and capture.
    bool SampleScene(double Now,bool Active)
    {
        if(!FApp::CanEverRender())return true;
        if(SampleStart==0){SampleStart=Now;SampleFrame=GFrameCounter;return false;}
        const double Duration=Now-SampleStart;
        if(Duration<1.5)return false;
        const uint64 Frames=GFrameCounter-SampleFrame;
        if(Frames>0)
            UE_LOG(LogTemp,Display,TEXT("DETECTIVE_SAMPLE stage=%d active=%d frames=%llu seconds=%.4f mean_ms=%.3f"),
                Stage,int32(Active),Frames,Duration,1000.*Duration/Frames);
        SampleStart=0;
        return true;
    }
    bool Look(const FRotator& Desired,double Tolerance)
    {
        auto Delta=(Desired-PC->GetControlRotation()).GetNormalized();
        if(XR)
        {
            PC->SetControlRotation(Desired);
            FWiraXRFlow::Pose(XR,Desired);
            return FMath::Abs(Delta.Yaw)<Tolerance && FMath::Abs(Delta.Pitch)<Tolerance;
        }
        auto Axis=[this](FKey K,double D)
        {
            if(FMath::Abs(D)>.18)
                PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,K,float(FMath::Clamp(D*3.0,-81.,81.)),PC->GetWorld()->GetDeltaSeconds(),1,FPlatformTime::Cycles64()));
        };
        Axis(EKeys::MouseX,Delta.Yaw);
        Axis(EKeys::MouseY,Delta.Pitch);
        return FMath::Abs(Delta.Yaw)<Tolerance && FMath::Abs(Delta.Pitch)<Tolerance;
    }
    bool Aim(FVector At,double Tolerance=1.0)
    {
        FVector Eye;FRotator View;
        PC->GetPlayerViewPoint(Eye,View);
        return Look((At-Eye).Rotation(),Tolerance);
    }
    bool Walk(FVector To,double Radius,bool Nav=false,bool Sprint=false)
    {
        const FVector Here=Pawn->GetActorLocation();
        const double Distance=FVector::Dist2D(Here,To);
        if(Distance<Radius){Stop();return true;}
        const double Now=FPlatformTime::Seconds();
        if(!Nav || Now>NextNav || FVector::Dist2D(Goal,To)>70 || FVector::Dist2D(Here,Waypoint)<35)
        {
            Goal=Waypoint=To;
            NextNav=Now+.28;
            if(Nav && Distance>155)
            {
                auto* W=PC->GetWorld();
                auto* N=FNavigationSystem::GetCurrent<UNavigationSystemV1>(W);
                FNavLocation End;
                if(N && N->ProjectPointToNavigation(To,End,FVector(105,105,270)))
                    if(auto* Path=UNavigationSystemV1::FindPathToLocationSynchronously(W,Here,End.Location,Pawn))
                        if(Path->IsValid() && !Path->IsPartial())
                            for(auto Point:Path->PathPoints)
                                if(FVector::Dist2D(Here,Point)>39){Waypoint=Point;break;}
            }
        }
        const FRotator Bearing=(Waypoint-Here).Rotation();
        const double Turn=FRotator::NormalizeAxis(Bearing.Yaw-PC->GetControlRotation().Yaw);
        Look(FRotator(0,Bearing.Yaw,0),3);
        const bool Forward=FMath::Abs(Turn)<18;
        Hold(EKeys::W,Forward);
        Hold(EKeys::LeftShift,Forward && Sprint && Distance>180);
        return false;
    }
public:
    explicit FRoute(FAutomationTestBase* InTest):Test(InTest){}
    virtual bool Update() override
    {
        const double Now=FPlatformTime::Seconds(),Elapsed=Now-Since;
        // A slow synchronous load may exceed 9s. Only flag a stalled menu if the old world is still active.
        const bool CheckReminder=!ReminderSeen && Reverse && Step==EStep::Exit && Stage==1 && Leg==0 && !Reopened;
        // The industrial route includes the approach, scan, at least 14 stun shots,
        // electrical lockouts and a final walk into reach at the VR comfort speed.
        const bool IndustrialXR=Stage==2 && Step==EStep::Engage && FWiraXRFlow::Requested();
        if(Elapsed>((Step==EStep::LoseVIP || Step==EStep::DuelVIP || Duel || (Stage==3 && Step==EStep::Engage) || IndustrialXR || CheckReminder || (RetryTest && Step==EStep::Engage))?52:29))return Fail(TEXT("timeout"));
        UWorld* World=nullptr;
        for(const auto& C:GEngine->GetWorldContexts())if(C.WorldType==EWorldType::Game)World=C.World();
        if(!World)return false;
        if(Step==EStep::Start && Elapsed>9 && LastWorld.Get()==World)return Fail(TEXT("no travel after START"));
        PC=Cast<AWiraPlayerController>(World->GetFirstPlayerController());
        Pawn=PC?Cast<AWiraCharacter>(PC->GetPawn()):nullptr;
        auto* Mode=World->GetAuthGameMode<AWiraGameMode>();
        if(!Pawn || !Mode || (!Lab && !Mode->GetSetup() && !Mode->IsFrontEndMenu()))return false;
        if(FWiraXRFlow::Requested())
        {
            XR=Cast<AWiraVRCharacter>(Pawn);
            if(!XR)return Fail(TEXT("missing VR pawn"));
            FWiraXRFlow::Frame(XR,PC,Held);
            if(Step==EStep::Menu && PC->IsMenuOpen() && !XR->WidgetPointer->IsActive())return false;
        }
        if(Lab && Step==EStep::Menu)
        {
            if(!Pawn->GetCharacterMovement()->IsMovingOnGround() || Elapsed<1.1)return false;
            if(Mode->CampaignStage()!=-1 || !SpawnLab(World,6))return Fail(TEXT("isolated lab setup"));
            return false;
        }
        auto* Scanner=Pawn->GetDetective();
        if(!Scanner)return Fail(TEXT("missing detective component"));
        const FVector Here=Pawn->GetActorLocation();
        const int S=Mode->CampaignStage();
        // Injected axes can bypass OS mouse capture. Check the viewport policy independently.
        if(!XR && !PC->IsMenuOpen() && Mode->IsGameplayActive() && World->GetTimeSeconds()>.3)
        {
            auto* Viewport=World->GetGameViewport();
            if(!Viewport || Viewport->GetMouseCaptureMode()!=EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown ||
                Viewport->GetMouseLockMode()!=EMouseLockMode::LockOnCapture || PC->bShowMouseCursor)
                return Fail(TEXT("gameplay mouse capture"));
        }
        if(Now>=NextLog)
        {
            NextLog=Now+1.5;
            UE_LOG(LogTemp,Display,TEXT("WALK_POS map=%d step=%d leg=%d action=%d loc=%s view=%s goal=%s via=%s HP=%.0f %d/%d prompt=%s"),
                S,int32(Step),Leg,Index,*Here.ToString(),*PC->GetControlRotation().ToString(),*Goal.ToString(),*Waypoint.ToString(),
                Pawn->GetHealth(),Mode->GetArrestedCount(),Mode->GetEvidenceCollected(),*Pawn->GetFocusedInteractionPrompt().ToString());
        }
        if(Elapsed>18 && Elapsed<18.05)Shot(TEXT("WalkBlocked"));
        if(Step==EStep::Drop || Step==EStep::DuelVIP || Step==EStep::LoseVIP || Step==EStep::Ending)
        {
            if(S!=3 || Mode->GetArrestedCount()!=1 || Mode->GetEvidenceCollected()!=3 || Mode->SystemsOnline()!=3 ||
                !Mode->IsFinale() || LastWorld.Get()!=World)return Fail(TEXT("finale checkpoint changed investigation"));
            if(Mode->GetMissionState()==EWiraMissionState::Transitioning)return false;
            auto* Boss=Mode->FinaleTarget();
            auto* Box=Mode->RifleStand();
            auto* C=Pawn->GetCombatComponent();
            if(Step==EStep::Ending)
            {
                if(XR && Elapsed<.35)return false;
                if(!Mode->CampaignWon() || !Mode->IsMissionComplete() || PC->GetMenuScreen()!=3 ||
                   !HasText(World,UWiraGamePanel::StaticClass(),TEXT("GAME COMPLETE")) || !SawShield || !SawBreak || !SawOverload ||
                   !World->GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>()->CoreRestored())
                    return Fail(TEXT("missing campaign end"));
                if(Elapsed<.6)return false;
                Shot(TEXT("FinalGameComplete"));Go(EStep::MenuAgain);return false;
            }
            if(Step==EStep::DuelVIP && Mode->CampaignWon())
            {
                if(!CollapseTime || World->GetTimeSeconds()-CollapseTime<3.f)return Fail(TEXT("early ending"));
                if(PC->GetMenuScreen()==3)Go(EStep::Ending);
                return false;
            }
            if(!Boss || !Box || !C)return Fail(TEXT("missing finale actors"));
            if(Step==EStep::Drop)
            {
                if(Mode->FinaleArmed())
                {
                    if(!C->Authorized() || !Box->IsHidden())return Fail(TEXT("rifle authorization"));
                    Go(VIPRetried?EStep::DuelVIP:EStep::LoseVIP);return false;
                }
                if(Boss->Health!=500 || Boss->GetBossPhase()!=1 || Boss->Shielded() || Pawn->GetHealth()!=100 ||
                   Scanner->IsEnabled() || C->Authorized() || Mode->GetEnemiesRemaining()!=1 || PC->IsMenuOpen())
                    return Fail(TEXT("bad VIP reset"));
                if(Elapsed<1.8)return false;
                if(!Waiting)
                {
                    int Count=0;for(TActorIterator<AWiraEnemyCharacter> It(World);It;++It)if(It->EnemyKind==EWiraEnemyKind::BossVIP)++Count;
                    if(Count!=1)return Fail(TEXT("duplicate VIP"));
                    Shot(VIPRetried?TEXT("FinalRetry"):TEXT("FinalDeploy"));Waiting=true;return false;
                }
                if(!Walk(Box->GetActorLocation(),145))return false;
                if(!Aim(Box->GetActorLocation()+FVector(0,0,16),3))return false;
                if(Now-LastUse>.35)Tap(EKeys::E);
                return false;
            }
            if(Step==EStep::LoseVIP)
            {
                if(Mode->GetMissionState()==EWiraMissionState::Failed)
                {
                    if(PC->GetMenuScreen()!=3)return false;
                    if(!Waiting){Shot(TEXT("FinalDefeat"));Waiting=true;LastUse=Now;return false;}
                    if(Now-LastUse<.65)return false;
                    if(!Click(World,TEXT("RETRY")))return Fail(TEXT("VIP retry button"));
                    VIPRetried=true;Go(EStep::Drop);return false;
                }
                Aim(Boss->GetActorLocation(),3);
                if(Elapsed>1 && !CombatCaptures.Contains(TEXT("Rifle"))){Shot(TEXT("FinalRifle"));CombatCaptures.Add(TEXT("Rifle"));}
                if(Boss->GetEnemyState()==EWiraEnemyState::Windup && Boss->Move==EWiraMove::Palm && !SawPalm)
                {Shot(TEXT("FinalPalm"));SawPalm=true;}
                return false;
            }
            if(Pawn->GetHealth()<=0)return Fail(TEXT("VIP duel lost"));
            if(FParse::Param(FCommandLine::Get(),TEXT("WiraDodgePalm")))
            {
                // Only after the deliberate loss. React to visible windup with WASD.
                const bool Threat=Boss->GetEnemyState()==EWiraEnemyState::Windup && Boss->Health>0;
                const bool Palm=Threat && Boss->Move==EWiraMove::Palm;
                const bool Burst=Threat && Boss->Move==EWiraMove::Burst;
                if(Palm && !bStepping)
                {
                    DodgeOrigin=Pawn->GetActorLocation();
                    bStepLeft=!bStepLeft;
                }
                bStepping=Palm;
                const bool Moving=Palm && FVector::Dist2D(DodgeOrigin,Pawn->GetActorLocation())<155;
                Hold(EKeys::A,Moving && bStepLeft);
                Hold(EKeys::D,Moving && !bStepLeft);
                Hold(EKeys::S,Burst && Pawn->GetDistanceTo(Boss)<318);
            }
            if(Boss->Health<=0)
            {
                if(!CollapseTime){CollapseTime=World->GetTimeSeconds();Stop();}
                const float T=World->GetTimeSeconds()-CollapseTime;
                if(T>.68f && !SawFall){SawFall=true;Shot(TEXT("FinalCollapse"));}
                if(T>2.74f && !SawDissolve){SawDissolve=true;Shot(TEXT("FinalDissolve"));}
                return false;
            }
            if(!Aim(Boss->GetActorLocation()+FVector(0,0,12),3))return false;
            if(Now-LastUse<.15)return false;
            if(Boss->Shielded())
            {
                if(!XR || !SawShield)
                {
                if(!Scanner->IsEnabled()){Tap(EKeys::R);return false;}
                if(Scanner->EffectAlpha()<.96f)return false;
                if(!SawShield){SawShield=true;Shot(TEXT("FinalShield"));LastUse=Now;return false;}
                }
                if(XR && Scanner->IsEnabled()){Tap(EKeys::R);return false;}
                if(C->GetCurrentWeapon()!=EWiraWeaponType::StunGun){if(C->EquipMotion()<=0)Tap(EKeys::One);return false;}
            }
            else
            {
                if(Boss->GetBossPhase()==2 && SawShield && !SawBreak)
                {SawBreak=true;Shot(TEXT("FinalDisrupt"));LastUse=Now;return false;}
                if(Scanner->IsEnabled()){Tap(EKeys::R);return false;}
                if(Boss->GetBossPhase()==3 && !SawOverload)
                {SawOverload=true;Shot(TEXT("FinalOverload"));LastUse=Now;return false;}
                if(C->GetCurrentWeapon()!=EWiraWeaponType::PulseRifle){if(C->EquipMotion()<=0)Tap(EKeys::Two);return false;}
            }
            if(C->EquipMotion()<=0)
            {
                if(Boss->Health>400)Hold(EKeys::RightMouseButton,true);else Hold(EKeys::RightMouseButton,false);
                Tap(EKeys::LeftMouseButton);
                if(!SawAim && Boss->Health<480){SawAim=true;Shot(TEXT("FinalAim"));}
            }
            return false;
        }
        if(Mode->GetMissionState()==EWiraMissionState::Failed)
        {
            if(!RetryTest || S!=1 || Retried)return Fail(TEXT("mission failed"));
            Stop();
            if(PC->GetMenuScreen()!=3 || !HasText(World,UWiraGamePanel::StaticClass(),TEXT("WIRA'S HP REACHED 0")))return false;
            if(Step!=EStep::CheckRetry){Shot(TEXT("WalkFailed"));Go(EStep::CheckRetry);return false;}
            if(Elapsed<.6)return false;
            if(Scanner->IsEnabled())return Fail(TEXT("scanner open after defeat"));
            LastWorld=World;
            if(!Click(World,TEXT("RETRY")))return Fail(TEXT("retry button"));
            Retried=true;Stage=0;Go(EStep::Travel);return false;
        }
        if(Step==EStep::Menu && S>0 && FParse::Param(FCommandLine::Get(),TEXT("WiraStageProbe")))
        {
            Stage=S-1;Go(EStep::Start);return false;
        }
        if(Step==EStep::Menu)
        {
            if(Elapsed<1 || PC->GetMenuScreen()!=2)return false;
            if((S!=0 && !Mode->IsFrontEndMenu()) || !Click(World,TEXT("START")))return Fail(TEXT("START unavailable"));
            LastWorld=World;
            Go(EStep::Start);return false;
        }
        if(Step==EStep::Start || Step==EStep::Travel)
        {
            if(LastWorld.Get()==World || World->GetTimeSeconds()<1.3)return false;
            // Nav registration can lag movement by several frames after travel.
            // A missing or partial path must still fail once the world settles.
            if(S==3 && World->GetTimeSeconds()<6.f &&
               UNavigationSystemV1::IsNavigationBeingBuiltOrLocked(World))return false;
            if(S!=Stage+1 || PC->IsMenuOpen() || !Pawn->GetCharacterMovement()->IsMovingOnGround()
                || Mode->GetEvidenceCollected()!=0 || Mode->GetArrestedCount()!=0
                || Mode->GetEvidenceRequired()!=(S==0?1:3) || Mode->GetEnemiesTotal()!=1 || Mode->RequiredArrests()!=1 || Mode->AwaitingDeployment())
                return Fail(TEXT("spawn, counters or game mode"));
            if(Scanner->IsEnabled() || Scanner->EffectAlpha()>.05f || Scanner->FocusActor() || Scanner->SuspectIdentified())
                return Fail(TEXT("stale scanner after travel or retry"));
            if(XR && S==1 && FParse::Param(FCommandLine::Get(),TEXT("WiraXRTutorialOnly")))
            {
                if(PunchStep!=3)return Fail(TEXT("missing tracked punch"));
                Test->AddInfo(TEXT("XR_TUTORIAL_PASS simulated Tutorial to Main, one tracked hit"));
                return true;
            }
            TSet<FName> CaseIDs;
            for(int32 I=0;I<(S?3:2);++I)
            {
                const auto* File=Mode->FieldNode(I);
                if(!File || !File->HasDevice() || File->IsScanned() || File->IsLogged())
                    return Fail(TEXT("case record not reset"));
                if(File->File.EvidenceID.IsNone() || CaseIDs.Contains(File->File.EvidenceID))return Fail(TEXT("non-unique evidence ID"));
                CaseIDs.Add(File->File.EvidenceID);
                if(!File->MechanicalState(false))return Fail(TEXT("physical damage did not reset"));
                if(File->File.bRequiresVerification)
                {
                    auto* Door=File->Gateway.Get();
                    if(!Door || !Door->Station || !Door->IsHidden() || Mode->HasClearance(Door) ||
                        Door->Trigger->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
                        Door->Station->CanStartRoomVisit() || Mode->TryBeginPuzzleVisit(Door) ||
                        Mode->TryBeginPuzzleVisit(Door->Station) || !Door->ScanStatus().IsEmpty())
                        return Fail(TEXT("unverified gate or legacy path"));
                    Door->Station->DiscoverClue(0);
                    if(Door->Station->GuideState().Clues!=0)return Fail(TEXT("clue bypass"));
                    UE_LOG(LogTemp,Display,TEXT("AUTH_LOCKED id=%s"),*File->File.EvidenceID.ToString());
                }
                if(S && (!IsValid(File->Gateway.Get()) || !IsValid(File->Gateway->Station.Get()) ||
                    int32(File->Gateway->Station->PuzzleKind)!=3*(S-1)+I || File->IsResolved()))
                    return Fail(TEXT("case file not linked to its unsolved puzzle"));
            }
            if(S==0)
            {
                if(FVector::Dist2D(Here,FVector(6940,280,176))>5 || FMath::Abs(Here.Z-157)>3)
                    return Fail(TEXT("road start"));
                for(TActorIterator<AActor> It(World);It;++It)
                    if(It->GetFName()==TEXT("Floor_0"))return Fail(TEXT("legacy floor still present"));
            }
            if(S>0)
            {
                if(!Mode->GetDeploymentTerminal() || Mode->GetDeploymentTerminal()->IsUnlocked())return Fail(TEXT("initial terminal"));
                if(!HasText(World,UWiraGamePanel::StaticClass(),TEXT("Arrest Suspect: 0/1")))return Fail(TEXT("initial HUD"));
                if(!Mode->VerifiedBanks() || Mode->SystemsOnline()!=0 || !HasText(World,UWiraGamePanel::StaticClass(),Mode->SystemLine()))
                    return Fail(TEXT("initial system HUD or lighting"));
                int32 Count=0;
                for(TActorIterator<AWiraEnemyCharacter> It(World);It;++It)
                {
                    if(It->EnemyKind!=(S==1?EWiraEnemyKind::MatRempit:S==3?EWiraEnemyKind::Scavenger:EWiraEnemyKind::CableThief))return Fail(TEXT("identity"));
                    if(S==3)
                {
                    if(It->GetMaxHealth()!=250 || It->NormalDamage()!=10 || It->Special.Damage!=50)return Fail(TEXT("Scavenger tuning"));
                    for(const auto* Posts:{&It->PatrolPoints,&It->Cover,&It->RetreatPoints})
                        for(const auto& Post:*Posts)
                        {
                            auto* Path=UNavigationSystemV1::FindPathToLocationSynchronously(World,It->GetActorLocation(),Post->GetActorLocation(),*It);
                            const bool Full=Path && Path->IsValid() && !Path->IsPartial();
                            UE_LOG(LogTemp,Display,TEXT("TOWER_PATH %s full=%d"),*Post->GetActorLocation().ToString(),int(Full));
                            if(!Full && FVector::Dist2D(It->GetActorLocation(),Post->GetActorLocation())>65)
                            {
                                if(World->GetTimeSeconds()<5.f)return false;
                                return Fail(TEXT("Scavenger NavMesh"));
                            }
                        }
                }
                if(S==1 && (!It->GetMesh()->GetSkeletalMeshAsset() || It->GetMesh()->GetSkeletalMeshAsset()->GetName()!=TEXT("SK_MatRempit")))
                        return Fail(TEXT("rider mesh"));
                    if(S==1 && (!It->GetMesh()->GetMaterial(0) || It->GetMesh()->GetMaterial(0)->GetName()!=TEXT("M_Rempit")))
                        return Fail(TEXT("rider material"));
                    ++Count;
                }
                if(Count!=1)return Fail(TEXT("suspect count"));
                TSet<FName> IDs;
                for(TActorIterator<AWiraPuzzleGateway> It(World);It;++It)
                {
                    if(!It->Station || !It->Room || !It->Station->Reward || !It->Station->Reward->IsPickupLocked())
                        return Fail(TEXT("room configuration"));
                    IDs.Add(It->Station->Reward->GetCodexID());
                }
                if(IDs.Num()!=3)return Fail(TEXT("missing rooms"));
            }
            CheckLighting(World,-1);
            LastBay=-1;
            if(S==1)
            {
                const int32 Old=MarketCode;
                auto* Lock=Mode->FieldNode(0)->Gateway.Get();
                MarketCode=ReadMarket(Lock->Station);
                if(MarketCode<100 || MarketCode>999 || Old==MarketCode || !SignsMatch(Lock))
                    return Fail(TEXT("market code generation or signs"));
                UE_LOG(LogTemp,Display,TEXT("BAY_CODE current=%d previous=%d signs=3"),MarketCode,Old);
            }
            Stage=S;Leg=0;Reopened=false;Held.Reset();Index=0;Kind=-1;Gate.Reset();Target.Reset();
            Shot(S==0?TEXT("WalkStart"):S==1?TEXT("WalkMain"):S==3?TEXT("TowerSpawn"):TEXT("WalkYard"));
            FileIndex=0;Identified=false;EarlyExitTested=false;SampleStart=0;
            if(XR)FWiraXRFlow::Snap(XR);
            SpawnView=PC->GetControlRotation();
            Go(EStep::FreeLook);return false;
        }
        if(Step==EStep::FreeLook)
        {
            if(PC->IsLookInputIgnored() || PC->IsInputKeyDown(EKeys::RightMouseButton) || PC->IsInputKeyDown(EKeys::LeftMouseButton))
                return Fail(TEXT("look locked at spawn"));
            if(Elapsed<.25)return false;
            if(!Look(SpawnView+FRotator(9,16,0),1))return false;
            if(XR){UE_LOG(LogTemp,Display,TEXT("XR_SIM_POSE stage=%d"),S);}
            else UE_LOG(LogTemp,Display,TEXT("WALK_FREELOOK map=%d no buttons, pitch/yaw changed, permanent capture"),S);
            Go(Duel?EStep::Engage:S==0?EStep::Pause:EStep::PowerView);return false;
        }
        if(S>0 && Step!=EStep::MenuAgain)
        {
            const bool Ready=Mode->GetEvidenceCollected()==3 && Mode->GetArrestedCount()==1;
            if(!Mode->GetDeploymentTerminal() || Mode->GetDeploymentTerminal()->IsUnlocked()!=Ready)
                return Fail(TEXT("terminal gates"));
            if(!Ready && (Mode->IsMissionComplete() || Mode->AwaitingDeployment()))return Fail(TEXT("early result"));
        }
        if(Step==EStep::Pause)
        {
            if(Elapsed<.5)return false;
            Tap(EKeys::P);Go(EStep::Resume);return false;
        }
        if(Step==EStep::Resume)
        {
            if(Elapsed<.65)return false;
            if(PC->GetMenuScreen()!=1 || !UGameplayStatics::IsGamePaused(World))return Fail(TEXT("pause"));
            if(XR?(!XR->VRPanel->IsVisible() || PC->bShowMouseCursor):!PC->bShowMouseCursor)return Fail(TEXT("pause cursor or panel"));
            if(XR)
            {
                if(!Click(World,TEXT("RESUME")))return Fail(TEXT("XR resume control"));
            }
            else Tap(EKeys::P);
            Go(EStep::FarStreet);return false;
        }
        if(Step==EStep::FarStreet)
        {
            if(Elapsed<.15)return false;
            static const FVector Detour[]={{7800,280,160},{7010,280,160},{7010,-340,160},{6970,1700,160},
                {6930,715,160},{6080,738,160},{4545,925,160},{4545,-320,160},{4550,1260,160}};
            if(Here.X>7577 || Here.Z<145 || PC->IsLookInputIgnored())return Fail(TEXT("street edge, floor or resume"));
            if(Leg==0 && Here.X>7510 && Elapsed>2 && Pawn->GetVelocity().Size2D()<2)
            {
                UE_LOG(LogTemp,Display,TEXT("WALK_EDGE %s"),*Here.ToString());
                ++Leg;Go(EStep::FarStreet);return false;
            }
            if(Walk(Detour[Leg],47,false,Leg==3 || Leg==6))
            {
                if(Leg==0 || ((Leg==2 || Leg==3) && Here.Z<161))return Fail(TEXT("edge or sidewalk"));
                if(Leg==3)Shot(TEXT("WalkPavement"));
                if(Leg==8)Shot(TEXT("WalkJunction"));
                if(++Leg==UE_ARRAY_COUNT(Detour)){Leg=0;Go(EStep::Street);}
                else Go(EStep::FarStreet);
            }
            return false;
        }
        if(Step==EStep::Street)
        {
            if(Elapsed<.12)return false;
            static const FVector Legs[]={{3820,1260,160},{1690,1260,160},{1700,657,160},{475,657,860},
                {1700,657,160},{1700,-220,160},{1700,225,160}};
            if(Leg==5)
            {
                if(Here.Y< -25 || Here.Z<145)return Fail(TEXT("passed the facade or fell through the road"));
                if(Elapsed>2.4 && Here.Y<15 && Pawn->GetVelocity().Size2D()<2)
                {
                    UE_LOG(LogTemp,Display,TEXT("WALK_WALL held W at building %s"),*Here.ToString());
                    ++Leg;Go(EStep::Street);return false;
                }
            }
            if(Leg==1 && Elapsed>.5 && !Jumped){Hold(EKeys::SpaceBar,true);Jumped=true;}
            if(Leg==1 && Elapsed>.83)Hold(EKeys::SpaceBar,false);
            if(BayQA && Leg==1 && !SignalDone && Mode->MovementReady() && Here.X<3270)
            {
                Stop();
                if(!Scanner->IsEnabled())
                {
                    if(Now-LastUse>.3)Tap(EKeys::R);
                    return false;
                }
                if(Scanner->EffectAlpha()<.93f || Scanner->SignalSector()<0)return false;
                auto* Node=Mode->FieldNode(0);
                const double Range=FVector::Dist2D(Here,Node->GetActorLocation());
                if(Node->IsScanned() || Scanner->AnalysisProgress()>0 || Range<=Mode->NearGuidanceCm)
                    return Fail(TEXT("unexpected remote scan"));
                if(!SignalSeen)
                {
                    if(!Mode->Guidance().IsEmpty())return Fail(TEXT("unexpected distant guidance"));
                    UE_LOG(LogTemp,Display,TEXT("BAY_SIGNAL sector=%d metres=%.1f navigation=hidden"),Scanner->SignalSector(),Range*.01);
                    Shot(TEXT("BaySignal"));SignalSeen=true;PhotoAt=Now+.35;return false;
                }
                if(Now<PhotoAt)return false;
                if(Mode->Guidance().IsEmpty()){Tap(EKeys::H);PhotoAt=Now+.45;return false;}
                if(!BearingSeen){Shot(TEXT("BayBearing"));BearingSeen=true;PhotoAt=Now+.35;return false;}
                SignalDone=true;Tap(EKeys::R);return false;
            }
            if(Leg==3 && !Waiting && Here.X<1500){Shot(TEXT("WalkRamp"));Waiting=true;}
            if(Walk(Legs[Leg],52,false,Leg==1))
            {
                if(Leg==3)
                {
                    if(Jumped && Held.Contains(EKeys::SpaceBar))return Fail(TEXT("jump held during ramp"));
                    if(Here.Z<840 || !Pawn->GetCharacterMovement()->IsMovingOnGround())return Fail(TEXT("plank did not reach roof"));
                    Shot(TEXT("WalkLorry"));
                    UE_LOG(LogTemp,Display,TEXT("WALK_ROOF %s"),*Here.ToString());
                }
                if(++Leg==UE_ARRAY_COUNT(Legs))
                {
                    if(!Mode->MovementReady() || Mode->TrainingReady() || Mode->AwaitingDeployment() || Mode->TravelToNextLevel())return Fail(Mode->GetMissionObjective().ToString());
                    Go(FParse::Param(FCommandLine::Get(),TEXT("WiraOcclusionProbe"))?EStep::Obstruction:EStep::Survey);
                }
                else Go(EStep::Street);
            }
            return false;
        }
        if(Step==EStep::Obstruction)
        {
            // Walk around the existing sloped lorry plank. Its actual visibility
            // hit must be between the eye and Patrol Log for this to be a valid test.
            const auto* Panel=Mode->FieldNode(0);
            if(!Panel || Panel->IsScanned() || Panel->IsLogged())return Fail(TEXT("occluded case file analysed"));
            static const FVector Approach[]={{1700,1010,160},{1185,1010,160}};
            if(ProbeLeg<2)
            {
                if(Walk(Approach[ProbeLeg],25)){++ProbeLeg;Go(EStep::Obstruction);}
                return false;
            }
            if(ProbeLeg==2)
            {
                if(!Aim(Panel->GetActorLocation()))return false;
                FVector Eye;FRotator Facing;PC->GetPlayerViewPoint(Eye,Facing);
                FHitResult Hit;
                FCollisionQueryParams Query(SCENE_QUERY_STAT(WiraRouteOcclusion),true,Pawn);
                if(!World->LineTraceSingleByChannel(Hit,Eye,Panel->GetActorLocation(),ECC_Visibility,Query) ||
                    Hit.GetActor()==Panel || FVector::Dist(Eye,Panel->GetActorLocation())>Panel->File.RangeCm)
                    return Fail(TEXT("invalid occlusion setup"));
                if(!Waiting){Tap(EKeys::R);Waiting=true;return false;}
                if(Now-LastUse<Panel->File.FocusSeconds+.55)return false;
                if(!Scanner->IsEnabled() || Scanner->FocusActor()==Panel || Scanner->AnalysisProgress()>.01f ||
                    Scanner->Marks().ContainsByPredicate([Panel](const FWiraScanMark& Mark){return Mark.Target.Get()==Panel;}))
                    return Fail(TEXT("scanner focused through obstruction"));
                UE_LOG(LogTemp,Display,TEXT("DETECTIVE_OCCLUDED eye=%s hit=%s"),*Eye.ToString(),*Hit.ImpactPoint.ToString());
                Shot(TEXT("CaseOcclusion"));++ProbeLeg;Go(EStep::Obstruction);return false;
            }
            if(ProbeLeg==3)
            {
                if(Elapsed<.25)return false;
                Tap(EKeys::R);++ProbeLeg;Go(EStep::Obstruction);return false;
            }
            if(Walk(ProbeLeg==4?Approach[0]:FVector(1700,225,160),36))
            {
                ++ProbeLeg;Go(ProbeLeg==5?EStep::Obstruction:EStep::Survey);
            }
            return false;
        }
        if(Step==EStep::TowerWalk)
        {
            // Follow the bridges and stairs with ordinary PC axis inputs. Keep the pawn outside pad triggers.
            const FVector Entry[]={{-1480,-1320,1790},{-762,-1320,1790},{-551,-1320,1790}};
            const FVector Core[]={{-232,-1280,1790},{-232,-650,1790},{-232,476,1790},{-232,943,1893}};
            const FVector Bank[]={{230,1070,1893},{324,1484,1893},{658,1484,1980},{1220,1484,2200},{1236,2030,2200},{1236,3050,2537},{1050,3180,2537}};
            const FVector* Way=FileIndex==0?Entry:FileIndex==1?Core:Bank;
            const int Num=FileIndex==0?UE_ARRAY_COUNT(Entry):FileIndex==1?UE_ARRAY_COUNT(Core):UE_ARRAY_COUNT(Bank);
            if(Leg<Num)
            {
                if(Walk(Way[Leg],35,false))
                {
                    if(FMath::Abs(Here.Z-Way[Leg].Z)>100)return Fail(TEXT("wrong deck height"));
                    ++Leg;Go(Step);
                }
                return false;
            }
            Leg=0;Go(FileIndex==2?EStep::Engage:EStep::Survey);return false;
        }
        if(Step==EStep::Survey)
        {
            auto* Panel=Mode->FieldNode(FileIndex);
            if(!Panel)return Fail(TEXT("missing panel"));
            if(Scanner->IsEnabled())
            {
                if(Now-LastUse>.44)Tap(EKeys::R);
                return false;
            }
            if(S==2 && FileIndex==1 && !FeederViewed)
            {
                if(!Walk(ViewSite(Panel,true),29,true) || !Aim(ViewAt(Panel,true)))return false;
                if(!Waiting){Waiting=true;PhotoAt=Now+.62;return false;}
                if(Now<PhotoAt)return false;
                FileShot(TEXT("Feeder"));
                FeederViewed=true;Waiting=false;
                return false;
            }
            const FVector At=Panel->ScanPoint();
            if(!Walk(ViewSite(Panel),23,S>0) || !Aim(At) || Now-LastUse<.45 || Scanner->EffectAlpha()>.01)return false;
            if(Panel->IsLogged())return Fail(TEXT("premature analysis"));
            if(!S && FileIndex==1 && PadProbe && !Waiting)
            {
                Go(EStep::BlindPad);return false;
            }
            if(!Scanner->IsEnabled())
            {
                if(!Waiting){FileShot(TEXT("Normal"));Waiting=true;return false;}
                Tap(EKeys::R);
            }
            ProgressSeen=false;GateFrame=0;
            Go(EStep::Focus);return false;
        }
        if(Step==EStep::BlindPad)
        {
            if(Elapsed<1.55)return false;
            auto* Link=Mode->FieldNode(1);
            if(Mode->IsPuzzleVisitActive() || !Link->Gateway->IsHidden() || Link->IsLogged() ||
                FVector::Dist2D(Here,Link->Gateway->GetActorLocation())>75)return Fail(TEXT("hidden pad travel"));
            FileShot(TEXT("Normal"));
            Tap(EKeys::R);ProgressSeen=false;GateFrame=0;
            Go(EStep::Focus);return false;
        }
        if(Step==EStep::LookAway)
        {
            const auto* Panel=Mode->FieldNode(FileIndex);
            if(!Panel || Panel->IsScanned() || Panel->IsLogged())return Fail(TEXT("look-away registered evidence"));
            if(!Look(AwayView,2) || Elapsed<1.3)return false;
            if(Scanner->FocusActor()==Panel || Scanner->AnalysisProgress()>.01f)
                return Fail(TEXT("analysis did not reset"));
            UE_LOG(LogTemp,Display,TEXT("DETECTIVE_INTERRUPTED progress reset, file still unread"));
            Interrupted=true;
            Go(EStep::Focus);return false;
        }
        if(Step==EStep::PauseScan)
        {
            if(PC->GetMenuScreen()!=1 || !UGameplayStatics::IsGamePaused(World))
            {
                if(Elapsed>.65)return Fail(TEXT("P did not pause detective mode"));
                return false;
            }
            if(!Waiting){PausedFraction=Scanner->AnalysisProgress();Waiting=true;return false;}
            if(Elapsed<1.1)return false;
            if(PausedFraction<=0 || PausedFraction>=1 || Scanner->AnalysisProgress()!=PausedFraction || Mode->FieldNode(0)->IsScanned())
                return Fail(TEXT("analysis advanced during pause"));
            UE_LOG(LogTemp,Display,TEXT("DETECTIVE_PAUSE held fraction=%.2f"),PausedFraction);
            Tap(EKeys::P);Go(EStep::Focus);return false;
        }
        if(Step==EStep::Focus)
        {
            auto* Panel=Mode->FieldNode(FileIndex);
            if(!Panel)return Fail(TEXT("lost evidence actor"));
            if(Elapsed<.06)return false;
            if(!Scanner->IsEnabled())return Fail(TEXT("R did not enable investigation"));
            if(!Aim(Panel->ScanPoint()))return false;
            if(!Panel->IsScanned())
            {
                if(Scanner->FocusActor()!=Panel)return false;
                const float Fraction=Scanner->AnalysisProgress();
                if(!Waiting){if(!ProgressSeen)FileShot(TEXT("Detect"));Waiting=true;return false;}
                if(!S && !FileIndex && !Interrupted && Fraction>=.13f)
                {
                    AwayView=PC->GetControlRotation()+FRotator(0,75,0);
                    Go(EStep::LookAway);return false;
                }
                if(!ProgressSeen && Fraction>.38f && Fraction<1.f)
                {
                    UE_LOG(LogTemp,Display,TEXT("DETECTIVE_FOCUS stage=%d file=%d fraction=%.2f"),S,FileIndex,Fraction);
                    FileShot(TEXT("Analyse"));ProgressSeen=true;
                }
                else if(!S && !FileIndex && ProgressSeen && PausedFraction==0 && Fraction<.8f)
                {
                    Tap(EKeys::P);Go(EStep::PauseScan);return false;
                }
                return false;
            }
            if(!S && !FileIndex && (!Interrupted || !ProgressSeen))return Fail(TEXT("analysis completed without sustained focus"));
            if(Panel->RequiresInspection()==Panel->IsLogged())return Fail(TEXT("incorrect auto-verification"));
            Go(EStep::Inspect);return false;
        }
        if(Step==EStep::Inspect)
        {
            auto* Panel=Mode->FieldNode(FileIndex);
            if(!Panel || !Panel->IsScanned())return Fail(TEXT("analysis not retained"));
            if(Panel->Gateway)
            {
                auto* Door=Panel->Gateway.Get();
                if(!Waiting)
                {
                    if(Door->AccessPhase()!=EWiraGatePhase::Activating || Mode->HasClearance(Door)==false ||
                        Door->Station->CanStartRoomVisit() || Door->Trigger->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
                        !Panel->MechanicalState(false))return Fail(TEXT("reveal timing or premature repair"));
                    FileShot(TEXT("Active"));Waiting=true;return false;
                }
                if(Elapsed<.10)return false;
                const auto Centre=Door->GetActorLocation()+FVector(0,0,44);
                if(Door->AccessPhase()==EWiraGatePhase::Activating)
                {
                    if(Aim(Centre,7) && Elapsed>.24 && GateFrame<2 && Elapsed>.32*GateFrame+.27)
                        FileShot(++GateFrame==1?TEXT("Reveal"):TEXT("RevealB"));
                    return false;
                }
                if(!Aim(Centre,2))return false;
                FileShot(TEXT("Pad"));
                if(!GateFrame)UE_LOG(LogTemp,Warning,TEXT("AUTH_CAMERA missed gate stage=%d file=%d"),S,FileIndex);
                Go(EStep::Verify);return false;
            }
            // Hold focus through the next perception sample and UMG refresh before capturing.
            if(Elapsed<.32)return false;
            if(!Waiting){FileShot(TEXT("Active"));Waiting=true;return false;}
            if(Elapsed<.68)return false;
            Shot(*FString::Printf(TEXT("WalkScan%d_%d"),S,FileIndex));
            if(Panel->RequiresInspection())Tap(EKeys::E);
            Go(EStep::Verify);return false;
        }
        if(Step==EStep::Verify)
        {
            const auto* Panel=Mode->FieldNode(FileIndex);
            if(Elapsed<.35)return false;
            if(!Panel || !Aim(Panel->ScanPoint()))return false;
            if(!Panel->IsLogged() || !Panel->IsScanned() || Mode->GetEvidenceCollected()!=(S==3?FileIndex:0) || Mode->SystemsOnline()!=(S==3?FileIndex:0))
                return Fail(TEXT("verification missing or granted a puzzle reward"));
            if(!Waiting)
            {
                if(Scanner->FocusActor()!=Panel || Scanner->FocusAge()<.25)return false;
                for(int I=0;I<(S?3:2);++I)
                {
                    const auto* F=Mode->FieldNode(I);
                    if(!F->Gateway)continue;
                    const auto* Door=F->Gateway.Get();
                    if(S==3 && I<FileIndex)
                    {
                        if(!F->MechanicalState(true) || !F->IsResolved())return Fail(TEXT("tower restoration lost"));
                        continue;
                    }
                    if(!F->MechanicalState(false) || F->IsLogged()!=(I<=FileIndex) ||
                        F->IsLogged()!=Door->CanAccess() || F->IsLogged()==Door->IsHidden() ||
                        F->IsLogged()!=Door->Station->CanStartRoomVisit() ||
                        F->IsLogged()!=(Door->Trigger->GetCollisionEnabled()==ECollisionEnabled::QueryOnly))
                        return Fail(TEXT("gate isolation or premature repair"));
                }
                if(S && (!Panel->GetInteractionPrompt_Implementation().IsEmpty() || Panel->RequiresInspection()))
                    return Fail(TEXT("redundant city inspection"));
                if(!S && FileIndex==1 && PadProbe && !Panel->Gateway->NeedsExit())return Fail(TEXT("unsafe automatic arrival"));
                FileShot(TEXT("Verified"));Waiting=true;PhotoAt=Now+.55;
                return false;
            }
            if(Elapsed<1.25 || Now<PhotoAt)return false;
            UE_LOG(LogTemp,Display,TEXT("DETECTIVE_VERIFIED stage=%d file=%d inspect=%d name=%s"),
                S,FileIndex,int32(Panel->RequiresInspection()),*Panel->Label());
            if(S)FileShot(TEXT("Link"));
            if((S==0 && FileIndex==0) || (S>0 && S!=3 && FileIndex==1))
            {
                ++FileIndex;Go(EStep::Survey);return false;
            }
            if(!S && !Mode->TrainingReady())return Fail(TEXT("uplink"));
            if(Scanner->IsEnabled())Tap(EKeys::R);
            Go(EStep::LeaveScan);return false;
        }
        if(Step==EStep::LeaveScan)
        {
            if(Elapsed<.65)return false;
            if(Scanner->IsEnabled() || Scanner->FocusActor() || Scanner->EffectAlpha()>.05f || !Scanner->Marks().IsEmpty() || PC->IsLookInputIgnored())
                return Fail(TEXT("scanner did not release"));
            FileShot(TEXT("Restored"));
            if(!S && !Reverse)
            {
                Gate=Mode->FieldNode(1)->Gateway.Get();Kind=1;
                Go(PadProbe?EStep::Rearm:EStep::Pad);return false;
            }
            Go(S==3?EStep::Pad:FileIndex==2?EStep::Locked:EStep::Engage);
            return false;
        }
        if(Step==EStep::Rearm)
        {
            if(Mode->IsPuzzleVisitActive())return Fail(TEXT("auto entry on reveal"));
            if(Walk(Gate->ReturnPoint->GetActorLocation(),36) && !Gate->NeedsExit())Go(EStep::Pad);
            return false;
        }
        if(Step==EStep::PowerView || Step==EStep::PowerScan || Step==EStep::PowerOff)
        {
            // Fixed QA camera only. No pawn transform, movement or objective changes.
            const int32 N=Mode->GetEvidenceCollected();
            if(Elapsed<.25)return false;
            if(BayQA && (N==0 || N==3) && LastBay!=N && Step==EStep::PowerView)
            {
                // Independent comparison cameras only. No pawn motion, inputs or puzzle state changes here.
                if(Now<PhotoAt)return false;
                if(ShotIndex==3)
                {
                    PC->SetViewTarget(Pawn);
                    ShotIndex=0;LastBay=N;Since=Now;return false;
                }
                auto* Node=Mode->FieldNode(ShotIndex);
                if(!Node || !Node->HasDevice() || Node->IsResolved()!=(N==3))return Fail(TEXT("device state or mesh"));
                if(!BayCamera.IsValid())
                {
                    const auto Position=Node->GetActorLocation()+Node->GetActorForwardVector()*188+FVector(0,0,20);
                    const auto View=(Node->GetActorLocation()-FVector(0,0,16)-Position).Rotation();
                    BayCamera=World->SpawnActor<ACameraActor>(Position,View);
                    if(!BayCamera.IsValid())return Fail(TEXT("device photo camera"));
                    PC->SetViewTarget(BayCamera.Get());
                    PhotoAt=Now+(ShotIndex==0 && N==0?2.25:.9);
                    return false;
                }
                if(PC->GetViewTarget()==BayCamera.Get() && !Waiting)
                {
                    Shot(*FString::Printf(TEXT("Bay%s%d_%d"),N?TEXT("Fixed"):TEXT("Fault"),S,ShotIndex));
                    Waiting=true;PhotoAt=Now+.23;return false;
                }
                if(Waiting)
                {
                    Waiting=false;PC->SetViewTarget(Pawn);++ShotIndex;
                    BayCamera->Destroy();BayCamera.Reset();return false;
                }
                return Fail(TEXT("device camera lost"));
            }
            if(!SurveyCamera.IsValid())
                SurveyCamera=World->SpawnActor<ACameraActor>(S==3?FVector(-254,-228,2220):S==1?FVector(25,2310,330):FVector(-1150,820,490),
                    S==3?FRotator(-7,76,0):S==1?FRotator(-15,-90,0):FRotator(-12,74,0));
            if(!SurveyCamera.IsValid())return Fail(TEXT("survey camera"));
            if(PC->GetViewTarget()!=SurveyCamera.Get()){PC->SetViewTarget(SurveyCamera.Get());return false;}
            const bool Active=Step==EStep::PowerScan;
            if(Elapsed<(Step==EStep::PowerView?1.4:.65))return false;
            if(!Mode->VerifiedBanks() || Mode->SystemsOnline()!=N || Scanner->IsEnabled()!=Active ||
                (Active?Scanner->EffectAlpha()<.95f:Scanner->EffectAlpha()>.05f))
                return Fail(TEXT("scanner or environmental state mismatch"));
            if(Step!=EStep::PowerOff)
            {
                if(!Waiting)
                {
                    if(!Active && !HasText(World,UWiraGamePanel::StaticClass(),Mode->SystemLine()))return Fail(TEXT("environment HUD"));
                    if(!N && !SampleScene(Now,Active))return false;
                    if(Active)Shot(*FString::Printf(TEXT("CasePower%d_%d"),S,N));
                    else Shot(*FString::Printf(TEXT("WalkState%d_%d"),S,N));
                    UE_LOG(LogTemp,Display,TEXT("CITY_VIEW stage=%d n=%d %s detective=%d camera=%s"),S,N,
                        *Mode->SystemLine(),int32(Active),*SurveyCamera->GetActorLocation().ToString());
                    Waiting=true;LastUse=Now;return false;
                }
                if(Now-LastUse<.3)return false;
                Tap(EKeys::R);Go(Active?EStep::PowerOff:EStep::PowerScan);return false;
            }
            PC->SetViewTarget(Pawn);
            if(S==3 && N==1 && !TowerRetry && FParse::Param(FCommandLine::Get(),TEXT("WiraTowerRetry")))
            {
                TowerRetry=true;LastWorld=World;Stage=2;
                UE_LOG(LogTemp,Display,TEXT("TOWER_RETRY after first restored system"));
                Tap(EKeys::F5);Go(EStep::Travel);return false;
            }
            if(S==2 && N==3 && !PowerRetried && FParse::Param(FCommandLine::Get(),TEXT("WiraPowerRetry")))
            {
                PowerRetried=true;LastWorld=World;Stage=1;
                Tap(EKeys::F5);Go(EStep::Travel);return false;
            }
            Leg=0;
            if(S==3)
            {
                FileIndex=N;
                Go(N<3?EStep::TowerWalk:EStep::Exit);return false;
            }
            Go(!N?EStep::Survey:N<3?EStep::Pad:Reverse?EStep::Engage:EStep::Exit);
            return false;
        }
        if(Step==EStep::Engage)
        {
            if(Mode->GetArrestedCount()==Mode->RequiredArrests())
            {
                if(S && !HasText(World,UWiraGamePanel::StaticClass(),TEXT("Arrest Suspect: 1/1"))){if(XR && Now-LastUse<.45)return false;return Fail(TEXT("arrest HUD"));}
                if(Target.IsValid() && Target->TryArrest())return Fail(TEXT("duplicate arrest"));
                Leg=0;
                if(S==3){Go(EStep::Survey);return false;}
                if(S && !Reverse)
                {
                    FileIndex=1;
                    Go(EStep::Survey);return false;
                }
                Go(S==0?EStep::Loot:Reverse?EStep::Exit:EStep::Locked);
                return false;
            }
            if(!Target.IsValid() || Target->IsDefeated)
            {
                double Best=DBL_MAX;
                for(TActorIterator<AWiraEnemyCharacter> It(World);It;++It)
                {
                    const double D=FVector::Dist2D(Here,It->GetActorLocation());
                    if(!It->IsDefeated && D<Best){Target=*It;Best=D;}
                }
                if(Best==DBL_MAX)return Fail(TEXT("no suspect"));
                Go(EStep::Engage);return false;
            }
            const FVector At=Target->GetActorLocation();
            const double D=FVector::Dist2D(Here,At);
            if(Mode->IsPuzzleVisitActive())return Fail(TEXT("unexpected room entry while engaging"));
            if(XR && S==0 && PunchStep<3)
            {
                if(Scanner->IsEnabled()){Tap(EKeys::R);return false;}
                if(PunchStep==0){Stop();FWiraXRFlow::Choose(XR,0);StrikeAt=Now+.55;PunchStep=1;return false;}
                if(Now<StrikeAt)return false;
                if(PunchStep==1)
                {
                    if(D>91){Walk(At,77,false);return false;}
                    Stop();if(!Aim(At))return false;
                    if(!FWiraXRFlow::Punch(XR,Target.Get()))return Fail(TEXT("tracked hit"));
                    PunchStep=2;StrikeAt=Now+.65;return false;
                }
                if(FParse::Param(FCommandLine::Get(),TEXT("WiraXRBoth")))
                {
                    if(!ExtraHits)
                    {
                        if(!FWiraXRFlow::Punch(XR,Target.Get(),true))return Fail(TEXT("left tracked hit"));
                        ++ExtraHits;StrikeAt=Now+.75;return false;
                    }
                    if(ExtraHits==1)
                    {
                        BeforeKick=Target->Health;FWiraXRFlow::Key(XR,EKeys::F,true);
                        ++ExtraHits;StrikeAt=Now+1.2;return false;
                    }
                    if(Target->Health>=BeforeKick)return Fail(TEXT("virtual kick"));
                    UE_LOG(LogTemp,Display,TEXT("XR_SIM_KICK hp=%.0f->%.0f"),BeforeKick,Target->Health);
                }
                FWiraXRFlow::Choose(XR,1);PunchStep=3;LastUse=Now+.35;return false;
            }
            // At arm's length the user can back off and re-aim if the shot stops
            // connecting. Exercise that input path without moving the pawn directly.
            if(XR && S==0 && PunchStep==3 && !Target->IsDowned())
            {
                if(Target->Health!=TrainingHP)
                {
                    TrainingHP=Target->Health;
                    TrainingHitAt=Now;
                    FWiraXRFlow::RangeLog(XR,Target.Get());
                }
                if(!StepAway && D<148 && Now-TrainingHitAt>2.1)
                {
                    FWiraXRFlow::RangeLog(XR,Target.Get());
                    Stop();StepAway=true;
                }
                if(StepAway)
                {
                    if(D<196){Aim(At,2);Hold(EKeys::S,true);return false;}
                    Stop();StepAway=false;TrainingHitAt=Now;
                    UE_LOG(LogTemp,Display,TEXT("XR_SIM_BACKSTEP range=%.1f"),D);
                }
            }
            if(Duel && S>0)
            {
                Review.Sample(World);
                auto* CC=Pawn->GetCombatComponent();
                auto Photograph=[&](FString Label)
                {
                    if((FParse::Param(FCommandLine::Get(),TEXT("WiraCleanTakes")) && !(S==2 && TestRounds>=3)) || CombatCaptures.Contains(Label) || FScreenshotRequest::IsScreenshotRequested())return;
                    CombatCaptures.Add(Label);Shot(*(TEXT("Fight_")+Label));
                };
                if(Target->GetMaxHealth()!=200 || CC->Authorized())return Fail(TEXT("city stats or rifle"));
                const auto State=Target->GetEnemyState();
                const float Age=Target->PoseClock();
                const bool Wind=State==EWiraEnemyState::Windup;
                const bool Rush=Target->Move==EWiraMove::Rush;
                const bool Electric=Target->Move==EWiraMove::Voltage;
                DuelTake.Sample(Target->GetMesh(),Wind || State==EWiraEnemyState::Rushing || State==EWiraEnemyState::Braking?
                    Rush?TEXT("A_Rush"):Electric?TEXT("A_Voltage"):S==1?TEXT("A_StreetPunch"):TEXT("A_Discharge"):TEXT(""));
                if(Wind && (Rush || Electric))
                {
                    if(!Incoming){HPAtTell=Pawn->GetHealth();Incoming=true;TestRounds++;Stop();}
                    Aim(At,2);
                    if(Rush)
                    {
                        if(Age>.18)Photograph(TEXT("Shift"));
                        if(Age>.41 && Age<.55)Photograph(TEXT("Blink"));
                        if(Age>.86 && Target->IsRiding()){Photograph(TEXT("Warning"));WasRiding=true;}
                        if(TestRounds==1 && Age>1.14 && Age<1.85)
                        {
                            if(!RideCamera.IsValid())
                            {
                                const FVector Side=At+Target->GetActorRightVector()*283+Target->GetActorForwardVector()*88+FVector(0,0,25);
                                RideCamera=World->SpawnActor<ACameraActor>(Side,(At-Side).Rotation());PC->SetViewTarget(RideCamera.Get());
                            }
                            if(Age>1.39)Photograph(TEXT("Ride_Side"));
                        }
                        else if(RideCamera.IsValid()){PC->SetViewTarget(Pawn);RideCamera->Destroy();RideCamera.Reset();}
                        if(TestRounds==2 && Age>.95 && Age<1.57)Hold(EKeys::D,true);
                        if(Age>1.57)Stop();
                    }
                    else if(Age>.84)Photograph(TEXT("Voltage"));
                    if(Pawn->GetHealth()<HPAtTell && Target->Deadline()>World->GetTimeSeconds())return Fail(TEXT("early damage"));
                    SawCharge=true;
                    return false;
                }
                if(State==EWiraEnemyState::Rushing)
                {
                    if(Age>.12)Photograph(TEXT("Rush"));
                    WasMoving=true;return false;
                }
                if(State==EWiraEnemyState::Braking){WasBraking=true;Photograph(TEXT("Brake"));return false;}
                if(Incoming && State==EWiraEnemyState::Recovering)
                {
                    Incoming=false;LastImpact=World->GetTimeSeconds();
                    const float Loss=HPAtTell-Pawn->GetHealth();
                    UE_LOG(LogTemp,Display,TEXT("DUEL stage=%d round=%d loss=%.0f stacks=%d lock=%.2f"),S,TestRounds,Loss,CC->Stacks,CC->ShockLeft);
                    if(S==1 && (!WasRiding || !WasMoving || !WasBraking || Loss!=(TestRounds==1?40:0)))return Fail(TEXT("rush contact or dodge"));
                    if(S==1 && TestRounds==2){Review.Finish(World);Stop();return true;}
                    if(S==2 && (Loss!=30 || CC->Stacks!=TestRounds || !CC->Locked()))return Fail(TEXT("overload"));
                    if(S==2)Photograph(TestRounds==3?TEXT("Overload"):TEXT("Arc"));
                }
                if(S==2 && TestRounds==3)
                {
                    if(CC->Locked())return false;
                    if(CC->Stacks!=0 || World->GetTimeSeconds()-LastImpact<2.5)return Fail(TEXT("lock timing"));
                    Review.Finish(World);Stop();return true;
                }
                if(S==2 && Wind && Target->Move==EWiraMove::Strike && Age<.39f)
                {
                    Hold(TestRounds%2?EKeys::D:EKeys::A,true);return false;
                }
                if(!SawCharge && D>385)Walk(At,130,true);
                else {Stop();Aim(At,2);}
                return false;
            }
            // React to the charging ring on the approach street. Back up along
            // the path we walked, keep looking at the suspect, then re-approach.
            // Do not read a hidden attack destination or change the enemy state.
            if(XR && S==2 && !Duel)
            {
                const bool Windup=Target->GetEnemyState()==EWiraEnemyState::Windup &&
                    Target->Move==EWiraMove::Voltage && !Target->IsDowned();
                if(Windup)
                {
                    if(!EvadingVoltage)
                    {
                        Stop();EvadingVoltage=true;VoltageStart=Here;VoltageStartHealth=Pawn->GetHealth();
                    }
                    Aim(At,2.);
                    Hold(EKeys::S,FVector::Dist2D(Here,VoltageStart)<Target->Special.Radius+58.f);
                    return false;
                }
                if(EvadingVoltage)
                {
                    EvadingVoltage=false;Stop();
                    UE_LOG(LogTemp,Display,TEXT("XR_SIM_VOLTAGE travelled=%.1f radius=%.1f hp=%.0f->%.0f"),
                        FVector::Dist2D(Here,VoltageStart),Target->Special.Radius,VoltageStartHealth,Pawn->GetHealth());
                }
            }
            // Optional keyboard-only response to a landed disc. Leave the original route unchanged.
            if(S==3 && DodgeDevice)
            {
                FVector Disc;
                if(Target->Move==EWiraMove::Device && Target->GetEnemyState()==EWiraEnemyState::Windup &&
                    Target->PoseClock()>=1.1f && Target->HasDevice(Disc))
                {
                    if(!LeavingDevice)
                    {
                        Stop();
                        DeviceHP=Pawn->GetHealth();
                        DevicePoint=Disc;
                        LeavingDevice=true;
                        OutsideDevice=false;
                        Shot(TEXT("TowerDanger"));
                    }
                    Aim(At,2.);
                    const double Dist=FVector::Dist2D(Here,DevicePoint);
                    Hold(EKeys::S,Dist<Target->Special.Radius+40.);
                    if(!OutsideDevice && Dist>Target->Special.Radius+30.)
                    {
                        OutsideDevice=true;
                        Shot(TEXT("TowerClear"));
                    }
                    return false;
                }
                if(LeavingDevice)
                {
                    Stop();
                    LeavingDevice=false;
                    const double Dist=FVector::Dist2D(Here,DevicePoint);
                    UE_LOG(LogTemp,Display,TEXT("WALK_DEVICE distance=%.1f radius=%.1f hp=%.0f->%.0f"),
                        Dist,Target->Special.Radius,DeviceHP,Pawn->GetHealth());
                    if(!OutsideDevice || Dist<=Target->Special.Radius || Pawn->GetHealth()<DeviceHP)
                        return Fail(TEXT("device escape"));
                }
            }
            if(RetryTest && S==1 && !Retried)
            {
                if(!Scanner->IsEnabled() && Now-LastUse>.45)Tap(EKeys::R);
                Walk(At,115,true);return false;
            }
            if(Reverse && S>0 && S!=3 && Target->IsDowned() && Mode->GetEvidenceCollected()<3)
            {
                FileIndex=1;Go(EStep::Survey);return false;
            }
            FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
            FCollisionQueryParams Q(SCENE_QUERY_STAT(WalkSight),true,Pawn);
            Q.AddIgnoredActor(Target.Get());
            const bool Clear=!World->LineTraceTestByChannel(Eye,At,ECC_Visibility,Q);
            if(!Clear || D>(Target->IsDowned()?111.:410.)){Walk(At,85,true);return false;}
            Stop();
            if(!Aim(At,2.) || Now-LastUse<.27)return false;
            if(S && !Identified)
            {
                if(!Scanner->IsEnabled()){Tap(EKeys::R);return false;}
                if(Scanner->FocusActor()!=Target.Get() || !Scanner->SuspectIdentified() || Scanner->EffectAlpha()<.95f)return false;
                if(!HasText(World,UWiraGamePanel::StaticClass(),S==1?TEXT("Mat Rempit"):S==3?TEXT("Scavenger"):TEXT("Cable Thief")))return false;
                Shot(*FString::Printf(TEXT("CaseSuspect%d"),S));
                UE_LOG(LogTemp,Display,TEXT("DETECTIVE_SUSPECT stage=%d reading=%s"),S,*Target->GetName());
                Identified=true;LastUse=Now;return false;
            }
            if(XR && Scanner->IsEnabled()){Tap(EKeys::R);return false;}
            if(XR && S && Target->IsDowned())
            {
                if(D>88){Walk(At,80,false);return false;}
                LastUse=Now; // Start the wrist refresh allowance at Grip, not the preceding shot.
                if(FWiraXRFlow::ReachCuffs(XR,Target.Get()))return false;
            }
            if(Target->IsDowned() && !Pawn->GetFocusedInteractionPrompt().ToString().Contains(TEXT("Arrest suspect")))return false;
            if(S==3)
            {
                if(Scanner->IsEnabled()){Tap(EKeys::R);return false;}
                if(Target->IsDowned() && !TowerCuffs){Shot(TEXT("TowerCuffs"));TowerCuffs=true;LastUse=Now;return false;}
                if(!AlertSeen && Target->GetEnemyState()==EWiraEnemyState::Windup && Target->Move==EWiraMove::Device)
                {
                    if(Target->PoseClock()<1.1)return false;
                    Shot(TEXT("TowerDisrupt"));AlertSeen=true;LastUse=Now;return false;
                }
                if(!DisruptionSeen){Shot(TEXT("TowerSuspect"));DisruptionSeen=true;LastUse=Now;return false;}
            }
            if(S==1)Shot(Target->IsDowned()?TEXT("WalkCuffs"):TEXT("WalkRider"));
            Tap(Target->IsDowned()?EKeys::E:EKeys::LeftMouseButton);
            return false;
        }
        if(Step==EStep::Pad)
        {
            if(Lab && !Gate.IsValid())return Fail(TEXT("missing lab gateway"));
            if(Lab && NextLog-Now>1.48)
                UE_LOG(LogTemp,Display,TEXT("HOLO_PAD %s ready=%d allowed=%d overlap=%d game=%d active=%d"),
                    *Gate->ScanStatus(),Gate->Station->CanStartRoomVisit(),Mode->HasClearance(Gate.Get()),
                    Gate->Trigger->IsOverlappingActor(Pawn),Mode->IsGameplayActive(),Mode->IsPuzzleVisitActive());
            if(!Gate.IsValid())
            {
                if(!S || Mode->SystemsOnline()>=3)return Fail(TEXT("unexpected route selection"));
                const int Orders[2][2][3]={{{0,1,2},{1,2,0}},{{2,0,1},{0,1,2}}};
                const auto* Next=Mode->FieldNode(S==3?FileIndex:Orders[Reverse?1:0][S-1][Mode->SystemsOnline()]);
                if(!Next || !Next->IsLogged() || !Next->Gateway || !Next->Gateway->CanAccess())
                    return Fail(TEXT("locked route selection"));
                Gate=Next->Gateway.Get();
                if(!Gate.IsValid())return Fail(TEXT("missing pad"));
                Kind=static_cast<int>(Gate->Station->PuzzleKind);
            }
            if(Gate->IsInsideFor(Pawn))
            {
                Index=Tier=0;WallShot=-1;FirstFocus=PulsePhoto=false;PhotoClue=-1;Reading=0;
                Go(EStep::Hint);return false;
            }
            if(Mode->IsPuzzleVisitActive())
            {
                Stop();
                for(TActorIterator<AWiraPuzzleGateway> It(World);It;++It)
                    if(It->IsInsideFor(Pawn)){Gate=*It;Kind=int(It->Station->PuzzleKind);}
                return false;
            }
            if(!Scanner->IsEnabled() && Now-LastUse>.45)Tap(EKeys::R);
            Walk(Gate->GetActorLocation(),85,!Lab);
            return false;
        }
        if(Step==EStep::EarlyReturn)
        {
            if(Mode->IsPuzzleVisitActive() || Elapsed<1.2)return false;
            if(!Gate.IsValid() || !Gate->CanAccess() || PC->IsLookInputIgnored() || PC->IsMoveInputIgnored() || Gate->Station->IsSolved() ||
                (S?(!Gate->Station->Reward || !Gate->Station->Reward->IsPickupLocked()):!Gate->Station->IsTrainingExercise()) || Mode->SystemsOnline()!=BeforeExit || Mode->GetEvidenceCollected()!=BeforeExit ||
                FVector::Dist2D(Here,Gate->ReturnPoint->GetActorLocation())>100)
                return Fail(TEXT("premature reward, blocked input or bad early return"));
            UE_LOG(LogTemp,Display,TEXT("DETECTIVE_EARLY_RETURN stage=%d kind=%d"),S,Kind);
            EarlyExitTested=true;
            Go(EStep::Pad);return false;
        }
        if(Step==EStep::Hint)
        {
            if(Elapsed<.42 || Now-LastUse<.32)return false;
            if(Scanner->IsEnabled() || Scanner->EffectAlpha()>.05f || Scanner->FocusActor())return Fail(TEXT("scanner in room"));
            if(S==3 && Tier==0 && !Waiting && WallShot<0)
            {
                auto* Combat=Pawn->GetCombatComponent();
                const int Previous=Combat->Action;
                Combat->FireWeapon();Combat->LeftPunch();Combat->RightPunch();Combat->LeftKick();
                if(Combat->Action!=Previous || Combat->Action!=-1)return Fail(TEXT("puzzle combat leak"));
                if(!Waiting)UE_LOG(LogTemp,Display,TEXT("TOWER_INPUT locked puzzle=%d"),Kind);
            }
            if(!Gate->Station->HasDisplay())return Fail(TEXT("missing holographic station surface"));
            if(Lab && Kind==6 && RangeProbe!=2)
            {
                if(!Aim(Gate->Station->GetActorLocation(),1))return false;
                if(RangeProbe==0)
                {
                    if(Pawn->FindInteractionTarget() || Gate->Station->FocusedKey()!=INDEX_NONE)
                        return Fail(TEXT("unexpected focus beyond use range"));
                    Before=Gate->Station->GuideRevision();Tap(EKeys::LeftMouseButton);RangeProbe=1;return false;
                }
                if(Gate->Station->GuideRevision()!=Before)return Fail(TEXT("accepted out-of-range input"));
                UE_LOG(LogTemp,Display,TEXT("HOLO_RANGE distant click rejected"));
                RangeProbe=2;
            }
            if(!Kind && !CodePaused)
            {
                if(!Waiting){Tap(EKeys::P);Waiting=true;return false;}
                if(!UGameplayStatics::IsGamePaused(World) || !SignsMatch(Gate.Get()))return Fail(TEXT("market pause"));
                Tap(EKeys::P);CodePaused=true;Waiting=false;return false;
            }
            if(!Lab && !Reverse && (!EarlyExitTested || (Kind==0 && !CodeExit)))
            {
                if(!Waiting){Tap(EKeys::R);Waiting=true;return false;}
                if(Kind==0)CodeExit=true;
                BeforeExit=Mode->SystemsOnline();
                Tap(EKeys::Q);Go(EStep::EarlyReturn);return false;
            }
            if(MeasureBoards && LastProfile!=Kind)
            {
                if(SampleTime==0){CheckLighting(World,Kind);SampleTime=Now;return false;}
                if(Now-SampleTime<1.)return false;
                if(PreviousFrame>0)Samples.Add(1000*(Now-PreviousFrame));
                PreviousFrame=Now;
                if(Now-SampleTime<4.)return false;
                if(Samples.Num()<10)return Fail(TEXT("invalid frame sample"));
                Samples.Sort();
                double Sum=0;
                for(double MS:Samples)Sum+=MS;
                UE_LOG(LogTemp,Display,TEXT("HOLO_PERF kind=%d n=%d mean=%.3f p50=%.3f p95=%.3f ms"),Kind,Samples.Num(),Sum/Samples.Num(),Samples[Samples.Num()/2],Samples[int(.95*Samples.Num())]);
                PreviousFrame=SampleTime=0;Samples.Reset();LastProfile=Kind;
            }
            const TCHAR* Labels[]={TEXT("H HINT"),TEXT("HINT  /"),TEXT("NEXT  /"),TEXT("MORE  /")};
            if(!HasText(World,UWiraRoomHUD::StaticClass(),Labels[Tier]))return false;
            if(BayQA)
            {
                if(WallShot<0)
                {
                    if(WallShot==-1)
                    {
                        Shot(*FString::Printf(TEXT("BayPanel%d"),Kind));
                        WallShot=-2;PhotoAt=Now+.27;return false;
                    }
                    if(Now<PhotoAt)return false;
                    if(WallShot==-2)
                    {
                        const auto Transform=Gate->Room->GetActorTransform();
                        const auto ViewAt=Transform.TransformPosition(FVector(-453,-370,293));
                        const auto LookAt=Transform.TransformPosition(FVector(230,182,152));
                        BayCamera=World->SpawnActor<ACameraActor>(ViewAt,(LookAt-ViewAt).Rotation());
                        if(!BayCamera.IsValid())return Fail(TEXT("room overview camera"));
                        PC->SetViewTarget(BayCamera.Get());WallShot=-3;PhotoAt=Now+.95;return false;
                    }
                    if(WallShot==-3)
                    {
                        Shot(*FString::Printf(TEXT("BayWide%d"),Kind));
                        WallShot=-4;PhotoAt=Now+.24;return false;
                    }
                    PC->SetViewTarget(Pawn);
                    if(BayCamera.IsValid())BayCamera->Destroy();
                    BayCamera.Reset();
                    WallShot=0;PhotoAt=Now+.35;return false;
                }
                if(Now<PhotoAt || !Aim(Gate->Room->AssistPoint(),1.1) || Now-LastUse<.92)return false;
                if(WallShot==2*Tier)
                {
                    if(Gate->Room->AssistTier()!=Tier)return Fail(TEXT("digital wall tier differs from HUD"));
                    Shot(*FString::Printf(TEXT("BayHint%d_%d"),Kind,Tier));
                    ++WallShot;PhotoAt=Now+.84;return false;
                }
                if(WallShot==2*Tier+1)
                {
                    if(Tier)Shot(*FString::Printf(TEXT("BayMotion%d_%d"),Kind,Tier));
                    ++WallShot;PhotoAt=Now+.29;return false;
                }
                if(Kind==0 && !SignsMatch(Gate.Get()))return Fail(TEXT("code changed by H, pause or Q"));
            }
            if(Tier<3){Tap(EKeys::H);++Tier;return false;}
            Shot(*FString::Printf(TEXT("WalkPuzzle%d"),Kind));
            switch(Kind)
            {
                case 0:
                    if(!SignsMatch(Gate.Get()))return Fail(TEXT("market clues stale"));
                    Buttons.Reset();
                    Buttons.Add(9);
                    for(int I=0;I<3;++I)
                        for(int D=0;D<Gate->Station->GuideState().Target[I];++D)Buttons.Add(I);
                    Buttons.Add(9);break;
                case 1:Buttons={0,1,2,2,5,8,8};break;
                case 2:Buttons={0,1,1,3,2,3,9};break;
                case 3:Buttons={1,1,3,3,5,5,9};break;
                case 4:Buttons={0,1,2};break;
                case 5:Buttons={1,1,1,4,0,0,0,3,3,3,4};break;
                case 6:Buttons={0,0,0,2,4,6,8};break; // Toggle twice to undo, then solve.
                case 7:Buttons={4};for(int Key:WiraCodexRules::Sequence())Buttons.Add(Key);break;
                case 8:Buttons={0,3,5,9};break;
                default:return Fail(TEXT("unexpected puzzle"));
            }
            Go(Kind==0?EStep::Read:EStep::Panel);
            return false;
        }
        if(Step==EStep::Read)
        {
            const auto Mask=Gate->Station->GuideState().Clues;
            if(Reading)
            {
                if(!(Mask&(1<<PhotoClue)) || !SignsMatch(Gate.Get()))return Fail(TEXT("encrypted clue did not update"));
                if(Reading==1 && Now-LastUse>.14){Shot(*FString::Printf(TEXT("HoloScan%d"),PhotoClue));Reading=2;}
                if(Reading==2 && Now-LastUse>.72)
                {
                    Shot(*FString::Printf(TEXT("HoloRead%d"),PhotoClue));
                    Reading=3;PhotoAt=Now+.22;
                }
                if(Reading==3 && Now>PhotoAt)
                {
                    Before=Gate->Station->GuideRevision();Tap(EKeys::E);Reading=4;return false;
                }
                if(Reading==4 && Now-LastUse>.2)
                {
                    if(Before!=Gate->Station->GuideRevision())return Fail(TEXT("duplicate record"));
                    UE_LOG(LogTemp,Display,TEXT("HOLO_CLUE i=%d mask=%u review=ok"),PhotoClue,Mask);
                    Reading=0;
                }
                return false;
            }
            if(Mask==7){Go(EStep::Panel);return false;}
            for(auto& Clue:Gate->Room->Clues)
            {
                if(!Clue || (Mask&(1<<Clue->ClueIndex)))continue;
                const FVector At=Clue->GetActorLocation();
                if(Walk(At+Clue->GetActorForwardVector()*105,16) && Aim(At) && Now-LastUse>.30)
                {
                    if(PhotoClue!=Clue->ClueIndex)
                    { PhotoClue=Clue->ClueIndex;PhotoAt=Now+.42;return false; }
                    if(Now<PhotoAt)return false;
                    if(Reading==0 && Documented!=PhotoClue)
                    {
                        if(Gate->Station->FocusedSign!=PhotoClue)return Fail(TEXT("record focus"));
                        Shot(*FString::Printf(TEXT("HoloUnread%d"),PhotoClue));Documented=PhotoClue;PhotoAt=Now+.23;return false;
                    }
                    Tap(PhotoClue==1?EKeys::E:EKeys::LeftMouseButton);Reading=1;
                }
                return false;
            }
            return Fail(TEXT("missing sign"));
        }
        if(Step==EStep::Panel)
        {
            auto* Station=Gate->Station.Get();
            if(Walk(Station->GetActorLocation()+Station->GetActorForwardVector()*103,6))
                Go(EStep::Press);
            return false;
        }
        if(Step==EStep::Press)
        {
            auto* Station=Gate->Station.Get();
            if(Station->IsSolved())
            {
                UE_LOG(LogTemp,Display,TEXT("WALK_SOLVED kind=%d clues=%d H=%d"),Kind,int(Station->GuideState().Clues),Tier);
                Go(EStep::Return);return false;
            }
            if(MeasureBoards && Index==0 && !Waiting && Elapsed<1.)
            {
                if(Aim(Station->GetActorLocation()-FVector(0,0,5)) && Elapsed>.7 && PhotoAt<Now)
                {Shot(*FString::Printf(TEXT("HoloBoard%d"),Kind));PhotoAt=Now+.36;}
                return false;
            }
            if(Waiting)
            {
                if(Index==0 && !PulsePhoto && Now-LastUse>.075)
                {Shot(*FString::Printf(TEXT("HoloPulse%d"),Kind));PulsePhoto=true;return false;}
                if(Now-LastUse<(Lab && Kind==6 && Index==1?.06:.20))return false;
                if(Index==1)Shot(*FString::Printf(TEXT("HoloPlay%d"),Kind));
                if(Station->GuideRevision()!=Before+1)return Fail(TEXT("missing or duplicate control press"));
                if(Kind==0 && Index==0 && !Station->GetRoomNotice().ToString().StartsWith(TEXT("Move closer")))
                {
                    if(!Station->GetRoomNotice().ToString().Contains(TEXT("Not correct")) || !SignsMatch(Gate.Get()))
                        return Fail(TEXT("market wrong entry did not preserve case"));
                    UE_LOG(LogTemp,Display,TEXT("BAY_CODE wrong entry rejected, signs preserved"));
                }
                if(!Station->GetRoomNotice().ToString().StartsWith(TEXT("Move closer")) &&
                    (Kind!=4 || Station->GuideState().Industrial.Locked[Index]))++Index;
                Waiting=false;
            }
            if(Kind==7 && Station->GuideState().Codex.Playing)
            {
                const int Lit=Station->GuideState().Codex.LitSignal(Station->MemorySignalSeconds);
                if(Lit>=0 && Now-LastUse>.3 && Now>PhotoAt)
                {Shot(*FString::Printf(TEXT("HoloPlayback%d"),Lit));PhotoAt=Now+.78;}
                return false;
            }
            if(!Buttons.IsValidIndex(Index))return Fail(TEXT("answer not accepted"));
            int32 I=Buttons[Index];
            auto* Button=Cast<UStaticMeshComponent>(Station->GetDefaultSubobjectByName(*FString::Printf(TEXT("Button%d"),I)));
            if(!Button || Button->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly ||
               Button->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
               (Station->HasDisplay()?!Station->FindComponentByClass<UWidgetComponent>() || !Station->FindComponentByClass<UWidgetComponent>()->IsVisible() :!Button->IsVisible()))return Fail(TEXT("missing visible interface or input target"));
            if(!Aim(Button->GetComponentLocation(),.9) || Elapsed<.24 || Now-LastUse<(Lab && Kind==6 && Index==2?.08:.23))return false;
            if(Kind==4 && FMath::Abs(Station->GuideState().Industrial.Phases[I]-.5f)>.085f)return false;
            if(Station->HasDisplay() && Station->FocusedKey()!=I)return false;
            if(!FirstFocus)
            {
                FirstFocus=true;
                Shot(*FString::Printf(TEXT("HoloFocus%d"),Kind));LastUse=Now;return false;
            }
            if(Lab && Kind==6 && Index==2)UE_LOG(LogTemp,Display,TEXT("HOLO_RAPID gap=%.3f"),Now-LastUse);
            Before=Station->GuideRevision();Waiting=true;
            const bool Mouse=Index%2==0 || Kind==4;
            Tap(Mouse?EKeys::LeftMouseButton:EKeys::E);
            if(Index==0)Tap(EKeys::E);
            UE_LOG(LogTemp,Display,TEXT("HOLO_PRESS k=%d i=%d input=%s both=%d"),Kind,I,XR?TEXT("RT"):Mouse?TEXT("LMB"):TEXT("E"),Index==0);
            return false;
        }
        if(Step==EStep::Return)
        {
            if(Mode->IsPuzzleVisitActive())
            {
                if(BayQA && Elapsed>.18 && Elapsed<.78)Aim(Gate->Station->GetActorLocation(),1);
                if(BayQA && Elapsed>.57 && !Waiting)
                {
                    Shot(*FString::Printf(TEXT("BaySuccess%d"),Kind));Waiting=true;
                }
                if(BayQA && Elapsed>.77 && Aim(Gate->Room->AssistPoint(),2) && Elapsed>1.43 && WallShot!=99)
                {
                    Shot(*FString::Printf(TEXT("BayRestored%d"),Kind));WallShot=99;
                }
                if(Reverse && Kind==3 && Elapsed>1.9 && Now-LastUse>.5)Tap(EKeys::Q);
                return false;
            }
            const bool Skip=Reverse && Kind==3;
            if(!Lab || Elapsed>=Gate->SuccessSeconds+.75)
                UE_LOG(LogTemp,Display,TEXT("BAY_RETURN kind=%d seconds=%.2f skip=%d"),Kind,Elapsed,int32(Skip));
            if(!Skip && Elapsed+.1<Gate->SuccessSeconds)return Fail(TEXT("premature success return"));
            if(Gate->AccessPhase()!=EWiraGatePhase::Completed || Gate->CanAccess() ||
                Gate->Trigger->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return Fail(TEXT("completed gate active"));
            if(PC->IsMoveInputIgnored() || PC->IsLookInputIgnored() || (S && (!Gate->Station->Reward || Gate->Station->Reward->IsPickupLocked())))
                return Fail(TEXT("room return"));
            if(Lab)
            {
                if(Elapsed<Gate->SuccessSeconds+.75)return false;
                UE_LOG(LogTemp,Display,TEXT("HOLO_PASSED k=%d unlocked=1"),Kind);
                if(Kind==8){Stop();Test->AddInfo(TEXT("HOLO_LAB_PASS three isolated rooms"));return true;}
                if(!SpawnLab(World,Kind+1))return Fail(TEXT("failed next lab room"));
                return false;
            }
            FileIndex=S?Kind-3*(S-1):1;
            const auto* Resolved=Mode->FieldNode(FileIndex);
            if(!Resolved || !Resolved->IsResolved() || !Resolved->IsLogged() || !Resolved->MechanicalState(true))
                return Fail(TEXT("solution not reflected in case file"));
            if(MarketOnly && Kind==0)
            {
                Stop();Test->AddInfo(TEXT("HOLO_MARKET_PASS isolated Market room through physical restoration"));
                return true;
            }
            Go(EStep::Repaired);return false;
        }
        if(Step==EStep::Repaired || Step==EStep::Wide || Step==EStep::Online)
        {
            const auto* Node=Mode->FieldNode(FileIndex);
            const bool Wide=Step==EStep::Wide;
            if(Step==EStep::Online)
            {
                // Screenshot is delivered at end of frame. Leave the normal view completely untouched.
                if(Elapsed<.25)return false;
                if(!Scanner->IsEnabled()){if(Now-LastUse>.45)Tap(EKeys::R);return false;}
                if(Now-LastUse<.75 || Scanner->FocusActor()!=Node)return false;
                if(!Waiting){FileShot(TEXT("Online"));Waiting=true;return false;}
                Tap(EKeys::R);Go(EStep::Wide);return false;
            }
            if(!Walk(ViewSite(Node,Wide),29,S>0) || !Aim(ViewAt(Node,Wide)) || Scanner->EffectAlpha()>.01)return false;
            if(!Waiting){Waiting=true;PhotoAt=Now+.57;return false;}
            if(Now<PhotoAt)return false;
            FileShot(Wide?TEXT("Wide"):TEXT("Repaired"));
            if(!Wide){Go(EStep::Online);return false;}
            UE_LOG(LogTemp,Display,TEXT("AUTH_REPAIRED id=%s viewpoint=%s"),*Node->File.EvidenceID.ToString(),*Here.ToString());
            if(!S){Gate.Reset();Go(EStep::Engage);return false;}
            Go(EStep::Loot);return false;
        }
        if(Step==EStep::Loot)
        {
            AWiraEvidencePickup* Item=nullptr;
            if(Gate.IsValid())Item=Gate->Station->Reward;
            else for(TActorIterator<AWiraEvidencePickup> It(World);It;++It)Item=*It;
            if(!Item || Item->IsPickupLocked())return Fail(TEXT("reward missing or locked"));
            if(Item->IsCollected())
            {
                UE_LOG(LogTemp,Display,TEXT("WALK_COLLECT stage=%d ID=%s count=%d"),S,*Item->GetCodexID().ToString(),Mode->GetEvidenceCollected());
                if(S>0)
                {
                    if(!Gate.IsValid() || Mode->RegisterSolution(Gate->Station) || Mode->SystemsOnline()!=Mode->GetEvidenceCollected())
                        return Fail(TEXT("duplicate solution"));
                    Gate.Reset();
                    Go(EStep::PowerView);return false;
                }
                Gate.Reset();
                if(Mode->GetEvidenceCollected()<Mode->GetEvidenceRequired()){Go(EStep::Pad);return false;}
                if(S>0 && Reverse){Go(EStep::Engage);return false;}
                if(!Mode->AwaitingDeployment() || Mode->IsMissionComplete())return Fail(TEXT("unlock state"));
                Leg=0;
                Go(EStep::Exit);return false;
            }
            const FVector At=Item->GetActorLocation();
            if(Walk(At,99,true) && Aim(At) && Now-LastUse>.35)Tap(EKeys::E);
            return false;
        }
        if(S>0 && (Step==EStep::Locked || Step==EStep::Exit || Step==EStep::Back))
        {
            const bool Back=Step==EStep::Back,Locked=Step==EStep::Locked;
            if(PC->IsMenuOpen() || !Mode->IsGameplayActive() || PC->IsMoveInputIgnored() || PC->IsLookInputIgnored())
                return Fail(TEXT("exploration interrupted"));
            const auto* Terminal=Mode->GetDeploymentTerminal();
            if(!Back && !Locked && (!Mode->AwaitingDeployment() || !Mode->Guidance().Contains(TEXT("DEPLOYMENT TERMINAL"))))
                return Fail(TEXT("waypoint"));
            if(Leg==0 && !Locked && !Back && Elapsed<.6)
            {
                if(!Waiting){Shot(S==3?TEXT("TowerUnlock"):S==1?TEXT("WalkUnlockMain"):TEXT("WalkUnlockYard"));Waiting=true;}
                return false;
            }
            if(CheckReminder)
            {
                if(!Mode->GetFeedback().ToString().Contains(TEXT("Follow the waypoint")))return false;
                Shot(TEXT("WalkReminder"));
                Go(EStep::Exit);
                ReminderSeen=true;
                return false;
            }
            const FVector Main[]={{52,-1140,115},{55,-1718,215}};
            const FVector Yard[]={{-75,3900,95},{-400,4410,95},{-1300,4410,95},{-1805,4410,165}};
            const FVector Upper[]={{-555,3190,2540},{-1535,3182,2540},{-1550,2865,2570},{-1550,2130,2871},{-1493,1790,2871},{-1493,838,2871},{-1435,736,2871}};
            const int N=S==3?UE_ARRAY_COUNT(Upper):S==1?2:4;
            if(Leg<(Back?N-1:N))
            {
                const int J=Back?N-2-Leg:Leg;
                if(Walk(S==3?Upper[J]:S==1?Main[J]:Yard[J],J==N-1?24:44,!Back && J==0 && S!=3))
                {
                    ++Leg;Go(Step);
                    if(J==N-2 && !Back)Shot(S==3?TEXT("TowerTerminal"):S==1?TEXT("WalkTerminal"):TEXT("WalkDispatch"));
                }
                return false;
            }
            if(Back)
            {
                if(Pawn->GetFocusedInteractionPrompt().ToString().Contains(TEXT("Deployment")))return Fail(TEXT("prompt not cleared"));
                Leg=0;Go(EStep::Pad);return false;
            }
            if(Locked && Mode->GetFeedback().ToString().Contains(TEXT("TERMINAL LOCKED")))
            {
                if(Elapsed<1)return false;
                Shot(S==1?TEXT("WalkLockedMain"):TEXT("WalkLockedYard"));
                Leg=0;Go(EStep::Back);return false;
            }
            if(!Aim(Terminal->AimPoint()) || !Pawn->GetFocusedInteractionPrompt().ToString().Contains(TEXT("[E] Access Deployment Terminal")) || Elapsed<.6 || Now-LastUse<.6)return false;
            if(!Locked && !Reopened && !Scanner->IsEnabled()){Tap(EKeys::R);return false;}
            Tap(EKeys::E);
            if(!Locked)Go(EStep::Finish);
            return false;
        }
        if(Step==EStep::Exit)
        {
            if(PC->IsMenuOpen())return Fail(TEXT("exit interrupted by UI"));
            for(TActorIterator<AWiraLevelPortal> It(World);It;++It)
            {
                LastWorld=World;
                if(It->Trigger->IsOverlappingActor(Pawn)){Go(EStep::Travel);return false;}
                Walk(It->GetActorLocation(),24,S==0);
                return false;
            }
            return Fail(TEXT("no exit"));
        }
        if(Step==EStep::Finish)
        {
            if(Elapsed<1)return false;
            if(PC->GetMenuScreen()!=3 || !UGameplayStatics::IsGamePaused(World) || !Mode->IsMissionComplete() || Scanner->IsEnabled() ||
                Mode->GetEvidenceCollected()!=3 || Mode->GetArrestedCount()!=1 ||
                !HasText(World,UWiraGamePanel::StaticClass(),TEXT("ORDER RESTORED")))
                return Fail(TEXT("wrong results"));
            if(!Reopened)
            {
                Shot(S==3?TEXT("TowerComplete"):S==1?TEXT("WalkResultMain"):TEXT("WalkEnd"));
                Go(EStep::Explore);return false;
            }
            if(S==3)
            {
                if(Mode->CanDeploy() || Mode->IsFinale() || Mode->FinaleTarget() || !Mode->CanStartFinale())return Fail(TEXT("early VIP or level travel"));
                LastWorld=World;
                if(!Click(World,TEXT("FINAL ENCOUNTER")))return Fail(TEXT("VIP button"));
                Go(EStep::Drop);return false;
            }
            LastWorld=World;
            if(!Click(World,TEXT("NEXT LEVEL")))return Fail(TEXT("next button"));
            Go(EStep::Travel);return false;
        }
        if(Step==EStep::Explore)
        {
            if(Elapsed<.5)return false;
            if(!Click(World,TEXT("CONTINUE EXPLORING")))return Fail(TEXT("explore button"));
            Go(EStep::Reopen);return false;
        }
        if(Step==EStep::Reopen)
        {
            if(Elapsed<.6)return false;
            if(!Mode->AwaitingDeployment() || !Mode->IsGameplayActive() || PC->IsMenuOpen() || PC->bShowMouseCursor || Scanner->IsEnabled() ||
               PC->IsMoveInputIgnored() || PC->IsLookInputIgnored())return Fail(TEXT("explore state"));
            Reopened=true;Go(EStep::Exit);return false;
        }
        if(Step==EStep::MenuAgain)
        {
            if(Elapsed<.45)return false;
            if(PC->GetMenuScreen()==2)
            {
                Test->AddInfo(FParse::Param(FCommandLine::Get(),TEXT("WiraStageProbe"))?
                    TEXT("WALK_SUCCESS stage probe to menu"):
                    TEXT("WALK_SUCCESS START, movement, lorry roof, nine puzzles, four arrests and ten pickups, deliberate deployment and re-entry, Level 3, menu"));
                return true;
            }
            if(!Click(World,TEXT("MAIN MENU")))return Fail(TEXT("MAIN MENU unavailable"));
            return false;
        }
        return false;
    }
};

class FMenuProbe : public IAutomationLatentCommand
{
    FAutomationTestBase* Test;
    const bool VR=FParse::Param(FCommandLine::Get(),TEXT("WiraVR"));
    const bool Quit=FParse::Param(FCommandLine::Get(),TEXT("WiraMenuQuit"));
    int32 Step=0;
    double Since=FPlatformTime::Seconds();

    bool Fail(const TCHAR* Reason)
    {
        Test->AddError(FString::Printf(TEXT("MENU_FAIL step=%d %s"),Step,Reason));
        return true;
    }
    void Next()
    {
        ++Step;
        Since=FPlatformTime::Seconds();
    }
    void Shot(const TCHAR* Name) const
    {
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%s"),Name,VR?TEXT("VR"):TEXT("PC")),true,true);
    }
    // Simulate a ray from in front of the world widget for the no-headset test.
    // Collision and pointer key dispatch still use the real widget component.
    bool ClickVR(AWiraVRCharacter* Pawn,FVector2D Pixel)
    {
        auto* Surface=Pawn?Pawn->VRPanel.Get():nullptr;
        auto* Pointer=Pawn?Pawn->WidgetPointer.Get():nullptr;
        if(!Surface||!Pointer||!Surface->GetUserWidgetObject()||Surface->GetDrawSize()!=FVector2D(1920,1080))return false;
        const auto Size=Surface->GetDrawSize();
        const auto Pivot=Surface->GetPivot();
        const FVector2D RenderPixel(Pixel.X*Size.X/1280.f,Pixel.Y*Size.Y/720.f);
        const FVector At=Surface->GetComponentTransform().TransformPosition(FVector(0,Size.X*Pivot.X-RenderPixel.X,Size.Y*Pivot.Y-RenderPixel.Y));
        const FVector Normal=Surface->GetForwardVector();
        FHitResult Hit;
        if(!Pawn->GetWorld()->LineTraceSingleByChannel(Hit,At+Normal*35,At-Normal*5,ECC_Visibility) || Hit.GetComponent()!=Surface)return false;
        Pointer->SetActive(true);
        Pointer->InteractionSource=EWidgetInteractionSource::Custom;
        Pointer->SetCustomHitResult(Hit);
        Pointer->TickComponent(.016f,LEVELTICK_PauseTick,&Pointer->PrimaryComponentTick);
        if(Pointer->GetHoveredWidgetComponent()!=Surface || !Pointer->IsOverHitTestVisibleWidget())return false;
        Pointer->PressPointerKey(EKeys::LeftMouseButton);
        Pointer->ReleasePointerKey(EKeys::LeftMouseButton);
        UE_LOG(LogTemp,Display,TEXT("MENU_VR_CLICK %s"),*Pixel.ToString());
        return true;
    }
public:
    explicit FMenuProbe(FAutomationTestBase* Owner):Test(Owner){}
    virtual bool Update() override
    {
        const double Elapsed=FPlatformTime::Seconds()-Since;
        if(Elapsed>35)return Fail(TEXT("timeout"));
        UWorld* W=nullptr;
        for(const auto& C:GEngine->GetWorldContexts())if(C.WorldType==EWorldType::Game)W=C.World();
        if(!W)return false;
        auto* PC=Cast<AWiraPlayerController>(W->GetFirstPlayerController());
        auto* Mode=W->GetAuthGameMode<AWiraGameMode>();
        auto* Pawn=PC?Cast<AWiraCharacter>(PC->GetPawn()):nullptr;
        if(!PC||!Mode||!Pawn)return false;
        auto* VRPawn=Cast<AWiraVRCharacter>(Pawn);
        if(bool(VRPawn)!=VR)return Fail(TEXT("unexpected pawn"));
        if(Step==4)
        {
            if(Mode->IsFrontEndMenu() || !Mode->GetSetup() || W->GetTimeSeconds()<.8f)return false;
            if(Mode->CampaignStage()!=0 || PC->IsMenuOpen() || !Mode->IsGameplayActive())return Fail(TEXT("START did not enter active Tutorial"));
            Test->AddInfo(FString::Printf(TEXT("MENU_PASS %s START, CONTROLS, BACK, Tutorial"),VR?TEXT("VR simulated world ray"):TEXT("PC mouse")));
            return true;
        }
        if(!Mode->IsFrontEndMenu())return Fail(TEXT("expected L_MainMenu"));
        if(PC->GetMenuScreen()!=2||Elapsed<.7)return false;
        auto Click=[&](const TCHAR* Caption,FVector2D Pixel){return VR?ClickVR(VRPawn,Pixel):WiraRoute::Click(W,Caption);};
        if(Step==0)
        {
            Shot(TEXT("MainMenu"));
            Next();return false;
        }
        if(Step==1)
        {
            if(Quit)
            {
                if(!Click(TEXT("QUIT"),{330,606}))return false;
                Test->AddInfo(TEXT("MENU_QUIT_CLICKED"));
                return true;
            }
            if(!Click(TEXT("CONTROLS"),{330,522}))return false;
            Next();return false;
        }
        if(Step==2)
        {
            Shot(TEXT("MainMenuControls"));
            Next();return false;
        }
        if(Step==3)
        {
            if(!bBackClicked)
            {
                if(!Click(TEXT("BACK"),{640,579}))return false;
                bBackClicked=true;Since=FPlatformTime::Seconds();return false;
            }
            if(!BackShot){Shot(TEXT("MainMenuReturned"));BackShot=true;Since=FPlatformTime::Seconds();return false;}
            if(!Click(TEXT("START"),{330,438}))return false;
            Next();return false;
        }
        return false;
    }
private:
    bool bBackClicked=false;
    bool BackShot=false;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWiraRouteTest,"Wira.Play.MainRoute",EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FWiraRouteTest::RunTest(const FString& Parameters)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("WiraRouteTest"))) { AddWarning(TEXT("Requires -WiraRouteTest and TutorialMap in -game mode")); return false; }
    ADD_LATENT_AUTOMATION_COMMAND(WiraRoute::FRoute(this));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWiraMenuTest,"Wira.Play.MainMenu",EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FWiraMenuTest::RunTest(const FString& Parameters)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("WiraMenuTest")))return false;
    ADD_LATENT_AUTOMATION_COMMAND(WiraRoute::FMenuProbe(this));
    return true;
}
#endif
