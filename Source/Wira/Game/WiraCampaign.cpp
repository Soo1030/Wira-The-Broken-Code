#include "Game/WiraGameMode.h"
#include "Game/WiraVRGameMode.h"
#include "Characters/WiraVRCharacter.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Kismet/GameplayStatics.h"
#include "Interaction/WiraFieldNode.h"
#include "Game/WiraGameInstance.h"
#include "Game/WiraMissionSetup.h"
#include "Game/WiraMedia.h"
#include "AI/WiraEnemyCharacter.h"
#include "Interaction/WiraLevelPortal.h"
#include "Interaction/WiraInteractables.h"
#include "Interaction/WiraPuzzleGateway.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Interaction/WiraPuzzleRoom.h"
#include "Interaction/WiraPuzzleVisuals.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

TSubclassOf<AGameModeBase> UWiraGameInstance::OverrideGameModeClass(TSubclassOf<AGameModeBase> Original,const FString& MapName,const FString& Options,const FString& Portal) const
{
    if(Original && Original->GetPathName()==TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonGameMode.BP_FirstPersonGameMode_C") &&
        (MapName==TEXT("Lvl2") || MapName==TEXT("Lvl_FirstPerson") ||
            (MapName.StartsWith(TEXT("UEDPIE_")) && (MapName.EndsWith(TEXT("_Lvl2")) || MapName.EndsWith(TEXT("_Lvl_FirstPerson"))))))
        return AWiraGameMode::StaticClass();
    return Super::OverrideGameModeClass(Original,MapName,Options,Portal);
}

