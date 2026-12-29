#include "Characters/WiraCharacter.h"
#include "Game/WiraMedia.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Interaction/WiraFieldNode.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraMissionRules.h"
#include "Interaction/WiraPuzzleStation.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

#include "AI/WiraEnemyCharacter.h"
#include "Camera/CameraComponent.h"
#include "Combat/WiraCombatComponent.h"
#include "Combat/WiraEffects.h"
#include "Combat/WiraPoseInstance.h"
#include "Components/InputComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/MeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interaction/WiraInteractables.h"

namespace
{
    UStaticMesh* FindEngineMesh(const TCHAR* Path)
    {
        return LoadObject<UStaticMesh>(nullptr, Path);
    }

    void ConfigureBlockoutPart(UStaticMeshComponent* Part, USceneComponent* Parent, UStaticMesh* Mesh,
        const FVector& Location, const FVector& Scale)
    {
        Part->SetupAttachment(Parent);
        Part->SetStaticMesh(Mesh);
        Part->SetRelativeLocation(Location);
        Part->SetRelativeScale3D(Scale);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(true);
    }
}

AWiraCharacter::AWiraCharacter()
{
    Detective=CreateDefaultSubobject<UWiraDetectiveComponent>(TEXT("Detective"));
    PrimaryActorTick.bCanEverTick = true;
    bUseControllerRotationYaw = false;

    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
    GetCharacterMovement()->MaxWalkSpeed = 420.0f;
    GetCharacterMovement()->JumpZVelocity = 560.0f;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(GetCapsuleComponent());
    CameraBoom->TargetArmLength = 360.0f;
    CameraBoom->SetRelativeLocation(FVector(0.0f, 0.0f, 55.0f));
    CameraBoom->bUsePawnControlRotation = true;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    CombatComponent = CreateDefaultSubobject<UWiraCombatComponent>(TEXT("CombatComponent"));
    FPLeftHand=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FPLeftHand"));
    FPRightHand=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FPRightHand"));
    FPGun=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FPGun"));
    FPBoot=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FPBoot"));
    for (auto* Part:{FPLeftHand.Get(),FPRightHand.Get(),FPGun.Get(),FPBoot.Get()})
    {
        Part->SetupAttachment(FollowCamera);
        Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision); Part->SetCastShadow(false);
        Part->SetOnlyOwnerSee(true); Part->SetHiddenInGame(true);
        Part->ComponentTags.Add(TEXT("WiraFirstPersonVisible"));
    }
    FPLeftHand->SetRelativeScale3D(FVector(.14f,.10f,.10f));
    FPRightHand->SetRelativeScale3D(FVector(.14f,.10f,.10f));
    FPGun->SetRelativeScale3D(FVector(.25f,.07f,.08f));
    FPBoot->SetRelativeScale3D(FVector(.28f,.12f,.12f));

    BlockoutTorso = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlockoutTorso"));
    BlockoutHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlockoutHead"));
    BlockoutLeftArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlockoutLeftArm"));
    BlockoutRightArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlockoutRightArm"));
    BlockoutLeftLeg = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlockoutLeftLeg"));
    BlockoutRightLeg = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlockoutRightLeg"));

    UStaticMesh* Cube = FindEngineMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Sphere = FindEngineMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    ConfigureBlockoutPart(BlockoutTorso, GetCapsuleComponent(), Cube, FVector(0, 0, 8), FVector(0.42f, 0.30f, 0.62f));
    ConfigureBlockoutPart(BlockoutHead, GetCapsuleComponent(), Sphere, FVector(0, 0, 70), FVector(0.20f, 0.20f, 0.20f));
    ConfigureBlockoutPart(BlockoutLeftArm, GetCapsuleComponent(), Cube, FVector(0, -34, 14), FVector(0.16f, 0.15f, 0.46f));
    ConfigureBlockoutPart(BlockoutRightArm, GetCapsuleComponent(), Cube, FVector(0, 34, 14), FVector(0.16f, 0.15f, 0.46f));
    ConfigureBlockoutPart(BlockoutLeftLeg, GetCapsuleComponent(), Cube, FVector(0, -13, -49), FVector(0.19f, 0.18f, 0.45f));
    ConfigureBlockoutPart(BlockoutRightLeg, GetCapsuleComponent(), Cube, FVector(0, 13, -49), FVector(0.19f, 0.18f, 0.45f));
}

void AWiraCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    check(PlayerInputComponent);

    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AWiraCharacter::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AWiraCharacter::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AWiraCharacter::Turn);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AWiraCharacter::LookUp);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &AWiraCharacter::SafeJump);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AWiraCharacter::StartSprint);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AWiraCharacter::StopSprint);
    PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &AWiraCharacter::PrimaryPressed);
    PlayerInputComponent->BindAction(TEXT("SwitchWeapon"), IE_Pressed, CombatComponent.Get(), &UWiraCombatComponent::SwitchWeapon);
    PlayerInputComponent->BindAction(TEXT("EMP"), IE_Pressed, CombatComponent.Get(), &UWiraCombatComponent::KickOrEMP);
    PlayerInputComponent->BindKey(EKeys::Zero,IE_Pressed,CombatComponent.Get(),&UWiraCombatComponent::Unarm);
    PlayerInputComponent->BindKey(EKeys::One,IE_Pressed,CombatComponent.Get(),&UWiraCombatComponent::SelectStun);
    PlayerInputComponent->BindKey(EKeys::Two,IE_Pressed,CombatComponent.Get(),&UWiraCombatComponent::SelectPulse);
    PlayerInputComponent->BindKey(EKeys::RightMouseButton,IE_Pressed,CombatComponent.Get(),&UWiraCombatComponent::Secondary);
    PlayerInputComponent->BindKey(EKeys::RightMouseButton,IE_Released,CombatComponent.Get(),&UWiraCombatComponent::EndAim);
    PlayerInputComponent->BindAction(TEXT("Grapple"), IE_Pressed, CombatComponent.Get(), &UWiraCombatComponent::FireGrapple);
    PlayerInputComponent->BindAction(TEXT("WiraScan"), IE_Pressed, this, &AWiraCharacter::Scan);
    PlayerInputComponent->BindKey(EKeys::H,IE_Pressed,this,&AWiraCharacter::FieldHelp).bConsumeInput=false;
    PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &AWiraCharacter::Interact);
    PlayerInputComponent->BindKey(EKeys::Z, IE_Pressed, CombatComponent.Get(), &UWiraCombatComponent::LeftPunch);
    PlayerInputComponent->BindKey(EKeys::X, IE_Pressed, CombatComponent.Get(), &UWiraCombatComponent::RightPunch);
    PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, CombatComponent.Get(), &UWiraCombatComponent::LeftKick);
    PlayerInputComponent->BindKey(EKeys::V, IE_Pressed, CombatComponent.Get(), &UWiraCombatComponent::RightKick);
}

