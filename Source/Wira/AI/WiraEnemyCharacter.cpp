#include "AI/WiraEnemyCharacter.h"
#include "Game/WiraMedia.h"
#include "Interaction/WiraPuzzleVisuals.h"
#include "Characters/WiraCharacter.h"
#include "Combat/WiraCombatComponent.h"
#include "Combat/WiraEffects.h"
#include "Combat/WiraPoseInstance.h"
#include "Animation/AnimSequence.h"
#include "Materials/MaterialInterface.h"
#include "NavigationSystem.h"
#include "AI/WiraEncounterSpawner.h"
#include "Interaction/WiraDamageZone.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraMissionRules.h"
#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "BrainComponent.h"
#include "UI/WiraEnemyHealthBar.h"
#include "Characters/WiraVRCharacter.h"
#include "Game/WiraMissionSetup.h"
#include "Components/WidgetComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
AWiraEnemyCharacter::AWiraEnemyCharacter()
{
    PrimaryActorTick.bCanEverTick=true;
    bUseControllerRotationYaw=false;
    AutoPossessAI=EAutoPossessAI::PlacedInWorldOrSpawned;
    AIControllerClass=AAIController::StaticClass();
    GetCharacterMovement()->bOrientRotationToMovement=true;
    GetCharacterMovement()->RotationRate=FRotator(0,540,0);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    BlockoutBody=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlockoutBody"));
    BlockoutBody->SetupAttachment(GetCapsuleComponent());
    BlockoutBody->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    BlockoutBody->SetRelativeScale3D(FVector(.42f,.32f,.6f));
    BlockoutBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BlockoutHead=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlockoutHead"));
    BlockoutHead->SetupAttachment(GetCapsuleComponent());
    BlockoutHead->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    BlockoutHead->SetRelativeLocation(FVector(0,0,68)); BlockoutHead->SetRelativeScale3D(FVector(.2f));
    BlockoutHead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    AttackMarker=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AttackMarker"));
    AttackMarker->SetupAttachment(GetCapsuleComponent());
    AttackMarker->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
    AttackMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision); AttackMarker->SetHiddenInGame(true); AttackMarker->SetCastShadow(false);
    StatusText=CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusText"));
    StatusText->SetupAttachment(GetCapsuleComponent()); StatusText->SetRelativeLocation(FVector(0,0,120));
    WiraPuzzleVisuals::SetupTextMaterial(StatusText);
    StatusText->SetHorizontalAlignment(EHTA_Center); StatusText->SetWorldSize(13);
    HealthWidget=CreateDefaultSubobject<UWidgetComponent>(TEXT("EnemyHealthWidget")); HealthWidget->SetupAttachment(GetCapsuleComponent());
    HealthWidget->SetWidgetClass(UWiraEnemyHealthBar::StaticClass()); HealthWidget->SetDrawSize(FVector2D(150,16));
    HealthWidget->SetRelativeLocation(FVector(0,0,108)); HealthWidget->SetRelativeScale3D(FVector(.35f));
    HealthWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CuffTarget=CreateDefaultSubobject<USphereComponent>(TEXT("CuffTarget"));
    CuffTarget->SetupAttachment(GetCapsuleComponent()); CuffTarget->SetRelativeLocation(FVector(0,0,50));
    CuffTarget->SetSphereRadius(22); CuffTarget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