namespace
{
UBoxComponent* Region(AActor* Owner,FVector Center,FVector HalfSize,bool Solid,FRotator Orientation=FRotator::ZeroRotator)
{
    auto* Box=NewObject<UBoxComponent>(Owner);
    Box->SetMobility(EComponentMobility::Static);
    Box->InitBoxExtent(HalfSize);
    Box->SetWorldLocationAndRotation(Center,Orientation);
    Box->SetCollisionProfileName(Solid?TEXT("BlockAll"):TEXT("NoCollision"));
    Box->SetGenerateOverlapEvents(false);
    Box->SetCanEverAffectNavigation(Solid);
    Owner->AddInstanceComponent(Box);
    Box->RegisterComponent();
    return Box;
}
void StreetCollision(UWorld* World)
{
    auto* Bounds=World->SpawnActor<AActor>();
    auto Solid=[Bounds](double X,double Y,double Z,double W,double D,double H)
    { Region(Bounds,FVector(X,Y,Z),FVector(W,D,H)*.5,true); };
    // TutorialMap owns the street, facade and perimeter BlockingVolumes.
    // Keep the existing sloped and rotated lorry supports in world coordinates.
    // The two planks have a common upper face rising from X1508 to the lorry roof.
    Region(Bounds,FVector(1049.17,657,413.72),FVector(572,155,6),true,FRotator(-37.15,0,0));
    Solid(350,1198,419,532,1472,708);
    Region(Bounds,FVector(2919,478,185),FVector(768,251,119),true,FRotator(0,34.93,0));
    TArray<UStaticMeshComponent*> Assembly;
    double Bottom=DBL_MAX;
    for(TActorIterator<AStaticMeshActor> It(World);It;++It)
    {
        auto* C=It->GetStaticMeshComponent();
        if(!C || !C->GetStaticMesh())continue;
        // Also support pre-migration maps in which the legacy grid has not been removed.
        if(C->GetStaticMesh()->GetPathName()==TEXT("/Engine/MapTemplates/SM_Template_Map_Floor.SM_Template_Map_Floor")
            && It->GetActorLocation().Equals(FVector(0,0,-.5),1))
        {
            It->SetActorHiddenInGame(true);
            It->SetActorEnableCollision(false);
            It->Destroy();
            continue;
        }
        if(!C->GetStaticMesh()->GetName().StartsWith(TEXT("L1_")))continue;
        const auto B=C->Bounds;
        const FVector P=B.Origin,E=B.BoxExtent;
        if(C->GetMaterial(0) && C->GetMaterial(0)->GetName().StartsWith(TEXT("L1_M008_tripo_material_75623f4c")))
        {
            if(It->GetActorLocation().Equals(FVector(-2209.49,896.83,917.78),1.0))
            { Assembly.Add(C); Bottom=FMath::Min(Bottom,P.Z-E.Z); }
            continue;
        }
    }
    if(Assembly.Num()==9 && FMath::Abs(Bottom-67)<30)
        for(auto* C:Assembly)
        {
            C->SetMobility(EComponentMobility::Movable);
            C->AddWorldOffset(FVector(0,0,67.1-Bottom));
        }
    UE_LOG(LogTemp,Display,TEXT("WIRA_STREET portal pieces=%d base=%.2f"),Assembly.Num(),Bottom);
}
// Preserve the Rooms06 layout and the original WiraPuzzleStation state machines.
// A reward-free training visit uses the existing circuit and return flow.
// It never consumes the arrest Codex or becomes a prerequisite for combat.
void BuildLinkExercise(UWorld* W)
{
    auto* Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Rooms06/M_WiraPalette.M_WiraPalette"));
    const FTransform PadT(FVector(1320,245,68)),RoomT(FVector(1200,1200,15500));
    const FTransform PanelT(FRotator(0,180,0),RoomT.GetLocation()+FVector(350,0,145));
    auto* Room=W->SpawnActorDeferred<AWiraPuzzleRoom>(AWiraPuzzleRoom::StaticClass(),RoomT);
    auto* Gate=W->SpawnActorDeferred<AWiraPuzzleGateway>(AWiraPuzzleGateway::StaticClass(),PadT);
    auto* Station=W->SpawnActorDeferred<AWiraPuzzleStation>(AWiraPuzzleStation::StaticClass(),PanelT);
    Gate->Station=Station;
    Gate->Room=Room;
    Gate->bEvidenceRequired=true;
    Gate->ReturnPoint=W->SpawnActor<ATargetPoint>(FVector(1030,221,69),FRotator::ZeroRotator);
    Gate->PaletteMaterial=Room->PaletteMaterial=Station->PaletteMaterial=Ink;
    Room->Station=Station;
    Room->RoomTitle=FText::FromString(TEXT("UPLINK PRACTICE"));
    Station->PuzzleKind=EWiraPuzzleKind::Circuit;
    Station->bTrainingExercise=true;
    Station->SessionGateway=Gate;
    Station->FinishSpawning(PanelT);
    Room->FinishSpawning(RoomT);
    Gate->FinishSpawning(PadT);
}
void BuildRepairRooms(UWorld* W,int32 Chapter)
{
    auto* Palette=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Rooms06/M_WiraPalette.M_WiraPalette"));
    if(!Palette){UE_LOG(LogTemp,Error,TEXT("Wira: industrial palette missing"));return;}
    struct FEntry { FVector Pad,Return,Core; EWiraPuzzleKind Kind; const TCHAR* Title; };
    const FEntry YardEntries[]={
        {{-560,1320,0},{-810,1310,0},{-785,1490,65},EWiraPuzzleKind::Pressure,TEXT("COOLANT PRESSURE")},
        {{-1510,2160,0},{-1510,1890,0},{-1530,2410,65},EWiraPuzzleKind::Timing,TEXT("MACHINE SIGNALS")},
        {{-300,3050,0},{-585,3060,0},{-825,3070,65},EWiraPuzzleKind::Crane,TEXT("CORE CARGO ROUTE")}
    };
    // Z is the measured top of the support surface, not the mesh pivot.
    const FEntry TowerEntries[]={
        {{-250,-1480,1700},{-503,-1460,1700},{-511,-1600,1768},EWiraPuzzleKind::Firewall,TEXT("PERIMETER FIREWALL")},
        {{200,1260,1803},{-48,1020,1803},{60,1120,1870},EWiraPuzzleKind::Memory,TEXT("CORE AUTHENTICATION")},
        {{-935,3175,2447},{-635,3210,2447},{-688,3370,2515},EWiraPuzzleKind::Integrity,TEXT("LEGAL RECORD INTEGRITY")}
    };
    const bool Tower=Chapter==3;
    const auto* Entries=Tower?TowerEntries:YardEntries;
    for(int32 I=0;I<3;++I)
    {
        const auto& Entry=Entries[I];
        const FTransform PadT(Entry.Pad),RoomT(FVector(-1500+I*2200,1900,15500));
        const FTransform PanelT(FRotator(0,180,0),RoomT.GetLocation()+FVector(350,0,145));
        const FTransform ItemT(FRotator::ZeroRotator,Entry.Core,FVector(.40));
        auto* Item=W->SpawnActorDeferred<AWiraEvidencePickup>(AWiraEvidencePickup::StaticClass(),ItemT);
        Item->CodexID=FName(*FString::Printf(TEXT("L%02d_%02d"),Chapter,I+1));
        Item->DisplayName=FText::FromString(FString::Printf(TEXT("%s %02d"),Tower?TEXT("Codex Sphere"):TEXT("Data Core"),I+1));
        Item->CollectibleKind=Tower?EWiraCollectibleKind::CodexSphere:EWiraCollectibleKind::DataCore;
        Item->bStartLocked=true;
        Item->bHideWhileLocked=true;
        Item->FallbackMaterial=Palette;
        Item->FinishSpawning(ItemT);
        auto* Room=W->SpawnActorDeferred<AWiraPuzzleRoom>(AWiraPuzzleRoom::StaticClass(),RoomT);
        auto* Gate=W->SpawnActorDeferred<AWiraPuzzleGateway>(AWiraPuzzleGateway::StaticClass(),PadT);
        auto* Station=W->SpawnActorDeferred<AWiraPuzzleStation>(AWiraPuzzleStation::StaticClass(),PanelT);
        Gate->Station=Station;
        Gate->Room=Room;
        Gate->EntranceNumber=I+1;
        Gate->ReturnPoint=W->SpawnActor<ATargetPoint>(Entry.Return,FRotator::ZeroRotator);
        Gate->CollectionStage=Room->CollectionStage=Chapter;
        Gate->PaletteMaterial=Room->PaletteMaterial=Station->PaletteMaterial=Palette;
        Room->Station=Station;
        Room->RoomTitle=FText::FromString(Entry.Title);
        Station->PuzzleKind=Entry.Kind;
        Station->Reward=Item;
        Station->SessionGateway=Gate;
        Station->FinishSpawning(PanelT);
        Room->FinishSpawning(RoomT);
        Gate->FinishSpawning(PadT);
        UE_LOG(LogTemp,Display,TEXT("WIRA_PAD stage=%d %s %s ready=%d"),Chapter,Entry.Title,*Item->GetCodexID().ToString(),Station->CanStartRoomVisit());
    }
}
void BuildTerminalRamp(UWorld* W)
{
    // Main street Z25 to landing Z126. Between the two handrails, facing -Y.
    auto* Ramp=W->SpawnActor<AStaticMeshActor>();
    auto* C=Ramp->GetStaticMeshComponent();
    C->SetMobility(EComponentMobility::Movable);
    C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    C->SetCollisionProfileName(TEXT("BlockAll"));
    C->SetWorldTransform(FTransform(FRotator(20,-90,0),FVector(51,-1360,66),FVector(3.18,2.0,.20)));
    WiraPuzzleVisuals::Skin(C,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Rooms06/M_WiraPalette.M_WiraPalette")),FLinearColor(.035,.108,.155));
}

}

void AWiraGameMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    auto* W=GetWorld();
    const FString Map=W->GetOutermost()->GetName().Replace(*W->StreamingLevelsPrefix,TEXT(""));
    bFrontEndMenu=Map==TEXT("/Game/Maps/L_MainMenu");
    Stage=Map==TEXT("/Game/Maps/TutorialMap")?0:Map==TEXT("/Game/Maps/Main")?1:Map==TEXT("/Game/FirstPerson/Lvl2")?2:Map==TEXT("/Game/FirstPerson/Lvl_FirstPerson")?3:-1;
    // A URL option preserves the PC/VR selection across absolute map travel.
    if((bFrontEndMenu || Stage>=0) && (GetClass()==StaticClass() || GetClass()==AWiraVRGameMode::StaticClass()))
    {
        const bool VR=DefaultPawnClass && DefaultPawnClass->IsChildOf(AWiraVRCharacter::StaticClass());
        const bool Requested=PLATFORM_ANDROID || UGameplayStatics::HasOption(Options,TEXT("WiraVR")) ||
            FParse::Param(FCommandLine::Get(),TEXT("WiraVR")) || FParse::Param(FCommandLine::Get(),TEXT("vr")) ||
            (GEngine && GEngine->IsStereoscopic3D());
        if(VR || Requested)DefaultPawnClass=AWiraVRCharacter::StaticClass();
    }
    if(Stage<0 || bSpawnGrayboxMission || (GetClass()!=StaticClass() && GetClass()!=AWiraVRGameMode::StaticClass())){Stage=-1;return;}
    for(TActorIterator<AWiraMissionSetup> It(W);It;++It)
        if(Stage!=1 || It->CollectionStage!=1){Stage=-1;return;}
    const FVector Starts[]={FVector(6940,280,176),FVector(40,2250,125),FVector(-1160,980,105),FVector(-1599,-1380,1852.01)};
    const float Yaws[]={166,-90,55,0};
    // Respect the authored tutorial start across START, retry and map travel.
    if(Stage==0 || Stage==3)
        for(TActorIterator<APlayerStart> It(W);It;++It)
        {
            CampaignStart=*It;
            break;
        }
    if(!CampaignStart)CampaignStart=W->SpawnActor<APlayerStart>(Starts[Stage],FRotator(0,Yaws[Stage],0));
    if(Stage==0)StreetCollision(W);
    if(Stage==3)
    {
        // Close the measured gaps between the stair treads and the landing lips.
        auto* Supports=W->SpawnActor<AActor>();
        auto Ramp=[Supports](FVector Low,FVector High,float Width)
        {
            const auto Dir=(High-Low).Rotation();
            Region(Supports,(Low+High)*.5-Dir.RotateVector(FVector(0,0,8)),FVector((High-Low).Size()*.5+3,Width*.5,8),true,Dir);
        };
        Ramp({-226,523,1700},{-226,747,1805},342);
        Ramp({506,1480,1805},{992,1480,2112},415);
        Ramp({990,1480,2112},{1055,1480,2112},415);
        Ramp({1238,2103,2112},{1238,2880,2449},258);
        Ramp({1238,2878,2449},{1238,2935,2449},258);
        Ramp({-1570,2946,2449},{-1570,2180,2783},340);
        Ramp({-1570,2182,2783},{-1570,2110,2783},340);
    }
    if(Stage==1)
    {
        BuildTerminalRamp(W);
    }
}