void AWiraCharacter::MoveForward(float Value)
{
    if (!CanPlay() || CombatComponent->Locked() || !Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator Yaw=MovementRotation();
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
}

void AWiraCharacter::MoveRight(float Value)
{
    if (!CanPlay() || CombatComponent->Locked() || !Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator Yaw=MovementRotation();
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
}

void AWiraCharacter::Turn(float Value)
{
    if (!CanPlay()) return;
    AddControllerYawInput(Value);
    if (FMath::Abs(Value)>.01f) if (auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode())) M->RecordAction(EWiraAction::Turn);
}
void AWiraCharacter::LookUp(float Value) { if(CanPlay()) AddControllerPitchInput(Value); }
void AWiraCharacter::StartSprint() { if(CanPlay()) GetCharacterMovement()->MaxWalkSpeed = 700.0f; }
void AWiraCharacter::StopSprint() { GetCharacterMovement()->MaxWalkSpeed = 420.0f; }

AActor* AWiraCharacter::FindInteractionTarget(FHitResult* Contact) const
{
    if(!CanPlay() || !Controller || !GetWorld())return nullptr;
    FVector Origin; FRotator Rotation;
    Controller->GetPlayerViewPoint(Origin,Rotation);
    FHitResult Hit;
    if(!TraceUseRay(Origin,Rotation.Vector(),Hit))return nullptr;
    if(Contact)*Contact=Hit;
    auto* Mission=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    return Mission?Mission->ResolveInteraction(Hit.GetActor()):Hit.GetActor();
}
bool AWiraCharacter::TraceUseRay(const FVector& ViewLocation,const FVector& Direction,FHitResult& Hit) const
{
    if(!CanPlay() || !GetWorld() || Direction.IsNearlyZero())return false;
    auto* Mission=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    auto* Terminal=Mission?Mission->GetDeploymentTerminal():nullptr;
    const float Reach=Terminal?FMath::Clamp(Terminal->InteractionRange,50.f,300.f):150.f;
    const FVector End=ViewLocation+Direction.GetSafeNormal()*(FMath::Max(150.f,Reach)+FVector::Dist(ViewLocation,GetActorLocation()));
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WiraInteraction),true,this);
    if(!GetWorld()->LineTraceSingleByChannel(Hit,ViewLocation,End,ECC_Visibility,Params))return false;
    AActor* Target=Hit.GetActor();
    if(!IsValid(Target) || Target->IsHidden())return false;
    if(FVector::DistSquared(Hit.ImpactPoint,GetActorLocation())>FMath::Square(Terminal && Terminal->OwnsSurface(Target)?Reach:150.f))return false;
    FHitResult Wall;
    Params.AddIgnoredActor(Target);
    if(Terminal && Terminal->OwnsSurface(Target))Params.AddIgnoredActor(Terminal);
    return !GetWorld()->LineTraceSingleByChannel(Wall,GetActorLocation()+FVector(0,0,40),Hit.ImpactPoint,ECC_Visibility,Params);
}
void AWiraCharacter::PrimaryPressed()
{
    auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(Mode && Mode->IsPuzzleVisitActive()){Interact();return;}
    if(CombatComponent)CombatComponent->FireWeapon();
}
void AWiraCharacter::FieldHelp()
{
    if(CanPlay())if(auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>())M->RequestBearing();
}
void AWiraCharacter::Scan()
{
    if(CanPlay() && Controller && Detective)Detective->Toggle();
}
void AWiraCharacter::Interact()
{
    if(CombatComponent->Locked())return;
    auto* ModeNow=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    const bool InChamber=ModeNow && ModeNow->IsPuzzleVisitActive();
    if(InChamber && LastRoomPress==GFrameCounter)return;
    AActor* Target=FindInteractionTarget();
    if(InChamber)
    {
        if(!ModeNow->IsGameplayActive() || (!Cast<AWiraPuzzleStation>(Target) && !Cast<AWiraPuzzleClue>(Target)))return;
        LastRoomPress=GFrameCounter;
    }
    if (!Target) return;
    if (auto* Enemy=Cast<AWiraEnemyCharacter>(Target))
    {
        if (!Enemy->TryArrest())
            if (auto* Mode=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()))
                Mode->ShowFeedback(FText::FromString(TEXT("Reduce suspect HP to zero before arresting.")));
        return;
    }
    if (Target->GetClass()->ImplementsInterface(UWiraInteractable::StaticClass()))
        IWiraInteractable::Execute_Interact(Target,this);
}


