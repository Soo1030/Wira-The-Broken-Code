#include "Characters/WiraVRCharacter.h"
#include "Combat/WiraCombatComponent.h"
#include "AI/WiraEnemyCharacter.h"
#include "Interaction/WiraInteractables.h"
#include "Interaction/WiraPuzzleVisuals.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/WiraGamePanel.h"
#include "UI/WiraPlayerController.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraProgressSubsystem.h"
#include "MotionControllerComponent.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/WidgetInteractionComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Interaction/WiraPuzzleGateway.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Kismet/GameplayStatics.h"
#include "UI/WiraRoomHUD.h"
AWiraVRCharacter::AWiraVRCharacter()
{
    PrimaryActorTick.bCanEverTick=true; PrimaryActorTick.bTickEvenWhenPaused=true;
    bUseControllerRotationYaw=false; GetCharacterMovement()->bOrientRotationToMovement=false;
    GetCharacterMovement()->MaxWalkSpeed=220;
    VROrigin=CreateDefaultSubobject<USceneComponent>(TEXT("VROrigin")); VROrigin->SetupAttachment(GetCapsuleComponent());
    FollowCamera->SetupAttachment(VROrigin); FollowCamera->bLockToHmd=true; FollowCamera->bUsePawnControlRotation=false;
    LeftHand=CreateDefaultSubobject<UMotionControllerComponent>(TEXT("LeftHand")); LeftHand->SetupAttachment(VROrigin); LeftHand->SetTrackingMotionSource(TEXT("Left"));
    RightHand=CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightHand")); RightHand->SetupAttachment(VROrigin); RightHand->SetTrackingMotionSource(TEXT("Right"));
    RightAim=CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightAim")); RightAim->SetupAttachment(VROrigin); RightAim->SetTrackingMotionSource(TEXT("RightAim"));
    LeftAim=CreateDefaultSubobject<UMotionControllerComponent>(TEXT("LeftAim"));
    LeftAim->SetupAttachment(VROrigin);LeftAim->SetTrackingMotionSource(TEXT("LeftAim"));
    LeftGlove=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("XRGloveL"));LeftGlove->SetupAttachment(LeftHand);
    RightGlove=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("XRGloveR"));RightGlove->SetupAttachment(RightHand);
    ChamberHUD=CreateDefaultSubobject<UWidgetComponent>(TEXT("ChamberGuide"));
    ChamberHUD->SetupAttachment(LeftHand);ChamberHUD->SetWidgetSpace(EWidgetSpace::World);
    ChamberHUD->SetDrawSize(FVector2D(850,325));ChamberHUD->SetRelativeScale3D(FVector(.045));
    ChamberHUD->SetCollisionEnabled(ECollisionEnabled::NoCollision);ChamberHUD->SetCastShadow(false);
    ChamberHUD->SetVisibility(false);ChamberHUD->SetRedrawTime(.05f);
    VRPanel=CreateDefaultSubobject<UWidgetComponent>(TEXT("VRPanel")); VRPanel->SetupAttachment(FollowCamera);
    VRPanel->SetWidgetSpace(EWidgetSpace::World); VRPanel->SetDrawSize(FVector2D(900,700));
    VRPanel->SetRelativeLocation(FVector(110,0,0)); VRPanel->SetRelativeRotation(FRotator(0,180,0)); VRPanel->SetRelativeScale3D(FVector(.1f));
    VRPanel->SetTickWhenOffscreen(true); VRPanel->SetTickableWhenPaused(true);
    VRPanel->SetCollisionEnabled(ECollisionEnabled::QueryOnly); VRPanel->SetCollisionResponseToAllChannels(ECR_Ignore); VRPanel->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    WidgetPointer=CreateDefaultSubobject<UWidgetInteractionComponent>(TEXT("WidgetPointer")); WidgetPointer->SetupAttachment(RightAim);
    WidgetPointer->InteractionSource=EWidgetInteractionSource::Custom;
    WidgetPointer->InteractionDistance=250; WidgetPointer->bShowDebug=false; WidgetPointer->SetTickableWhenPaused(true);
    MenuAimBeam=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MenuAimBeam"));
    MenuAimBeam->SetupAttachment(RightAim);
    MenuAimBeam->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    MenuAimBeam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MenuAimBeam->SetCanEverAffectNavigation(false);
    MenuAimBeam->SetCastShadow(false);
    MenuAimBeam->SetVisibility(false);
    OriginalWidgetBlend=VRPanel->GetBlendMode();
}
void AWiraVRCharacter::BeginPlay()
{
    Super::BeginPlay();
    LeftAim->SetTickableWhenPaused(true);
    FollowCamera->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
    GetDetective()->SetScanSource(LeftAim);
    GetDetective()->FilterStrength=0;
    InitialPosition=GetActorLocation();
    InitTools();
    OriginalWidgetBlend=VRPanel->GetBlendMode();
    OriginalWidgetMaterial=VRPanel->GetMaterial(0);
    if(auto* Palette=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Rooms06/M_WiraPalette.M_WiraPalette")))
        WiraPuzzleVisuals::Skin(MenuAimBeam,Palette,FLinearColor(.04f,.9f,1.3f));
    LeftHand->SetTickableWhenPaused(true); RightHand->SetTickableWhenPaused(true); RightAim->SetTickableWhenPaused(true); FollowCamera->SetTickableWhenPaused(true);
    UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::LocalFloor);
    VROrigin->SetRelativeLocation(FVector(0,0,SeatedOffset-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    // Used only when testing this pawn without a headset; physical interaction requires tracked controllers.
    if (!UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()) FollowCamera->SetRelativeLocation(FVector(0,0,165));
    GetMesh()->SetVisibility(false,true);
    for (auto* Part:{BlockoutTorso.Get(),BlockoutHead.Get(),BlockoutLeftArm.Get(),BlockoutRightArm.Get(),BlockoutLeftLeg.Get(),BlockoutRightLeg.Get()}) Part->SetVisibility(false,true);
}
void AWiraVRCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    // Bind only the XR adapter. The desktop superclass binds fire and mouse look.
    ACharacter::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("WiraVRMoveForward"),this,&AWiraVRCharacter::MoveVRForward);
    Input->BindAxis(TEXT("WiraVRMoveRight"),this,&AWiraVRCharacter::MoveVRRight);
    Input->BindAxis(TEXT("WiraVRTurn"),this,&AWiraVRCharacter::TurnVR);
    Input->BindAxis(TEXT("WiraVRLeftGrip"),this,&AWiraVRCharacter::LeftGrip);
    Input->BindAxis(TEXT("WiraVRRightGrip"),this,&AWiraVRCharacter::RightGrip);
    Input->BindAction(TEXT("WiraVRFire"),IE_Pressed,this,&AWiraVRCharacter::TriggerPressed).bExecuteWhenPaused=true;
    Input->BindAction(TEXT("WiraVRFire"),IE_Released,this,&AWiraVRCharacter::TriggerReleased).bExecuteWhenPaused=true;
    Input->BindAxis(TEXT("WiraVRLeftTrigger"),this,&AWiraVRCharacter::FingerL);
    Input->BindAxis(TEXT("WiraVRRightTrigger"),this,&AWiraVRCharacter::FingerR);
    Input->BindAction(TEXT("WiraVRScan"),IE_Pressed,this,&AWiraVRCharacter::Observe);
    Input->BindAction(TEXT("WiraVRUse"),IE_Pressed,this,&AWiraVRCharacter::Inspect);
    Input->BindAction(TEXT("WiraVRRightKick"),IE_Pressed,this,&AWiraVRCharacter::VirtualKick);
    Input->BindAction(TEXT("WiraVRSelect"),IE_Pressed,this,&AWiraVRCharacter::Equipment);
    Input->BindAction(TEXT("WiraVRSprint"),IE_Pressed,this,&AWiraVRCharacter::SprintDown);
    Input->BindAction(TEXT("WiraVRSprint"),IE_Released,this,&AWiraVRCharacter::SprintUp).bExecuteWhenPaused=true;
    Input->BindAction(TEXT("WiraVRJump"),IE_Pressed,this,&AWiraVRCharacter::JumpDown);
    Input->BindAction(TEXT("WiraVRJump"),IE_Released,this,&AWiraVRCharacter::JumpUp).bExecuteWhenPaused=true;
}
FRotator AWiraVRCharacter::MovementRotation() const { return FRotator(0,FollowCamera->GetComponentRotation().Yaw,0); }
void AWiraVRCharacter::MoveVRForward(float V)
{
    if (!CanPlay() || bHeadBlocked || bSelector || bCinema || FMath::Abs(V)<.15f) return;
    AddMovementInput(MovementRotation().Vector(),V);
}
void AWiraVRCharacter::MoveVRRight(float V)
{
    if (!CanPlay() || bHeadBlocked || bSelector || bCinema || FMath::Abs(V)<.15f) return;
    AddMovementInput(FRotationMatrix(MovementRotation()).GetUnitAxis(EAxis::Y),V);
}
void AWiraVRCharacter::TurnVR(float V)
{
    if (FMath::Abs(V)<.2f) bSnapReady=true;
    if (!CanPlay() || bHeadBlocked || bSelector || bCinema || FMath::Abs(V)<.7f) return;
    auto* Progress=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>();
    const bool Smooth=Progress && Progress->UsesSmoothTurn();
    if (!Smooth && !bSnapReady) return;
    const float Yaw=Smooth?V*SmoothTurnDegreesPerSecond*GetWorld()->GetDeltaSeconds():FMath::Sign(V)*SnapTurnDegrees;
    const FVector Before=FollowCamera->GetComponentLocation();
    AddActorWorldRotation(FRotator(0,Yaw,0));
    const FVector Offset=Before-FollowCamera->GetComponentLocation();
    VROrigin->AddWorldOffset(FVector(Offset.X,Offset.Y,0));
    bSnapReady=false; LeftState.Valid=false; RightState.Valid=false;
    if (auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode())) M->RecordAction(EWiraAction::Turn);
}
void AWiraVRCharacter::LeftGrip(float V){Squeeze(true,V);}
void AWiraVRCharacter::RightGrip(float V){Squeeze(false,V);}
void AWiraVRCharacter::FingerL(float V){LeftState.Trigger=FMath::Clamp(V,0.f,1.f);}
void AWiraVRCharacter::FingerR(float V){RightState.Trigger=FMath::Clamp(V,0.f,1.f);}
void AWiraVRCharacter::TraceMenuRay()
{
    FHitResult Pick;
    const auto From=RightAim->GetComponentLocation();
    if(VRPanel->LineTraceComponent(Pick,From,From+RightAim->GetForwardVector()*250,FCollisionQueryParams::DefaultQueryParam))
    {
        // A component query can populate ImpactPoint without setting the world-query
        // blocking flag. Slate custom hits require both the component and this flag.
        Pick.Component=VRPanel;
        Pick.bBlockingHit=true;
    }
    WidgetPointer->SetCustomHitResult(Pick);
}
void AWiraVRCharacter::TriggerPressed()
{
    if(!Live(RightAim))return;
    const auto C=Context();
    if(C==EContext::Menu)
    {
        if(!bPressedMenu && WidgetPointer->GetHoveredWidgetComponent()==VRPanel)
        {bPressedMenu=true;WidgetPointer->PressPointerKey(EKeys::LeftMouseButton);}
        return;
    }
    if(C==EContext::Blocked || C==EContext::Cinema || !ClearTo(RightAim->GetComponentLocation()))return;
    if(C==EContext::Equipment || C==EContext::Chamber)
    {
        const int32 Choice=PointedOption();
        if(C==EContext::Equipment)
        {
            if(Choice==0)CombatComponent->Unarm();
            else if(Choice==1)CombatComponent->SelectStun();
            else if(Choice==2 && CombatComponent->Authorized())CombatComponent->SelectPulse();
            else return;
            bSelector=false;PulseHand(false,.22f);
        }
        else if(Chamber.IsValid() && Chamber->IsInsideFor(this))
        {
            if(Choice==0)Chamber->ShowHint();
            else if(Choice==1)Chamber->RequestReturn();
            else if(FindInteractionTarget())Interact();
            else return;
            PulseHand(false,.23f);
        }
        return;
    }
    if(C!=EContext::Armed || !Live(RightHand))return;
    UpdateTools(0);
    if(!ClearTo(RightHand->GetComponentLocation()) || !ClearTo(GunMuzzle))return;
    CombatComponent->FireFrom(GunMuzzle,GunAim);
}
void AWiraVRCharacter::TriggerReleased()
{
    if(!bPressedMenu)return;
    bPressedMenu=false;
    WidgetPointer->ReleasePointerKey(EKeys::LeftMouseButton);
}
void AWiraVRCharacter::PulseHand(bool Left,float Strength)
{
    auto* PC=Cast<APlayerController>(Controller); if(!PC) return;
    PC->SetHapticsByValue(.5f,FMath::Clamp(Strength*StrengthScale,0.f,1.f),Left?EControllerHand::Left:EControllerHand::Right);
    (Left?LeftState:RightState).HapticEnd=GetWorld()->GetRealTimeSeconds()+.08f;
}
void AWiraVRCharacter::UpdateRoomScale()
{
    if (auto* PC=Cast<AWiraPlayerController>(Controller))
        if (PC->IsMenuOpen() && bHeadBlocked) { PC->PlayerCameraManager->StartCameraFade(1,0,.1f,FLinearColor::Black,false,false); bHeadBlocked=false; }
    if (!CanPlay() || UGameplayStatics::IsGamePaused(this) || !UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()) return;
    const FVector OriginalOrigin=VROrigin->GetComponentLocation();
    const FVector Head=FollowCamera->GetComponentLocation();
    const FVector Root=GetActorLocation();
    if(FVector::DistSquared2D(Head,Root)>FMath::Square(90.f))
    {
        // Large tracking discontinuity. Re-anchor locally, never drag the capsule across a gap.
        VROrigin->AddWorldOffset(FVector(Root.X-Head.X,Root.Y-Head.Y,0));
        LeftState.Valid=false;RightState.Valid=false;
        return;
    }
    // The capsule follows room-scale walking through swept movement, preserving the tracking origin.
    SetActorLocation(FVector(Head.X,Head.Y,Root.Z),true);
    VROrigin->SetWorldLocation(OriginalOrigin);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WiraHeadCollision),true,this); FHitResult Hit;
    const FVector SafeStart(GetActorLocation().X,GetActorLocation().Y,Head.Z);
    const bool Blocked=GetWorld()->SweepSingleByChannel(Hit,SafeStart,Head,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(10),Params);
    if (Blocked!=bHeadBlocked)
        if (auto* PC=Cast<APlayerController>(Controller))
            if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(Blocked?0:1,Blocked?1:0,.1f,FLinearColor::Black,false,Blocked);
    bHeadBlocked=Blocked;
}
void AWiraVRCharacter::Tick(float DT)
{
    Super::Tick(DT); UpdateRoomScale();
    auto* PC=Cast<AWiraPlayerController>(Controller);
    if(PC && PC->IsLocalController() && !bMenuWidgetCreated)
    {
        if(auto* Panel=CreateWidget<UWiraGamePanel>(PC,UWiraGamePanel::StaticClass()))
        {
            Panel->SetVRPanelMode();
            VRPanel->SetOwnerPlayer(PC->GetLocalPlayer());
            VRPanel->SetWidget(Panel);
            bMenuWidgetCreated=true;
        }
    }
    const bool Menu=PC && PC->IsMenuOpen();
    if(Menu && (!bWasMenu || bTitlePanelActive!=(PC->GetMenuScreen()==2) || (Live(RightAim) && !WidgetPointer->IsActive())))
    {
        SprintUp();JumpUp();bSelector=false;
        VRPanel->SetAbsolute(true,true,false);
        const bool Front=PC->GetMenuScreen()==2;
        FRotator Facing=MovementRotation();
        const FVector Eye=FollowCamera->GetComponentLocation();
        float Depth=Front?130.f:105.f;
        if(!Front)
        {
            // Anchor once in the opening gaze, including looking down at a terminal.
            Facing.Pitch=FMath::Clamp(FRotator::NormalizeAxis(FollowCamera->GetComponentRotation().Pitch),-45.,25.);
            FCollisionQueryParams Q(SCENE_QUERY_STAT(WiraPanelClearance),false,this);
            float Nearest=Depth;
            for(int Y=-1;Y<=1;++Y)for(int Z=-1;Z<=1;++Z)
            {
                const FVector End=Eye+Facing.RotateVector(FVector(Depth,Depth*.32*Y,Depth*.37*Z));
                FHitResult Hit;
                if(GetWorld()->LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,Q))
                    Nearest=FMath::Min(Nearest,float(Hit.Time*Depth)-5.f);
            }
            Depth=FMath::Clamp(Nearest,48.f,Depth);
        }
        VRPanel->SetWorldLocationAndRotation(Eye+Facing.Vector()*Depth,(-Facing.Vector()).Rotation());
        VRPanel->SetWorldScale3D(FVector(Front?.10666667f:Depth*.00102f));
    }
    if(!Menu || !Live(RightAim))TriggerReleased();
    VRPanel->SetVisibility(Menu);
    bWasMenu=Menu;
    const bool TitleMenu=Menu && PC->GetMenuScreen()==2;
    const FVector2D MenuSize=TitleMenu?FVector2D(1920,1080):FVector2D(610,700);
    if(Menu && (bTitlePanelActive!=TitleMenu || VRPanel->GetDrawSize()!=MenuSize))
    {
        bTitlePanelActive=TitleMenu;
        TitleRefreshAt=TitleMenu?FPlatformTime::Seconds()+.5:0;
        VRPanel->SetDrawSize(MenuSize);
        // Use the project's unlit surface on dark streets as well as in the title map.
        if(auto* Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Campaign/Foundry/M_AssistGlass.M_AssistGlass")))
        {
            VRPanel->SetBlendMode(EWidgetBlendMode::Opaque);
            VRPanel->SetMaterial(0,Glass);
            if(auto* MID=VRPanel->GetMaterialInstance())MID->SetScalarParameterValue(TEXT("ScreenGain"),1.2f);
        }
        else
        {
            VRPanel->SetBlendMode(OriginalWidgetBlend);
            VRPanel->SetMaterial(0,OriginalWidgetMaterial);
        }
    }
    if(TitleRefreshAt>0 && FPlatformTime::Seconds()>=TitleRefreshAt)
    {
        TitleRefreshAt=0;
        if(auto* Panel=VRPanel->GetUserWidgetObject();Panel && Panel->WidgetTree)
        {
            Panel->WidgetTree->ForEachWidget([](UWidget* Widget){Widget->InvalidateLayoutAndVolatility();});
            Panel->InvalidateLayoutAndVolatility();
            VRPanel->RequestRedraw();
        }
    }
    VRPanel->SetCollisionEnabled(Menu?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    const bool Tracking=Menu && Live(RightAim);
    if(WidgetPointer->IsActive()!=Tracking)WidgetPointer->SetActive(Tracking);
    if(Tracking)TraceMenuRay();
    if(auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>(); Mode && Mode->CampaignStage()==0 && CanPlay() && !Menu)
    {
        if(GetVelocity().Size2D()>30 && FVector::Dist2D(InitialPosition,GetActorLocation())>=150)Mode->RecordAction(EWiraAction::Move);
        if(bSprint && GetVelocity().Size2D()>WalkRate)Mode->RecordAction(EWiraAction::Sprint);
    }
    UpdateTools(DT);
    UpdateDisplay();
    for (int32 I=0;I<2;++I)
    {
        auto& H=I==0?LeftState:RightState;
        if (H.HapticEnd>0 && GetWorld()->GetRealTimeSeconds()>=H.HapticEnd)
        { if(auto* P=Cast<APlayerController>(Controller)) P->SetHapticsByValue(0,0,I==0?EControllerHand::Left:EControllerHand::Right); H.HapticEnd=0; }
    }
    TickHand(LeftHand,LeftState,true,DT); TickHand(RightHand,RightState,false,DT);
}
void AWiraVRCharacter::TickHand(UMotionControllerComponent* Hand,FHandState& H,bool Left,float DT)
{
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    if (!M || Context()!=EContext::Unarmed || !Live(Hand) || DT<=0 || DT>.1f)
    { H.Valid=false; H.Gate.Reset(); return; }
    const FVector Local=VROrigin->GetComponentTransform().InverseTransformPosition(Hand->GetComponentLocation());
    if (!H.Valid) { H.Previous=Local; H.Valid=true; H.Gate.Reset(); return; }
    const FVector Delta=Local-H.Previous;
    const float Speed=Delta.Size()/DT;
    const FVector Start=VROrigin->GetComponentTransform().TransformPosition(H.Previous);
    H.Previous=Local;
    if (Delta.Size()>60 || Speed>1500) { H.Gate.Reset(); return; }
    FHitResult Obstruction; FCollisionQueryParams Params(SCENE_QUERY_STAT(WiraHandLOS),true,this);
    const bool ThroughWall=GetWorld()->LineTraceSingleByChannel(Obstruction,FollowCamera->GetComponentLocation(),Hand->GetComponentLocation(),ECC_Camera,Params);
    if (ThroughWall) { H.Gate.Reset(); return; }
    bool Started=false;
    const bool CanHit=H.Gate.Sample(Speed,H.Grip,PunchSpeedThreshold,true,Started);
    if(Started)
    {
        H.First=Local-Delta;
        M->RecordAction(Left?EWiraAction::LeftPunch:EWiraAction::RightPunch);
    }
    const auto Forward=FollowCamera->GetForwardVector().GetSafeNormal2D();
    const auto Stroke=VROrigin->GetComponentTransform().TransformVectorNoScale(Local-H.First);
    if(CanHit && FVector::DotProduct(Stroke,Forward)>5.0 && FVector::DotProduct(Hand->GetComponentLocation()-Start,Forward)>0 &&
        ClearTo(Start) && CombatComponent->TrackedPunch(Start,Hand->GetComponentLocation(),Left))H.Gate.MarkHit();
}