void AWiraGameMode::SetupCampaign()
{
    if(Stage<0)return;
    auto* W=GetWorld();
    for(TActorIterator<AWiraMissionSetup> It(W);It;++It)Setup=*It;
    if(!Setup)
    {
        Setup=W->SpawnActor<AWiraMissionSetup>();
        Setup->ConfigureCollectionStage(Stage);
    }
    Setup->bShowMainMenuAtStart=Stage==0;
    Setup->bRequireTerminal=false;
    Setup->MissionBriefing=FText::FromString(Stage==0 ? TEXT("Follow the road to the blue portal.") :
        TEXT("[R] Focus on faults to open repair pads. Solve each and collect its Codex."));
    Setup->RequiredCodex=WiraRules::CollectionCountForStage(Stage);
    Setup->MissionTitle=FText::FromString(Stage==0?TEXT("TRAINING  //  NEO-NUSANTARA"):Stage==1?TEXT("LEVEL 1  //  THE SLUMS"):Stage==2?TEXT("LEVEL 2  //  INDUSTRIAL DISTRICT"):TEXT("LEVEL 3  //  CORE TOWER"));
    Setup->CompletionMessage=FText::FromString(Stage==0?TEXT("TRAINING COMPLETE  /  Proceed to Level 1 through the blue portal."):Stage==1?TEXT("Evidence secured. Walk up the ramp to the exit terminal."):Stage==2?TEXT("Power restored. Deploy to Core Tower."):TEXT("Core Tower secure. Deploy to the final encounter."));
    if(Stage==0)
    {
        BuildLinkExercise(W);
        Setup->NextLevel=TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Maps/Main.Main")));
        auto* Gate=W->SpawnActor<AWiraLevelPortal>(FVector(-1430,805,208),FRotator::ZeroRotator);
        Gate->Trigger->SetBoxExtent(FVector(175,375,170));
        Gate->NextLevel=Setup->NextLevel;
        TrainingPortal=Gate;
        if(auto* Hum=WiraMedia::Sound(TEXT("sfx_stungun_hum")))
        {
            auto* Zone=NewObject<USoundAttenuation>(Gate);
            Zone->Attenuation.AttenuationShapeExtents=FVector(110,0,0);
            Zone->Attenuation.FalloffDistance=800;
            Zone->Attenuation.bSpatialize=true;
            UGameplayStatics::SpawnSoundAttached(Hum,Gate->Trigger,NAME_None,FVector::ZeroVector,
                EAttachLocation::KeepRelativeOffset,true,.18f,1.f,0.f,Zone);
        }
    }
    if(Stage>=2)
    {
        if(Stage==2)Setup->NextLevel=TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/FirstPerson/Lvl_FirstPerson.Lvl_FirstPerson")));
        else
        {
            // Only the imported tower instances use the conventional LOD for translucent glass.
            // No mesh, material, or external actor package is resaved.
            int32 Glass=0;
            for(TActorIterator<AStaticMeshActor> It(W);It;++It)
            {
                auto* C=It->GetStaticMeshComponent();
                if(!C || !C->GetStaticMesh())continue;
                const FString Object=C->GetStaticMesh()->GetPathName();
                if(Object==TEXT("/Game/assets/assetslvl3/StaticMeshes/Object_2_001.Object_2_001") ||
                   Object==TEXT("/Game/assets/assetslvl3/StaticMeshes/Cube_039_Property_Scanner_001_0.Cube_039_Property_Scanner_001_0"))
                {
                    C->SetForceDisableNanite(true);
                    Glass+=C->IsForceDisableNanite()?1:0;
                }
            }
            UE_LOG(LogTemp,Display,TEXT("TOWER_GLASS fallback=%d"),Glass);
            Setup->NextLevel.Reset();
            Setup->MissionBriefing=FText::FromString(TEXT("[R] Inspect the entry scanners, central core and upper server bank."));
        }
        BuildRepairRooms(W,Stage);
    }
    if(Stage>0)ConfigureDeployment();
    if(Stage==0)
    {
        FTransform Transform(FVector(-615,565,141));
        Transform.SetScale3D(FVector(.35));
        auto* Item=W->SpawnActorDeferred<AWiraEvidencePickup>(AWiraEvidencePickup::StaticClass(),Transform);
        Item->CodexID=TEXT("Training_01");
        Item->bStartLocked=true;
        Item->FallbackMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Rooms06/M_WiraPalette.M_WiraPalette"));
        Item->DisplayName=FText::FromString(TEXT("Training Codex"));
        Item->FinishSpawning(Transform);
    }
    if(auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(W);Nav && Nav->GetNavigationBounds().Num()==0)
    {
        const FVector Centers[]={FVector(1950,810,200),FVector(40,310,190),FVector(-770,2050,200),FVector(0,1000,2300)};
        auto* Volume=W->SpawnActor<ANavMeshBoundsVolume>(Centers[Stage],FRotator::ZeroRotator);
        if(Volume)
        {
            Region(Volume,Centers[Stage],Stage==3?FVector(2050,3050,840):Stage==0?FVector(5950,2250,500):FVector(2700,3400,500),false);
            Nav->OnNavigationBoundsUpdated(Volume);
        }
    }
    // One deferred spawn per map. Keep the original middle street and north yard patrols.
    {
        const FVector P=Stage==0?FVector(160,230,168):Stage==1?FVector(110,40,125):Stage==2?FVector(-45,3200,102):FVector(-490,3180,2545);
        FTransform T(FRotator(0,Stage==0?0:90,0),P);
        auto* E=W->SpawnActorDeferred<AWiraEnemyCharacter>(AWiraEnemyCharacter::StaticClass(),T,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
        if(!E){ UE_LOG(LogTemp,Error,TEXT("Wira: campaign suspect spawn failed")); return; }
        E->EnemyKind=Stage==1?EWiraEnemyKind::MatRempit:Stage==2?EWiraEnemyKind::CableThief:Stage==3?EWiraEnemyKind::Scavenger:EWiraEnemyKind::Training;
        E->bTrainingPassive=Stage==0;
        E->DetectionRange=Stage==0?1800.f:Stage==1?745.f:930.f;
        if(Stage==3)
        {
            auto Post=[W](int X,int Y){return W->SpawnActor<ATargetPoint>(FVector(X,Y,2540),FRotator::ZeroRotator);};
            E->PatrolPoints={Post(-585,3160),Post(325,3125)};
            E->Cover={Post(110,3190),Post(498,3160)};
            E->RetreatPoints={Post(-670,3160),Post(898,3240)};
        }
        else if(Stage!=0)
            for(double D:{-165.,165.})
                E->PatrolPoints.Add(W->SpawnActor<ATargetPoint>(P+FVector(0,D,0),FRotator::ZeroRotator));
        E->FinishSpawning(T);
        UE_LOG(LogTemp,Display,TEXT("WIRA_SUSPECT %s %s"),*E->GetName(),*E->GetActorLocation().ToString());
    }
}

bool AWiraGameMode::MovementReady() const
{
    return TutorialActions.Contains(EWiraAction::Move) && TutorialActions.Contains(EWiraAction::Turn)
        && TutorialActions.Contains(EWiraAction::Sprint) && TutorialActions.Contains(EWiraAction::Jump);
}
int32 AWiraGameMode::MissionSeconds() const
{
    return FMath::Max(0,FMath::FloorToInt((FinishedAt<0?GetWorld()->GetTimeSeconds():FinishedAt)-StartedAt));
}
void AWiraGameMode::RequestBearing()
{
    if(!IsGameplayActive() || IsPuzzleVisitActive())return;
    BearingUntil=GetWorld()->GetTimeSeconds()+BearingSeconds;
    OnHUDChanged.Broadcast();
}
FString AWiraGameMode::Guidance() const
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!PC || Stage<0 || IsPuzzleVisitActive())return {};
    FVector Eye;FRotator View; PC->GetPlayerViewPoint(Eye,View);
    FString Label;FVector Destination=Eye;double Best=DBL_MAX;
    AActor* Candidate=nullptr;
    auto Consider=[&](AActor* A,const TCHAR* Name)
    {
        const double D=FVector::Dist2D(Eye,A->GetActorLocation());
        if(D<Best){Best=D;Label=Name;Destination=A->GetActorLocation();Candidate=A;}
    };
    if(Stage==0 && !MovementReady())return TEXT("Follow the open lane past the trailer");
    if(bTravelRequested)return {};
    if(AwaitingDeployment())
    {
        if(Stage==0 && TrainingPortal.IsValid())Consider(TrainingPortal.Get(),TEXT("BLUE PORTAL"));
        else if(Deployment.IsValid())
        {
            Destination=Deployment->AimPoint();
            Best=FVector::Dist(Eye,Destination);
            Label=TEXT("DEPLOYMENT TERMINAL");
        }
    }
    else if(Stage==0 && !TrainingReady())
    {
        auto* Panel=FieldNode(FieldNode(0) && FieldNode(0)->IsLogged()?1:0);
        if(Panel)Consider(Panel,*(Panel->Label()+(Panel->IsScanned()?TEXT("  [E]"):Investigating()?TEXT("  /  FOCUS"):TEXT("  [R]"))));
    }
    else if(GetArrestedCount()<RequiredArrests())
    {
        for(TActorIterator<AWiraEnemyCharacter> It(GetWorld());It;++It)
            if(!It->IsDefeated && (Stage!=3 || It->VisibleToPlayer()) && (Stage==0 || SystemsOnline()==3 || It->IsDowned() ||
                FVector::Dist2D(Eye,It->GetActorLocation())<490))Consider(*It,It->IsDowned()?TEXT("ARREST  [E]"):TEXT("SUSPECT"));
    }
    if(GetEvidenceCollected()<GetEvidenceRequired())
    {
        for(TActorIterator<AWiraEvidencePickup> It(GetWorld());It;++It)
            if(!It->IsPickupLocked() && !It->IsCollected())Consider(*It,Stage==2?TEXT("DATA CORE  [E]"):Stage==1?TEXT("FRAGMENT  [E]"):TEXT("CODEX  [E]"));
        if(Stage!=0 && !AwaitingDeployment() && TrackedFile.IsValid() && !TrackedFile->IsResolved() &&
            TrackedFile->Gateway && SystemsOnline()==GetEvidenceCollected() &&
            (Label.IsEmpty() || (Investigating() && Best>330)))
        {
            auto* File=TrackedFile.Get();
            Best=DBL_MAX;
            if(File->IsLogged() && !File->Gateway->IsHidden())
                Consider(File->Gateway,*(File->Destination()+TEXT("  /  ")+File->Gateway->ScanStatus()));
        }
        if(Label.IsEmpty() && Stage>0)
        {
            for(auto Weak:Devices)
                if(auto* File=Weak.Get();File && !File->IsLogged() && !File->IsResolved())
                    Consider(File,Investigating()?TEXT("SIGNAL  /  HOLD FOCUS"):TEXT("TRACE FAULT  [R]"));
            for(TActorIterator<AWiraPuzzleGateway> It(GetWorld());It;++It)
                if(It->CanAccess())Consider(*It,*FString::Printf(TEXT("PAD %02d  /  STAND 1s"),It->EntranceNumber));
        }
    }
    if(Label.IsEmpty()){NearDestination.Reset();return {};}
    if(!AwaitingDeployment())
    {
        const bool Near=Best<=NearGuidanceCm+(Candidate && NearDestination.Get()==Candidate?GuidanceMarginCm:0.f);
        NearDestination=Near?Candidate:nullptr;
        if(!Near && GetWorld()->GetTimeSeconds()>=BearingUntil)return {};
    }
    if(!Investigating() && Cast<AWiraFieldNode>(Candidate) && Stage>0)
        return TEXT("[R] Enter Detective Mode to trace the fault");
    const double Y=FRotator::NormalizeAxis((Destination-Eye).Rotation().Yaw-View.Yaw);
    return FString::Printf(TEXT("%s   /   %.1f m   /   %s"),*Label,Best*.01,FMath::Abs(Y)>140?TEXT("Turn around"):Y>24?TEXT("Right"):Y< -24?TEXT("Left"):TEXT("Ahead"));
}
AWiraExitTerminal* AWiraGameMode::GetDeploymentTerminal() const { return Deployment.Get(); }
AActor* AWiraGameMode::ResolveInteraction(AActor* Hit) const
{
    return Deployment.IsValid() && Deployment->OwnsSurface(Hit) ? Deployment.Get() : Hit;
}
void AWiraGameMode::ConfigureDeployment()
{
    // Imported pivots sit outside both kiosks. Bind only the verified mesh at the exit.
    const bool Slums=Stage==1;
    const FString Asset=Slums?TEXT("/Game/MyAssets/wallshutter/StaticMeshes/Cube_004.Cube_004"):
        TEXT("/Game/assets/endingTerminalSlums/StaticMeshes/Cube_004.Cube_004");
    const FVector Center=Stage==3?FVector(-1435.5,510,2925):Slums?FVector(55,-1882,224):FVector(-1988,4414,212);
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
    {
        auto* Mesh=It->GetStaticMeshComponent();
        if(!Mesh || !Mesh->GetStaticMesh() || Mesh->GetStaticMesh()->GetPathName()!=Asset ||
            !Mesh->Bounds.Origin.Equals(Center,8))continue;
        const FVector Out=(Slums || Stage==3)?FVector::RightVector:FVector::ForwardVector;
        FVector Face=Mesh->Bounds.Origin+Out*(Mesh->Bounds.BoxExtent|Out);
        Face.Z=Mesh->Bounds.Origin.Z-Mesh->Bounds.BoxExtent.Z+102;
        AWiraExitTerminal* Console=nullptr;
        for(TActorIterator<AWiraExitTerminal> Screen(GetWorld());Screen;++Screen)
            if(Screen->GetActorLocation().Equals(Center,12)){Console=*Screen;break;}
        if(!Console)Console=GetWorld()->SpawnActor<AWiraExitTerminal>(Face,Out.Rotation());
        if(!Console)break;
        Deployment=Console;
        Console->Configure(*It,Face,Out);
        Console->SetUnlocked(AwaitingDeployment());
        UE_LOG(LogTemp,Display,TEXT("WIRA_DEPLOY stage=%d surface=%s actor=%s point=%s"),Stage,*It->GetName(),*Console->GetName(),*Face.ToString());
        return;
    }
    // A streamed World Partition cell may not have joined the world on the first tick.
    GetWorldTimerManager().SetTimer(DeploymentProbe,this,&AWiraGameMode::ConfigureDeployment,1.f,false);
}
void AWiraGameMode::SetMenuAudio(int32 Screen)
{
    const int Track=Screen==2?0:Stage==3?3:Stage==2?2:1;
    if(Track==LastTrack || (Stage<0 && !bFrontEndMenu))return;
    LastTrack=Track;
    if(Music)Music->Stop();
    if(Ambience)Ambience->Stop();
#if WITH_DEV_AUTOMATION_TESTS
    const bool bCaptureFX=FParse::Param(FCommandLine::Get(),TEXT("WiraReviewAudio")) && FParse::Param(FCommandLine::Get(),TEXT("WiraRouteTest"));
    if(!bCaptureFX)
#endif
    Music=UGameplayStatics::SpawnSound2D(this,WiraMedia::Sound(Track==0?TEXT("bgm_main_menu"):Track==1?TEXT("bgm_level1_slums"):Track==3?TEXT("bgm_level3_core"):TEXT("bgm_level2_industrial")),.16f);
    if(Track)Ambience=UGameplayStatics::SpawnSound2D(this,WiraMedia::Sound(Track==1?TEXT("amb_level1_slums"):Track==3?TEXT("amb_level3_core"):TEXT("amb_level2_industrial")),.24f);
}