void AWiraCharacter::BeginPlay()
{
    Super::BeginPlay();
    Health=FMath::Max(1.0f,MaxHealth);
    TrainingStartLocation=GetActorLocation();
    WiraMedia::Mannequin(GetMesh(),GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    if(GetMesh()->GetSkeletalMeshAsset())
        for(auto* Part:{BlockoutTorso.Get(),BlockoutHead.Get(),BlockoutLeftArm.Get(),BlockoutRightArm.Get(),BlockoutLeftLeg.Get(),BlockoutRightLeg.Get()})Part->SetHiddenInGame(true);
    if(auto* Prop=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Wira/Campaign/Art/SM_WiraProp.SM_WiraProp")))
    {
        FPGun->SetStaticMesh(Prop);
        FPGun->SetRelativeScale3D(FVector(1));
        FPGun->SetRelativeRotation(FRotator(0,90,0));
        FPGun->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Campaign/Art/M_WiraProp.M_WiraProp")));
    }
    if(!CombatComponent->ShotSound)CombatComponent->ShotSound=WiraMedia::Sound(TEXT("sfx_stungun_fire"));
    ConfigureDesktopFirstPerson();
    FPLeftHand->SetRelativeLocation(FVector(35,-18,-22));
    FPRightHand->SetRelativeLocation(FVector(35,18,-22));
    FPGun->SetRelativeLocation(FVector(47,18,-18));
}

void AWiraCharacter::ConfigureDesktopFirstPerson()
{
    bDesktopVisuals=true;
    FPLeftHand->SetHiddenInGame(true);FPRightHand->SetHiddenInGame(true);FPBoot->SetHiddenInGame(true);
    if(auto* Hero=WiraFX::Asset<USkeletalMesh>(TEXT("SK_Hero")))
    {
        GetMesh()->SetSkeletalMesh(Hero);
        GetMesh()->SetAnimInstanceClass(UWiraPoseInstance::StaticClass());
    }
    FPGun->ComponentTags.AddUnique(TEXT("WiraStunProp"));
    auto* Guard=FParse::Param(FCommandLine::Get(),TEXT("WiraLegacyTakes"))?nullptr:WiraFX::Asset<USkeletalMesh>(TEXT("SK_Visor"));
    if(!Guard)Guard=WiraFX::Asset<USkeletalMesh>(TEXT("SK_Guard"));
    if(Guard)
    {
        ViewBody=NewObject<USkeletalMeshComponent>(this);
        ViewBody->SetupAttachment(FollowCamera);
        ViewBody->SetOnlyOwnerSee(true);ViewBody->SetCastShadow(false);
        ViewBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ViewBody->ComponentTags.Add(TEXT("WiraFirstPersonVisible"));
        ViewBody->SetRelativeLocationAndRotation(FVector(2,0,-160),FRotator(0,-90,0));
        ViewBody->SetSkeletalMesh(Guard);
        // The cropped reference pose ends below the eye. A raised hand can extend well
        // beyond its imported bounds, especially looking horizontally in a wide viewport.
        ViewBody->SetBoundsScale(1.75f);
        ViewBody->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        ViewBody->RegisterComponent();
        ViewBody->SetAnimInstanceClass(UWiraPoseInstance::StaticClass());
    }
    Rifle=WiraFX::Part(this,FollowCamera,TEXT("SM_FinBullpup"));
    if(!FParse::Param(FCommandLine::Get(),TEXT("WiraLowFX")))
    {
        GripLight=WiraFX::LocalKey(this,FollowCamera,76);
        if(GripLight)
        {
            GripLight->SetInverseExposureBlend(.84f);
            GripLight->SetRelativeLocation(FVector(34,-6,4));
        }
    }
    Rifle->ComponentTags.Add(TEXT("WiraBullpup"));Rifle->SetOnlyOwnerSee(true);Rifle->ComponentTags.Add(TEXT("WiraFirstPersonVisible"));
    // Reuse component names referenced by existing BP_Wira_Player assets.
    // Runtime setup also handles Blueprint-serialized third-person camera defaults.
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = true;
    bUseControllerRotationRoll = false;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->bUseControllerDesiredRotation = false;

    CameraBoom->TargetArmLength = 0.0f;
    CameraBoom->bDoCollisionTest = false;
    CameraBoom->bEnableCameraLag = false;
    CameraBoom->bEnableCameraRotationLag = false;
    CameraBoom->Deactivate();

    FollowCamera->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    const float MaxEyeOffset = FMath::Max(0.0f, GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() - 12.0f);
    BaseEyeHeight = FMath::Clamp(DesktopFirstPersonEyeHeight, 0.0f, MaxEyeOffset);
    FollowCamera->SetRelativeLocation(FVector(0.0f, 0.0f, BaseEyeHeight));
    FollowCamera->SetRelativeRotation(FRotator::ZeroRotator);
    FollowCamera->bUsePawnControlRotation = true;
    FollowCamera->bLockToHmd = false;
    FollowCamera->SetFieldOfView(FMath::Clamp(DesktopFirstPersonFOV, 60.0f, 110.0f));

    TInlineComponentArray<UCameraComponent*> PawnCameras;
    GetComponents(PawnCameras);
    for (UCameraComponent* PawnCamera : PawnCameras)
    {
        PawnCamera->SetActive(PawnCamera == FollowCamera.Get());
    }

    // Hide the owner's body/cosmetics only from their own view. Enemy meshes are untouched.
    // Future first-person arms can opt in using the component tag WiraFirstPersonVisible.
    TInlineComponentArray<UMeshComponent*> PlayerVisuals;
    GetComponents(PlayerVisuals);
    for (UMeshComponent* PlayerVisual : PlayerVisuals)
    {
        if (!PlayerVisual->ComponentHasTag(TEXT("WiraFirstPersonVisible")))
        {
            PlayerVisual->SetOwnerNoSee(true);
        }
    }
}
bool AWiraCharacter::CanPlay() const
{
    const auto* M=GetWorld()?Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()):nullptr;
    return Health>0 && M && (M->IsGameplayActive() || (M->IsMissionComplete() && !UGameplayStatics::IsGamePaused(this)));
}
FRotator AWiraCharacter::MovementRotation() const
{ return FRotator(0,Controller?Controller->GetControlRotation().Yaw:GetActorRotation().Yaw,0); }
void AWiraCharacter::SafeJump() { if (CanPlay() && !CombatComponent->Locked()) Jump(); }
float AWiraCharacter::TakeDamage(float Amount,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer)
{
    auto* Mode=GetWorld()?Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()):nullptr;
    if (!CanPlay() || !Mode || !Mode->IsGameplayActive() || Mode->IsPuzzleVisitActive() || !FMath::IsFinite(Amount) || Amount<=0) return 0;
    const float Applied=FMath::Clamp(Super::TakeDamage(Amount,Event,EventInstigator,Causer),0.0f,Health);
    Health=WiraRules::DamageHealth(Health,Applied);
    if(Applied>0){CombatComponent->OnHurt(Applied,Causer);Mode->OnHUDChanged.Broadcast();}
    if(Applied>0)WiraMedia::Play(this,TEXT("sfx_wira_hit_reaction"));
    if (Applied>0 && GetWorld()->GetTimeSeconds()>=NextDamageNotice)
    {
        Mode->ShowFeedback(FText::FromString(Health<=25 ? TEXT("LOW HEALTH - retreat and avoid incoming attacks!") : TEXT("Taking damage - move away from the attack!")),1.5f);
        NextDamageNotice=GetWorld()->GetTimeSeconds()+1.5f;
    }
    if (Health<=0)
    {
        GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->DisableMovement();
        if (auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode())) M->FailMission();
    }
    return Applied;
}