void AWiraEnemyCharacter::SetupRider()
{
    const FString Base=TEXT("/Game/Wira/Campaign/Characters/MatRempit/");
    auto* Body=LoadObject<USkeletalMesh>(nullptr,*(Base+TEXT("SK_MatRempit.SK_MatRempit")));
    if(!Body)return;
    auto* Suit=LoadObject<UMaterialInterface>(nullptr,*(Base+TEXT("M_Rempit.M_Rempit")));
    if(!Suit)return;
    for(const TCHAR* Gait:{TEXT("Idle"),TEXT("Walk"),TEXT("Jog")})
    {
        const FString Key=FString(TEXT("A_Rempit_"))+Gait;
        auto* Clip=LoadObject<UAnimSequence>(nullptr,*(Base+Key+TEXT(".")+Key));
        if(!Clip || Clip->GetSkeleton()!=Body->GetSkeleton()){RiderClips.Reset();return;}
        RiderClips.Add(Clip);
    }
    GetMesh()->SetSkeletalMesh(Body);
    GetMesh()->SetMaterial(0,Suit);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),FRotator(0,-90,0));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    UpdateGait();
    UE_LOG(LogTemp,Display,TEXT("CITY_RIDER %s clips=%d"),*Body->GetName(),RiderClips.Num());
}
void AWiraEnemyCharacter::UpdateGait()
{
    if(!RiderClips.Num() || IsDefeated || IsDowned())return;
    const double Speed=GetVelocity().Size2D();
    const int32 Gait=Speed<8?0:Speed<220?1:2;
    if(Gait==RiderGait)return;
    RiderGait=Gait;
    if(auto* Anim=Cast<UWiraPoseInstance>(GetMesh()->GetAnimInstance()))Anim->Gait=RiderClips[Gait];
}
void AWiraEnemyCharacter::BeginPlay()
{
    Super::BeginPlay();
    ConfigureFighter();
    WiraMedia::Mannequin(GetMesh(),GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    if (GetMesh()->GetSkeletalMeshAsset()) { BlockoutBody->SetVisibility(false); BlockoutHead->SetVisibility(false); }
    Health=FMath::Max(1.0f,MaxHealth);
    if (auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode())) M->RegisterEnemy(this);
    if (AAIController* AI=Cast<AAIController>(GetController()))
        if (BehaviorTree) bUsingBehaviorTree=AI->RunBehaviorTree(BehaviorTree);
}
void AWiraEnemyCharacter::Tick(float DT)
{
    Super::Tick(DT);
    if(auto* Mode=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()))SetPuzzleSuspended(Mode->IsPuzzleVisitActive());
    if(bPuzzleSuspended)return;
    const auto PreviousState=State;
    if (!bUsingBehaviorTree && !IsDefeated && !IsDowned()) UpdateCombatAI(DT);
    if(PreviousState!=State)
        if(auto* Game=GetWorld()->GetAuthGameMode<AWiraGameMode>())Game->OnHUDChanged.Broadcast();
    AnimateFighter();
    UpdateGait();
    const APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
    if (!P || IsDefeated) return;
    FVector View; FRotator Rotation; P->GetActorEyesViewPoint(View,Rotation);
    StatusText->SetWorldRotation((View-StatusText->GetComponentLocation()).Rotation());
    // Only the three nearest ordinary enemy labels are visible; the boss has its own status.
    int32 Nearer=0;
    const float D=FVector::DistSquared(P->GetActorLocation(),GetActorLocation());
    if (!IsDowned() && EnemyKind!=EWiraEnemyKind::BossVIP)
        for (TActorIterator<AWiraEnemyCharacter> It(GetWorld());It && Nearer<3;++It)
            if (*It!=this && !It->IsDefeated && !It->IsDowned() && FVector::DistSquared(P->GetActorLocation(),It->GetActorLocation())<D) ++Nearer;
    FCollisionQueryParams ViewCheck(SCENE_QUERY_STAT(WiraLabelSight),true,this);
    ViewCheck.AddIgnoredActor(P);
    bInSight=D<FMath::Square(1800.0f) && !GetWorld()->LineTraceTestByChannel(View,GetActorLocation(),ECC_Visibility,ViewCheck);
    const bool Visible=(IsDowned() || Nearer<3) && bInSight;
    const bool Warning=State==EWiraEnemyState::Windup;
    const auto* Game=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    const bool Desktop=Game && (Game->CampaignStage()>=0 || (Game->GetSetup() && Game->GetSetup()->bBossMission)) && !Cast<AWiraVRCharacter>(P);
    StatusText->SetVisibility(!Desktop && Visible && (IsDowned() || Warning));
    HealthWidget->SetVisibility(!Desktop && !IsDowned() && Visible && EnemyKind!=EWiraEnemyKind::BossVIP);
    HealthWidget->SetWorldRotation((View-HealthWidget->GetComponentLocation()).Rotation());
    if(DisplayedHealth!=Health)
        if(auto* Bar=Cast<UWiraEnemyHealthBar>(HealthWidget->GetUserWidgetObject()))
        {
            Bar->SetHealthFraction(Health/FMath::Max(1.f,MaxHealth));
            DisplayedHealth=Health;
        }
    if(StatusText->IsVisible())
    {
        StatusText->SetText(FText::FromString(!Warning?TEXT("SUBDUED"):Move==EWiraMove::Rush?TEXT("RUSH   /   SIDESTEP"):Move==EWiraMove::Voltage?TEXT("HIGH VOLTAGE"):Move==EWiraMove::Device?TEXT("SIGNAL BOMB"):Move==EWiraMove::Palm?TEXT("PALM THRUST"):Move==EWiraMove::Burst?TEXT("SURGE"):TEXT("STRIKE")));
        StatusText->SetTextRenderColor(Warning?FColor::Red:FColor::Cyan);
    }
}
void AWiraEnemyCharacter::UpdateCombatAI(float DT)
{

    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    auto* AI=Cast<AAIController>(GetController());
    if (!AI || Health<=0) return;
    if (bPuzzleSuspended || !M || M->IsPuzzleVisitActive() || !M->IsGameplayActive() || IsDowned() || IsDefeated) { AI->StopMovement(); return; }
    if (bTrainingPassive || (M->IsFinale() && !M->FinaleArmed())) { AI->StopMovement(); return; }
    auto* P=Cast<AWiraCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!IsValid(P)) return;
    const float Now=GetWorld()->GetTimeSeconds();
    const float Distance=FVector::Dist(GetActorLocation(),P->GetActorLocation());
    FCollisionQueryParams Sight(SCENE_QUERY_STAT(WiraSight),true,this);
    Sight.AddIgnoredActor(P);
    const bool LOS=AI->LineOfSightTo(P) && !GetWorld()->LineTraceTestByChannel(GetActorLocation(),P->GetActorLocation(),ECC_Visibility,Sight);
    // Leave room to read a case file. A close approach or taking damage still starts the encounter.
    const float WakeRange=(M->CampaignStage()==1 || M->CampaignStage()==2 || M->CampaignStage()==3) && M->SystemsOnline()<3 &&
        Health>=MaxHealth && Now-LastSeenTime>LoseInterestSeconds?FMath::Min(DetectionRange,M->CampaignStage()==2?670.f:480.f):DetectionRange;
    if(Distance<=WakeRange && LOS && Now-LastSeenTime>LoseInterestSeconds)
        WiraMedia::Spatial(this,EnemyKind==EWiraEnemyKind::MatRempit?TEXT("vo_rempit_spawn"):
            EnemyKind==EWiraEnemyKind::BossVIP?TEXT("vo_boss_spawn"):
            EnemyKind==EWiraEnemyKind::CableThief?TEXT("vo_beggar_spawn"):TEXT("vo_scavenger_spawn"));
    if (Distance<=WakeRange && LOS)
    { LastSeenTime=Now; LastKnownPlayerLocation=P->GetActorLocation(); }
    if(AdvanceAttack(P,DT,LOS))return;
    if(P->GetCombatComponent()->Protected()){AI->StopMovement();return;}
    if (Now-LastSeenTime>LoseInterestSeconds)
    {
        State=EWiraEnemyState::Idle;
        if (PatrolPoints.Num()>0 && IsValid(PatrolPoints[PatrolIndex%PatrolPoints.Num()]))
        {
            AActor* Point=PatrolPoints[PatrolIndex%PatrolPoints.Num()];
            if (FVector::DistSquared(GetActorLocation(),Point->GetActorLocation())<FMath::Square(100.0f)) ++PatrolIndex;
            else if (Now>=NextPathUpdateTime && bUseNavigation) { AI->MoveToActor(Point,30); NextPathUpdateTime=Now+.6f; }
        }
        else AI->StopMovement();
        return;
    }
    // Hold the server deck when the player retreats down the stairs.
    const bool Tower=M->CampaignStage()==3 && EnemyKind==EWiraEnemyKind::Scavenger;
    if(Tower && (P->GetActorLocation().Y<2890 || FMath::Abs(P->GetActorLocation().Z-2537)>145))
    {
        if(Now>=NextPathUpdateTime && Cover.Num() && IsValid(Cover[0]))
        {
            AI->MoveToActor(Cover[0],40,true,true,true,nullptr,false);
            NextPathUpdateTime=Now+.65f;
        }
        State=EWiraEnemyState::Investigate;
        return;
    }
    if(LOS && Now>=SpecialReady && BeginSignature(P,Distance))return;
    if(EnemyKind==EWiraEnemyKind::CableThief && LOS && Distance<Special.Range &&
       SpecialReady>Now && SpecialReady-Now<WindupSeconds+1.14f)
    {AI->StopMovement();Face(P->GetActorLocation());State=EWiraEnemyState::Chasing;return;}
    if(Distance<=AttackRange && LOS){BeginMove(EWiraMove::Strike,P,WindupSeconds);return;}
    State=LOS?EWiraEnemyState::Chasing:EWiraEnemyState::Investigate;
    if (!LOS)
    {
        if (FVector::DistSquared(GetActorLocation(),LastKnownPlayerLocation)<FMath::Square(100.0f)) AI->StopMovement();
        else if (bUseNavigation && Now>=NextPathUpdateTime)
        {
            FVector Goal=LastKnownPlayerLocation;
            if(Tower)
            {
                // Advance along archive partitions only while they shorten the search.
                double Best=FVector::Dist2D(GetActorLocation(),Goal)-120.;
                for(const auto& Post:Cover)
                {
                    if(!IsValid(Post))continue;
                    const auto At=Post->GetActorLocation();
                    const double Remaining=FVector::Dist2D(At,LastKnownPlayerLocation);
                    if(Remaining<Best && FVector::Dist2D(At,GetActorLocation())>115)
                    {Goal=At;Best=Remaining;}
                }
            }
            AI->MoveToLocation(Goal,50.0f,true,true,true,true,nullptr,!Tower);
            NextPathUpdateTime=Now+.4f;
        }
        else if (!bUseNavigation)
        { FVector Direction=LastKnownPlayerLocation-GetActorLocation(); Direction.Z=0; AddMovementInput(Direction.GetSafeNormal()); }
        return;
    }
    if (bUseNavigation && Distance>350)
    {
        if (Now>=NextPathUpdateTime) { if(AI->MoveToActor(P,FMath::Max(0.0f,AttackRange-80),false)==EPathFollowingRequestResult::Failed)NextPathUpdateTime=Now;else NextPathUpdateTime=Now+.4f; }
        if(Now>=NextPathUpdateTime)AddMovementInput((P->GetActorLocation()-GetActorLocation()).GetSafeNormal2D());
    }
    else { FVector Direction=P->GetActorLocation()-GetActorLocation(); Direction.Z=0; AddMovementInput(Direction.GetSafeNormal()); }
}
float AWiraEnemyCharacter::TakeDamage(float Amount,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer)
{ const float Before=Health; TakeWiraDamage(Amount,false); return Before-Health; }
void AWiraEnemyCharacter::TakeWiraDamage(float Amount,bool bStun)
{
    ReceiveStrike(Amount,bStun,0);
}
void AWiraEnemyCharacter::AdvanceBossPhases()
{
    if (EnemyKind!=EWiraEnemyKind::BossVIP) return;
    const int32 NewPhase=Health/MaxHealth<=.3f ? 3 : Health/MaxHealth<=.7f ? 2 : 1;
    while(BossPhase<NewPhase)
    {
        ++BossPhase;
        Interrupt(EWiraEnemyState::PhaseShift,1.25f);SpecialReady=NowSec()+2.3f;
        // A single strike may cross both thresholds. Keep every phase event
        // and play only the arrival cue at the resulting phase.
        if(BossPhase==NewPhase)WiraFX::Play(this,TEXT("S_Surge"));
        OpenUntil=0;NextBurst=BossPhase==3;
        const int32 I=BossPhase-2;
        if (PhaseEncounters.IsValidIndex(I) && IsValid(PhaseEncounters[I])) PhaseEncounters[I]->StartEncounter();
        if (PhaseHazards.IsValidIndex(I) && IsValid(PhaseHazards[I])) PhaseHazards[I]->SetZoneEnabled(true);
        OnBossPhaseChanged(BossPhase);
    }
}
void AWiraEnemyCharacter::EnterDownedState()
{
    Interrupt(EWiraEnemyState::Knockdown,.72f); IsStunned=true; AttackMarker->SetHiddenInGame(true);
    if (auto* AI=Cast<AAIController>(GetController())) { AI->StopMovement(); if (AI->GetBrainComponent()) AI->GetBrainComponent()->StopLogic(TEXT("Permanently downed")); }
    GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    // Placeholder pose; character art can replace this via OnKnockedDown without moving the capsule.
    BlockoutBody->SetRelativeRotation(FRotator(90,0,0)); BlockoutBody->SetRelativeLocation(FVector(0,0,-60));
    BlockoutHead->SetRelativeLocation(FVector(40,0,-60));
    StatusText->SetRelativeLocation(CuffTarget->GetRelativeLocation());
    if (auto* Mode=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()))
    {
        Mode->FieldProgress();
        Mode->ShowFeedback(FText::FromString(TEXT("Suspect subdued. Approach to arrest.")));
    }
    if(!Cast<UWiraPoseInstance>(GetMesh()->GetAnimInstance()))
    {
        GetMesh()->bPauseAnims=true;
        GetMesh()->SetRelativeLocationAndRotation(FVector(-70,0,-66),FRotator(0,-90,90));
    }
    WiraMedia::Spatial(this,TEXT("sfx_enemy_knockdown"));
    OnKnockedDown();
}
bool AWiraEnemyCharacter::TryArrestAt(FVector HandLocation,AActor* Interactor)
{
    if (!IsDowned() || Interactor!=UGameplayStatics::GetPlayerPawn(this,0) || FVector::DistSquared(HandLocation,CuffTarget->GetComponentLocation())>FMath::Square(32.0f)) return false;
    FHitResult Hit; FCollisionQueryParams Params(SCENE_QUERY_STAT(WiraCuffLOS),true,Interactor); Params.AddIgnoredActor(this);
    if (GetWorld()->LineTraceSingleByChannel(Hit,HandLocation,CuffTarget->GetComponentLocation(),ECC_Visibility,Params)) return false;
    return TryArrest();
}
bool AWiraEnemyCharacter::TryArrest()
{
    if (bPuzzleSuspended || EnemyKind==EWiraEnemyKind::BossVIP || !WiraRules::CanArrest(Health,IsDowned(),IsDefeated)) return false;
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    if (!M || !M->RecordArrest(this)) return false;
    State=EWiraEnemyState::Arrested; IsDefeated=true; IsStunned=false;
    SetCombatLight(false);
    if (ArrestSound) UGameplayStatics::PlaySoundAtLocation(this,ArrestSound,GetActorLocation());
    WiraMedia::Spatial(this,TEXT("sfx_handcuff_click"));
    if(auto* P=Cast<AWiraCharacter>(UGameplayStatics::GetPlayerPawn(this,0)))
    {
        P->GetCombatComponent()->Cuff();
        P->ClearArrestPrompt(this);
    }
    M->OnHUDChanged.Broadcast();
    Entered=NowSec();HealthWidget->SetVisibility(false);StatusText->SetVisibility(false);
    OnArrested(); SetActorEnableCollision(false);
    // Retain actor identity until level reload, so objective deduplication stays stable.
    return true;
}

