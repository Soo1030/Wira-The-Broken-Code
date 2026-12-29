#include "Interaction/WiraPuzzleGateway.h"
#include "Interaction/WiraFoundry.h"
#include "Interaction/WiraFieldNode.h"
#include "Game/WiraMedia.h"
#include "Characters/WiraCharacter.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Interaction/WiraInteractables.h"
#include "Interaction/WiraPuzzleRoom.h"
#include "Interaction/WiraPuzzleVisuals.h"
#include "UI/WiraRoomHUD.h"
#include "Characters/WiraVRCharacter.h"
#include "Camera/CameraComponent.h"
#include "Game/WiraGameMode.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/WorldPartitionStreamingSourceComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
namespace
{
// Only the normal fade/streaming transitions may move a character between
// the street and a remote room. Reject obstructed destinations.
bool CrossRoomThreshold(ACharacter* Player,FVector Goal,const FRotator& Facing)
{
    if(!IsValid(Player) || !Player->GetWorld()->FindTeleportSpot(Player,Goal,Facing))return false;
    if(auto* XR=Cast<AWiraVRCharacter>(Player))
    {
        // Translate under the existing fade, never impose a new HMD orientation.
        FCollisionQueryParams Q(SCENE_QUERY_STAT(WiraVRDestination),false,Player);
        const FVector Head=Goal+FVector(0,0,XR->GetGameplayCamera()->GetComponentLocation().Z-XR->GetActorLocation().Z);
        if(Player->GetWorld()->OverlapBlockingTestByChannel(Head,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(12),Q))return false;
        return Player->SetActorLocation(Goal,false,nullptr,ETeleportType::TeleportPhysics);
    }
    return Player->SetActorLocationAndRotation(Goal,Facing,false,nullptr,ETeleportType::TeleportPhysics);
}
}
AWiraPuzzleGateway::AWiraPuzzleGateway()
{
    PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickInterval=.05f;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Trigger=CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));Trigger->SetupAttachment(RootComponent);
    Trigger->SetRelativeLocation(FVector(0,0,90));Trigger->SetBoxExtent(FVector(140,140,100));
    Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    Trigger->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);Trigger->SetGenerateOverlapEvents(true);Trigger->SetCanEverAffectNavigation(false);
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    for(int I=0;I<7;++I)
    {
        auto* Mesh=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Pad%d"),I));Mesh->SetupAttachment(RootComponent);
        Mesh->SetStaticMesh(Cube);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);Mesh->SetCanEverAffectNavigation(false);PadParts.Add(Mesh);
    }
    PadParts[0]->SetRelativeScale3D(FVector(2.8f,2.8f,.025f));PadParts[0]->SetRelativeLocation(FVector(0,0,2));
    for(int I=0;I<4;++I)
    {const bool Along=I<2;PadParts[I+1]->SetRelativeLocation(FVector(Along?0:(I==2?-140:140),Along?(I==0?-140:140):0,4));PadParts[I+1]->SetRelativeScale3D(Along?FVector(2.85f,.045f,.035f):FVector(.045f,2.85f,.035f));}
    PadParts[5]->SetRelativeScale3D(FVector(.7f,.7f,.03f));PadParts[5]->SetRelativeLocation(FVector(0,0,4));PadParts[5]->SetRelativeRotation(FRotator(0,45,0));
    PadParts[6]->SetRelativeScale3D(FVector(.5f,.5f,.03f));PadParts[6]->SetRelativeLocation(FVector(0,0,6));PadParts[6]->SetRelativeRotation(FRotator(0,45,0));
    Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));Label->SetupAttachment(RootComponent);WiraPuzzleVisuals::Text(Label,12);Label->SetRelativeLocation(FVector(0,0,90));
    Hint=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Hint"));Hint->SetupAttachment(RootComponent);WiraPuzzleVisuals::Text(Hint,7);Hint->SetRelativeLocation(FVector(0,0,64));
    ReturnSource=CreateDefaultSubobject<UWorldPartitionStreamingSourceComponent>(TEXT("KeepReturnAreaLoaded"));
}
void AWiraPuzzleGateway::OnConstruction(const FTransform& T){Super::OnConstruction(T);UpdateStyle();}
void AWiraPuzzleGateway::BeginPlay()
{
    Super::BeginPlay();
    ReturnSource->DisableStreamingSource();
    SetPadLive(false);
    SetActorHiddenInGame(true);
}
void AWiraPuzzleGateway::SetPadLive(bool Live)
{
    Trigger->SetCollisionEnabled(Live?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    Trigger->SetGenerateOverlapEvents(Live);
}
bool AWiraPuzzleGateway::CanAccess() const
{
    const auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    return M && M->HasClearance(this) && !IsHidden() && RevealStart<0 && IsValid(Station) && !Station->IsSolved();
}
bool AWiraPuzzleGateway::CanCommitEntry() const
{
    return Flow.Current==WiraRoomRules::Phase::Entering && !Visitor.IsValid() && !bStepOff &&
        ConfigurationOK() && CanAccess() && Station->IsAreaClear() && Station->CanStartRoomVisit();
}
EWiraGatePhase AWiraPuzzleGateway::AccessPhase() const
{
    if(IsHidden())return EWiraGatePhase::HiddenLocked;
    if(RevealStart>=0)return EWiraGatePhase::Activating;
    if(IsValid(Station) && Station->IsSolved())return EWiraGatePhase::Completed;
    return Visitor.IsValid()?EWiraGatePhase::InProgress:EWiraGatePhase::Available;
}
void AWiraPuzzleGateway::RefreshAccess()
{
    auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(!M || !M->HasClearance(this))
    {
        if(!IsHidden()){SetPadLive(false);SetActorHiddenInGame(true);}
        Flow.Charge=0;
        RevealStart=-1;
        return;
    }
    const float Now=GetWorld()->GetTimeSeconds();
    if(IsHidden())
    {
        SetActorHiddenInGame(false);
        if(const auto* Node=M->GateFile(this); Node && !Station->IsSolved())
        {
            RevealStart=Now;
            if(!Halo)
                Halo=WiraFoundry::Attach(this,RootComponent,WiraFoundry::Mesh(TEXT("LinkHalo")),FVector(0,0,9));
            WiraPuzzleVisuals::Skin(Halo,PaletteMaterial,FLinearColor(.055,2.1,3.4));
            WiraMedia::Play(this,TEXT("sfx_ui_navigate"));
            UE_LOG(LogTemp,Display,TEXT("GATE_REVEAL id=%s pad=%s"),*Node->File.EvidenceID.ToString(),*GetActorLocation().ToString());
        }
        else SetPadLive(!Station->IsSolved());
    }
    if(RevealStart>=0)
    {
        const float T=FMath::Clamp((Now-RevealStart)/FMath::Clamp(RevealSeconds,.5f,1.f),0.f,1.f);
        const float R=FMath::SmoothStep(0.f,1.f,T);
        Halo->SetVisibility(T<1);
        Halo->SetRelativeLocation(FVector(0,0,9+99*(1-R)));
        Halo->SetRelativeScale3D(FVector(.15+1.22*R,.15+1.22*R,1));
        Halo->SetRelativeRotation(FRotator(0,100*R,0));
        for(int I=0;I<PadParts.Num();++I)PadParts[I]->SetVisibility(T>=.12f+.078f*I);
        Label->SetVisibility(T>.56f);
        Hint->SetVisibility(T>.84f);
        // Trigger is disabled during reveal. Capture a pawn already here, including its capsule radius.
        if(auto* P=Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this,0)))
            bStepOff=Trigger->Bounds.GetBox().Intersect(P->GetCapsuleComponent()->Bounds.GetBox());
        if(T>=1)
        {
            RevealStart=-1;
            SetPadLive(true);
            UE_LOG(LogTemp,Display,TEXT("GATE_LIVE pad=%d stepOff=%d"),EntranceNumber,int(bStepOff));
        }
    }
    if(Station->IsSolved() && Trigger->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)SetPadLive(false);
}
bool AWiraPuzzleGateway::ConfigurationOK() const
{return IsValid(Station)&&IsValid(Room)&&IsValid(ReturnPoint)&&PaletteMaterial&&Room->PaletteMaterial&&Station->PaletteMaterial&&Room->Station==Station&&Station->SessionGateway==this&&Station->GetWorld()==GetWorld()&&Room->GetWorld()==GetWorld()&&ReturnPoint->GetWorld()==GetWorld();}
void AWiraPuzzleGateway::Tell(const FString& Message) const
{if(auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()))M->ShowFeedback(FText::FromString(Message),4);}
void AWiraPuzzleGateway::UpdateStyle()
{
    FLinearColor Color=WiraPuzzleVisuals::Accent(CollectionStage);
    FString Message=TEXT("STEP ON PAD / HOLD 1 SECOND");
    if(GetWorld()&&GetWorld()->IsGameWorld())
    {
        if(!ConfigurationOK()){Color=FLinearColor(1,.15f,.1f);Message=TEXT("SETUP INCOMPLETE");}
        else if(Station->IsSolved()){Color=FLinearColor(.1f,1,.45f);Message=Station->IsTrainingExercise()?TEXT("LINK ONLINE"):Station->Reward && Station->Reward->IsCollected()?TEXT("COMPLETE / EVIDENCE SECURED"):TEXT("COMPLETE / COLLECT YOUR REWARD");}
        else if(RevealStart>=0){Color=FLinearColor(.04,1,1.8);Message=TEXT("GATEWAY ACTIVATED");}
        else if(bStepOff)Message=TEXT("STEP OFF AND RE-ENTER");
        else if(!Station->CanStartRoomVisit()){Color=FLinearColor(1,.15f,.1f);Message=TEXT("CHECK MISSION SETUP / REWARD LINKS");}
        else if(!Station->IsAreaClear()){Color=FLinearColor(1,.45f,.08f);Message=TEXT("ARREST AREA GUARDS FIRST");}
        else if(Flow.Charge>0)Message=FString::Printf(TEXT("CONNECTING %d%% / STAY ON PAD"),FMath::Clamp(FMath::RoundToInt(Flow.Charge*100),0,100));
    }
    const float Pulse=GetWorld()&&GetWorld()->IsGameWorld()?1.6f+.2f*FMath::Sin(GetWorld()->GetTimeSeconds()*2.f):1.8f;
    for(int I=0;I<PadParts.Num();++I)WiraPuzzleVisuals::Skin(PadParts[I].Get(),PaletteMaterial,I==0||I==6?FLinearColor(.015f,.035f,.065f):Color*Pulse);
    Label->SetText(FText::FromString(FString::Printf(TEXT("%02d / %s"),EntranceNumber,*GetVisitTitle().ToString())));Hint->SetText(FText::FromString(Message));
    Label->SetTextRenderColor(Color.ToFColor(true));
}
void AWiraPuzzleGateway::LockInput(bool Lock)
{
    if(Lock==bOwnInputLock)return;
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0)){PC->SetIgnoreMoveInput(Lock);PC->SetIgnoreLookInput(Lock);bOwnInputLock=Lock;}
}
void AWiraPuzzleGateway::Fade(bool Out)
{if(auto* PC=UGameplayStatics::GetPlayerController(this,0))if(PC->PlayerCameraManager)PC->PlayerCameraManager->StartCameraFade(Out?0.f:1.f,Out?1.f:0.f,.35f,FLinearColor::Black,false,Out);}
void AWiraPuzzleGateway::BeginVisit(ACharacter* Player)
{
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    if(!M||!M->TryBeginPuzzleVisit(this)){Flow.Entered(false);return;}
    Visitor=Player;SavedLocation=Player->GetActorLocation();
    auto* PC=UGameplayStatics::GetPlayerController(this,0);SavedRotation=PC?PC->GetControlRotation():Player->GetActorRotation();
    ReleaseSourceAt=-1;ReturnSource->EnableStreamingSource();Player->GetCharacterMovement()->StopMovementImmediately();LockInput(true);Fade(true);PhaseTime=0;
}
void AWiraPuzzleGateway::EnterRoom()
{
    auto* Player=Visitor.Get();
    if(!Player||!ConfigurationOK()||!CanAccess()){Flow.Entered(false);CleanupVisit();Fade(false);return;}
    Room->SetVisitVisible(true);
    const bool Success=CrossRoomThreshold(Player,Room->SpawnLocation(Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),Room->GetActorRotation());
    if(!Flow.Entered(Success)){CleanupVisit();Fade(false);Tell(TEXT("Room spawn blocked. Check the chamber position."));return;}
    Player->GetCharacterMovement()->StopMovementImmediately();Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))
    {
        auto* XR=Cast<AWiraVRCharacter>(Player);
        if(!XR){PC->SetControlRotation(Room->GetActorRotation());EnableInput(PC);}
        if(InputComponent)
        {
            InputComponent->BindKey(EKeys::Q,IE_Pressed,this,&AWiraPuzzleGateway::RequestReturn);
            InputComponent->BindKey(EKeys::H,IE_Pressed,this,&AWiraPuzzleGateway::ShowHint);
        }
        HUD=CreateWidget<UWiraRoomHUD>(PC,UWiraRoomHUD::StaticClass());
        if(HUD)HUD->SetGateway(this);
        if(XR)XR->SetChamber(this,HUD);
        else if(HUD)HUD->AddToViewport(20);
    }
    PhaseTime=0;SolvedTime=0;bAutoReturnAttempted=false;LockInput(false);Fade(false);
}
void AWiraPuzzleGateway::ShowHint()
{
    if(HUD&&Flow.Current==WiraRoomRules::Phase::Inside&&!UGameplayStatics::IsGamePaused(this)) HUD->RequestHint();
}
void AWiraPuzzleGateway::RequestReturn()
{
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());if(!M||!M->IsGameplayActive())return;
    if(!Flow.RequestReturn(IsValid(Station)&&Station->IsSolved()))return;
    bAutoReturnAttempted=IsValid(Station)&&Station->IsSolved();
    LockInput(true);Fade(true);PhaseTime=0;
}
void AWiraPuzzleGateway::FinishReturn()
{
    auto* Player=Visitor.Get();if(!Player){CleanupVisit();return;}
    if(GetWorld()->GetWorldPartition()&&!ReturnSource->IsStreamingCompleted())
    {
        if(PhaseTime>8){Flow.Returned(false);LockInput(false);Fade(false);Tell(TEXT("Return area is still loading. Press Q to retry."));}
        return;
    }
    const float Height=Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+5;
    const FVector Destination=IsValid(ReturnPoint)?ReturnPoint->GetActorLocation()+FVector(0,0,Height):SavedLocation;
    bool Success=CrossRoomThreshold(Player,Destination,FRotator(0,SavedRotation.Yaw,0));
    if(!Success)Success=CrossRoomThreshold(Player,SavedLocation,FRotator(0,SavedRotation.Yaw,0));
    if(!Flow.Returned(Success)){LockInput(false);Fade(false);Tell(TEXT("Return point blocked. Move obstacles, or retry with Q."));return;}
    Player->GetCharacterMovement()->StopMovementImmediately();Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    if(!Cast<AWiraVRCharacter>(Player))if(auto* PC=UGameplayStatics::GetPlayerController(this,0))PC->SetControlRotation(SavedRotation);
    const bool Award=Flow.ConsumeReward();
    CleanupVisit();Fade(false);
    if(Award && IsValid(Station))
    {
        if(Station->IsTrainingExercise())
        {
            Tell(TEXT("UPLINK RESTORED  /  Check the reader.\nCity repairs work the same way. Collect each Codex."));
            return;
        }
        Station->ReleaseRoomReward();
        Tell(TEXT("VERIFIED / Reward unlocked beside the entrance. Approach it and press E."));
        if(auto* Mission=GetWorld()->GetAuthGameMode<AWiraGameMode>())Mission->ReportRestoration(Station);
    }
    else Tell(TEXT("Returned to city. Puzzle progress kept; step off and re-enter to retry."));
}
void AWiraPuzzleGateway::CleanupVisit()
{
    if(auto* XR=Cast<AWiraVRCharacter>(Visitor.Get()))XR->SetChamber(nullptr,nullptr);
    else if(HUD)HUD->RemoveFromParent();
    HUD=nullptr;
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))DisableInput(PC);
    if(InputComponent)InputComponent->ClearActionBindings();
    // Remove key bindings as well, so re-entry never stacks Q callbacks.
    if(InputComponent)InputComponent->KeyBindings.Reset();
    LockInput(false);
    if(IsValid(Room))Room->SetVisitVisible(false);
    if(auto* M=GetWorld()?Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()):nullptr)M->EndPuzzleVisit(this);
    ReleaseSourceAt=GetWorld()?GetWorld()->GetTimeSeconds()+2.f:0;Visitor.Reset();
}
void AWiraPuzzleGateway::Tick(float DT)
{
    Super::Tick(DT);
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());auto* Player=Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if(ReleaseSourceAt>=0&&GetWorld()->GetTimeSeconds()>=ReleaseSourceAt){ReturnSource->DisableStreamingSource();ReleaseSourceAt=-1;}
    RefreshAccess();
    if(IsHidden() && !Visitor.IsValid())return;
    if(Player)
    {FRotator Face=(Player->GetActorLocation()-Label->GetComponentLocation()).Rotation();Face.Pitch=0;Face.Roll=0;Label->SetWorldRotation(Face);Hint->SetWorldRotation(Face);}
    UpdateStyle();
    if(!M||!M->IsGameplayActive())return;
    using WiraRoomRules::Phase;
    if(Flow.Current==Phase::Entering){PhaseTime+=DT;if(PhaseTime>=.4f)EnterRoom();return;}
    if(Flow.Current==Phase::Returning){PhaseTime+=DT;if(PhaseTime>=.4f)FinishReturn();return;}
    if(Flow.Current==Phase::Inside)
    {
        if(!Visitor.IsValid()){CleanupVisit();Flow.Current=Phase::Cooldown;return;}
        if(!IsValid(Station)||!IsValid(Room)){RequestReturn();return;}
        if(Station->IsSolved()&&!bAutoReturnAttempted && !UGameplayStatics::IsGamePaused(this))
        {
            Room->RestoreDisplay(SolvedTime);
            SolvedTime+=DT;
            if(SolvedTime>=FMath::Clamp(SuccessSeconds,.5f,12.f))RequestReturn();
        }
        return;
    }
    if(RevealStart>=0)return;
    const bool OnPad=Player&&Trigger->IsOverlappingActor(Player);
    if(bStepOff)
    {
        if(!Player || !Trigger->Bounds.GetBox().Intersect(Player->GetCapsuleComponent()->Bounds.GetBox()))bStepOff=false;
        Flow.Charge=0;
        return;
    }
    // Crossing a pad or actively fighting on it is not a request to leave the street.
    const auto* Officer=Cast<AWiraCharacter>(Player);
    const bool Settled=!Officer || M->CampaignStage()<1 || M->CampaignStage()>2 ||
        (Officer->GetVelocity().Size2D()<12 && Officer->GetCombatFeedback().IsEmpty());
    const bool Eligible=Settled && ConfigurationOK()&&Station->CanStartRoomVisit()&&Station->IsAreaClear()&&!M->IsPuzzleVisitActive()&&Player&&Player->GetCharacterMovement()->IsMovingOnGround();
    if(Flow.UpdateCharge(DT,Eligible,OnPad,IsValid(Station)&&Station->IsSolved()))BeginVisit(Player);
}
void AWiraPuzzleGateway::EndPlay(const EEndPlayReason::Type Reason)
{
    const bool WasVisiting=Visitor.IsValid();
    if(Visitor.IsValid()&&Reason==EEndPlayReason::Destroyed)CrossRoomThreshold(Visitor.Get(),SavedLocation,FRotator(0,SavedRotation.Yaw,0));
    CleanupVisit();ReturnSource->DisableStreamingSource();
    if(WasVisiting)if(auto* PC=UGameplayStatics::GetPlayerController(this,0))if(PC->PlayerCameraManager)PC->PlayerCameraManager->StopCameraFade();
    Super::EndPlay(Reason);
}
bool AWiraPuzzleGateway::IsInsideFor(AActor* Actor) const
{return Flow.Current==WiraRoomRules::Phase::Inside&&Visitor.Get()==Actor;}
FText AWiraPuzzleGateway::GetVisitTitle() const{return IsValid(Room)?Room->RoomTitle:FText::FromString(TEXT("SECURE CHAMBER"));}
FText AWiraPuzzleGateway::GetVisitStatus() const{return IsValid(Station)?Station->GetRoomNotice():FText::FromString(TEXT("Press Q to return"));}

FString AWiraPuzzleGateway::ScanStatus() const
{
    if(IsHidden())return {};
    if(RevealStart>=0)return TEXT("GATEWAY ACTIVATED");
    if(bStepOff)return TEXT("STEP OFF AND RE-ENTER");
    if(!ConfigurationOK())return TEXT("OFFLINE");
    if(Station->IsSolved() && Station->IsTrainingExercise())return TEXT("LINK ONLINE");
    if(Station->IsSolved())return Station->Reward && Station->Reward->IsCollected()?TEXT("COMPLETE"):TEXT("REWARD READY");
    if(!Station->CanStartRoomVisit())return TEXT("LOCKED");
    if(!Station->IsAreaClear())return TEXT("CLEAR GUARDS");
    if(Flow.Charge>0)return FString::Printf(TEXT("CONNECTING %d%%"),FMath::RoundToInt(Flow.Charge*100));
    return TEXT("STAND STILL 1s");
}

void AWiraPuzzleGateway::RefreshAppearance(){UpdateStyle();}