void AWiraCharacter::RestoreForVIP()
{
    Health=MaxHealth;
    NextDamageNotice=0;
    CombatComponent->ResetForVIP();
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
bool AWiraCharacter::RecoverTutorialFall()
{
    UWorld* World=GetWorld();
    auto* Mode=World->GetAuthGameMode<AWiraGameMode>();
    if(!Mode || (Mode->CampaignStage()!=0 && Mode->CampaignStage()!=3) || !IsPlayerControlled() || Health<=0 ||
        World->GetTimeSeconds()<NextFallRecovery || Mode->IsPuzzleVisitActive())return false;
    if(Mode->IsFinale())return false;
    const AActor* Start=Mode->ChoosePlayerStart(GetController());
    if(!Start)return false;

    const auto* Capsule=GetCapsuleComponent();
    const FCollisionShape Shape=Capsule->GetCollisionShape();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(WiraRoadRecovery),false,this);
    const FRotator Facing=Start->GetActorRotation();
    // A moving actor may be standing at the start. Only use a clear, grounded capsule.
    for(double Offset : {0.,120.,-120.,240.,-240.})
    {
        const FVector Top=Start->GetActorLocation()+Facing.RotateVector(FVector(0,Offset,0));
        FHitResult Floor;
        if(!World->LineTraceSingleByChannel(Floor,Top,Top-FVector(0,0,200),ECC_Pawn,Query)
            || !GetCharacterMovement()->IsWalkable(Floor) || !Floor.GetComponent() || Floor.GetComponent()->Mobility!=EComponentMobility::Static)continue;
        const FVector Safe=Floor.ImpactPoint+FVector(0,0,Capsule->GetScaledCapsuleHalfHeight()+5);
        if(World->OverlapBlockingTestByChannel(Safe,FQuat::Identity,ECC_Pawn,Shape,Query))continue;
        if(!SetActorLocationAndRotation(Safe,Facing,false,nullptr,ETeleportType::TeleportPhysics))continue;
        NextFallRecovery=World->GetTimeSeconds()+2;
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        GetController()->SetControlRotation(Facing);
        UE_LOG(LogTemp,Display,TEXT("Campaign fall recovered at %s"),*Safe.ToString());
        return true;
    }
    return false;
}