void AWiraEnemyCharacter::SetPuzzleSuspended(bool Suspended)
{
    if(bPuzzleSuspended==Suspended)return;
    bPuzzleSuspended=Suspended;
    auto* AI=Cast<AAIController>(GetController());
    if(Suspended)
    {
        SetCombatLight(false);
        if(State==EWiraEnemyState::Windup || IsRiding())Recover();
        PuzzlePausedAt=GetWorld()->GetTimeSeconds();GetCharacterMovement()->StopMovementImmediately();
        if(AI){AI->StopMovement();if(AI->GetBrainComponent())AI->GetBrainComponent()->PauseLogic(TEXT("Wira puzzle visit"));}
    }
    else
    {
        const float Elapsed=FMath::Max(0.f,GetWorld()->GetTimeSeconds()-PuzzlePausedAt);
        Entered+=Elapsed;SpecialReady+=Elapsed;ResistUntil+=Elapsed;OpenUntil+=Elapsed;
        NextPathUpdateTime+=Elapsed;AttackAt+=Elapsed;RecoveryUntil+=Elapsed;LastSeenTime+=Elapsed;
        if(AI&&AI->GetBrainComponent()&&!IsDefeated)AI->GetBrainComponent()->ResumeLogic(TEXT("Wira puzzle returned"));
    }
}