void AWiraCharacter::FellOutOfWorld(const UDamageType& DamageType)
{
    if(RecoverTutorialFall())return;
    Health=0; GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->DisableMovement();
    if(auto* Mode=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode())) Mode->FailMission();
}

void AWiraCharacter::ClearArrestPrompt(AActor* Suspect)
{
    FocusedInteractionPrompt=FText::GetEmpty();
    NextFocusUpdate=0;
    if(Detective)Detective->ForgetArrested(Suspect);
}
void AWiraCharacter::PlayActionFeedback(int32 ActionIndex,bool bHit,bool ShieldContact)
{

    ActiveAction=ActionIndex; ActionRemaining=.25f; FeedbackRemaining=.55f;
    if(ShieldContact){CombatFeedback=bHit?TEXT("SHIELD OFFLINE"):TEXT("SHIELDED  /  Use Stun Gun");return;}
    CombatFeedback=bHit ? (CombatComponent->GetCurrentWeapon()==EWiraWeaponType::PulseRifle && ActionIndex==4?
        TEXT("VIP  /  Impact confirmed"):TEXT("HIT - non-lethal")) : TEXT("MISS / target blocked");
}
void AWiraCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    // The tutorial street is at Z=67 cm, far above the world's default Kill Z.
    if(GetActorLocation().Z < 1450 && Health>0 && IsPlayerControlled())
    {
        auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>();
        if(Mode && (Mode->CampaignStage()==3 || (Mode->CampaignStage()==0 && GetActorLocation().Z < -150)) && !Mode->IsPuzzleVisitActive())
            FellOutOfWorld(*GetDefault<UDamageType>());
    }
    if (GetWorld()->GetTimeSeconds()>=NextFocusUpdate)
    {
        NextFocusUpdate=GetWorld()->GetTimeSeconds()+0.1f;
        FocusedInteractionPrompt=FText::GetEmpty();
        AActor* Target=FindInteractionTarget();
        if (auto* Enemy=Cast<AWiraEnemyCharacter>(Target))
        {
            if(Enemy->EnemyKind==EWiraEnemyKind::BossVIP)
            {
                if(Enemy->Health>0)FocusedInteractionPrompt=FText::FromString(Enemy->Shielded()?TEXT("[1] Disrupt shield"):CombatComponent->Authorized()?TEXT("[2] Authorized rifle"):TEXT("Find the VIP rifle"));
            }
            else if (!Enemy->IsDefeated) FocusedInteractionPrompt=FText::FromString(Enemy->IsDowned() ? TEXT("[E] Arrest suspect") : TEXT("Subdue suspect before arresting"));
        }
        else if (Target && Target->GetClass()->ImplementsInterface(UWiraInteractable::StaticClass()))
        {
            const FText Prompt=IWiraInteractable::Execute_GetInteractionPrompt(Target);
            if(const auto* Node=Cast<AWiraFieldNode>(Target);Prompt.IsEmpty() && Node && !Node->IsLogged() && Detective && !Detective->IsEnabled())
                FocusedInteractionPrompt=FText::FromString(TEXT("[R] Cyber Detective Mode"));
            if (!Prompt.IsEmpty()) FocusedInteractionPrompt=(Cast<AWiraPuzzleStation>(Target)||Cast<AWiraPuzzleClue>(Target))?Prompt:FText::Format(FText::FromString(TEXT("[E] {0}")),Prompt);
        }
    }
    if(bDesktopVisuals)
    {
        auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>();
        const bool Walking=Mode && Mode->IsGameplayActive() && GetCharacterMovement()->IsMovingOnGround() && GetVelocity().Size2D()>55;
        if(Walking && !bStepRequested)StepLoop=UGameplayStatics::SpawnSound2D(this,WiraMedia::Sound(TEXT("sfx_wira_footsteps")),.25f);
        bStepRequested=Walking;
        if(!Walking && IsValid(StepLoop)){StepLoop->Stop();StepLoop=nullptr;}
        if(Mode && Mode->CampaignStage()==0 && Walking && !GetLastMovementInputVector().IsNearlyZero())
        {
            if(FVector::Dist2D(TrainingStartLocation,GetActorLocation())>150)Mode->RecordAction(EWiraAction::Move);
            if(GetVelocity().Size2D()>450) Mode->RecordAction(EWiraAction::Sprint);
        }
    }
    FeedbackRemaining=FMath::Max(0.0f,FeedbackRemaining-DeltaSeconds);
    ActionRemaining=FMath::Max(0.0f,ActionRemaining-DeltaSeconds);
    if(!bDesktopVisuals)return;
    auto* RoomMode=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    const bool Hidden=!RoomMode || RoomMode->IsPuzzleVisitActive() || RoomMode->IsFrontEndMenu() || Health<=0;
    const auto Type=CombatComponent->GetCurrentWeapon();
    const int32 Swing=CombatComponent->Action;
    const bool HandsBusy=Hidden || (Swing>=0 && Swing!=4);
    if(ViewBody)ViewBody->SetHiddenInGame(Hidden);
    FPGun->SetHiddenInGame(HandsBusy || Type!=EWiraWeaponType::StunGun);
    Rifle->SetHiddenInGame(HandsBusy || Type!=EWiraWeaponType::PulseRifle);
    const bool Live=Type==EWiraWeaponType::PulseRifle;
    const float Cycle=CombatComponent->Cycle();
    const bool Firing=Swing==4;
    if(GripLight)
    {
        if(GripLight->IsVisible()==Hidden)GripLight->SetVisibility(!Hidden);
        const float Emit=Firing?FMath::Max(0.f,1.f-Cycle*3.4f):0.f;
        GripLight->SetLightColor(Live?FLinearColor(1,.78,.55):FLinearColor(.36,.74,1));
        GripLight->SetIntensity(1.5f+Emit*(Live?3.4f:2.3f));
    }
    if(HandsBusy)return;
    // Weapon-space impulse. No pitch input, camera transform or changes to the trace.
    const float Peak=Live?.16f:.24f;
    const float Recoil=Firing && !FParse::Param(FCommandLine::Get(),TEXT("WiraNoRecoil"))?
        (Cycle<Peak?FMath::SmoothStep(0.f,Peak,Cycle):1-FMath::SmoothStep(Peak,1.f,Cycle))*(Live?1.12f:.63f):0;
    const float Dip=FMath::Sin(PI*CombatComponent->EquipMotion());
    const float Sway=FMath::Sin(GetWorld()->GetTimeSeconds()*2.8f)*.27f;
    const bool Aim=CombatComponent->Aiming;
    const FVector Position(47-6*Recoil,Aim?5:17,(Aim?-11:-18)+Sway+3*Recoil-Dip*37-CombatComponent->Flinch*13-(CombatComponent->Locked()?14:0));
    FPGun->SetRelativeLocationAndRotation(Position,(FRotator(6*Recoil-Dip*30,0,0).Quaternion()*FRotator(0,90,0).Quaternion()));
    Rifle->SetRelativeLocationAndRotation(Position+FVector(-6,Aim?-3:-1,Aim?-12:-7),FRotator(5*Recoil-Dip*27,0,0));
}
void AWiraCharacter::OnJumped_Implementation()
{
    Super::OnJumped_Implementation();
    if(auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>())Mode->RecordAction(EWiraAction::Jump);
}
