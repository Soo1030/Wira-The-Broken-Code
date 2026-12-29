#include "AI/WiraEnemyCharacter.h"
#include "AIController.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "TimerManager.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/TextRenderComponent.h"
#include "Combat/WiraEffects.h"
#include "Combat/WiraCombatComponent.h"
#include "Characters/WiraCharacter.h"
#include "Combat/WiraPoseInstance.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraMedia.h"

using EK=EWiraEnemyKind;
using ES=EWiraEnemyState;
using EM=EWiraMove;
float AWiraEnemyCharacter::NowSec()const{return GetWorld()->GetTimeSeconds();}
float AWiraEnemyCharacter::PoseClock()const{return (bPuzzleSuspended?PuzzlePausedAt:NowSec())-Entered;}
float AWiraEnemyCharacter::Reaction()const{return FMath::Max(0.f,1-(NowSec()-Flinched)/.32f);}
bool AWiraEnemyCharacter::Shielded()const{return BossPhase==2 && Health>0 && NowSec()>=OpenUntil;}
bool AWiraEnemyCharacter::IsRiding()const{return Move==EM::Rush && ((State==ES::Windup && Shifted) || State==ES::Rushing || State==ES::Braking);}
bool AWiraEnemyCharacter::Trail(FVector& Location)const
{
    Location=TracePoint;return EnemyKind==EK::Scavenger && Health>0 && NowSec()-LastTrail<4;
}
bool AWiraEnemyCharacter::HasDevice(FVector& Location)const
{
    if(!ReleasedDisc || !Disc || Disc->bHiddenInGame)return false;
    Location=Disc->GetComponentLocation();return true;
}
void AWiraEnemyCharacter::Flash(UParticleSystem* Effect,FVector Where,float Scale)
{
    WiraFX::Burst(this,Effect,Where,Scale);
}
void AWiraEnemyCharacter::ShowMeleeContact(FVector Where,int32 Hand,bool Heavy)
{
    if(GetNetMode()==NM_DedicatedServer || IsHidden())return;
    // Keep the purple Shinbi burst for the disruptor only. Wira's strike uses a
    // short fan of cool sparks which cannot mask the suspect behind it.
    const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
    const FVector Normal=Camera?(Camera->GetCameraLocation()-Where).GetSafeNormal():GetActorForwardVector();
    const FRotationMatrix Frame(FRotationMatrix::MakeFromZ(Normal).Rotator());
    const FVector Start=Where+Normal*3;
    const bool Metal=EnemyKind==EK::BossVIP;
    const int32 Count=FParse::Param(FCommandLine::Get(),TEXT("WiraLowFX"))?2:5;
    const FVector Side=Frame.GetUnitAxis(EAxis::X);
    for(int32 I=0;I<Count;++I)
    {
        if(!Sparks.IsValidIndex(I))
        {
            auto* Part=WiraFX::Part(this,GetRootComponent(),TEXT("Plane"),TEXT("M_Vis_Stream"));
            Part->SetAbsolute(true,true,true);
            WiraFX::Style(Part,Metal?FLinearColor(2.4f,1.3f,.44f):FLinearColor(.6f,1.4f,2.f));
            Sparks.Add(Part);
        }
        const FVector D=(Side.RotateAngleAxis(I*137.5f+21,Normal)+Side*Hand*.62+FVector::UpVector*(Heavy?.55:.1)).GetSafeNormal();
        WiraFX::Ribbon(Sparks[I],Start+D*((Heavy?17:12)-I),Start+D*2,Heavy?1.5f:1.1f);
    }
    GetWorldTimerManager().SetTimer(SparkExpiry,FTimerDelegate::CreateWeakLambda(this,[this]()
    {
        for(auto& Part:Sparks)Part->SetHiddenInGame(true);
    }),Heavy?.105f:.08f,false);
}
void AWiraEnemyCharacter::ConfigureFighter()
{
    struct FDefaults {float HP,Damage,Reach,Delay,Rest,Speed,Power,Warn,Reset,Range,Radius;};
    static constexpr FDefaults Table[]={
        {250,10,132,.52,1.2,325,50,2.45,8,850,185},
        {200,10,126,.47,.94,440,40,1.5,8,720,49},
        {200,10,350,.83,1.52,268,30,1.8,6.6,590,188},
        {500,15,160,.84,1.45,218,50,1.2,5,255,85},
        {100,10,120,.93,1.85,168,0,1,8,0,0}};
    const auto& D=Table[static_cast<uint8>(EnemyKind)];
    if(bUseArchetypeDefaults)
    {
        MaxHealth=D.HP;AttackDamage=D.Damage;AttackRange=D.Reach;WindupSeconds=D.Delay;AttackInterval=D.Rest;
        Special.Damage=D.Power;Special.Windup=D.Warn;Special.Cooldown=D.Reset;Special.Range=D.Range;Special.Radius=D.Radius;
        GetCharacterMovement()->MaxWalkSpeed=D.Speed;
    }
    if(GetNetMode()!=NM_DedicatedServer && !FParse::Param(FCommandLine::Get(),TEXT("WiraNoLibraryFX")))
    {
        StrikeFX=WiraFX::Pattern(TEXT("/Game/ParagonShinbi/FX/Particles/Abilities/Primary/FX/P_Mudang_Primary_Impact.P_Mudang_Primary_Impact"));
        if(EnemyKind==EK::MatRempit)PowerFX=WiraFX::Pattern(TEXT("/Game/ParagonFengMao/FX/Particles/Abilities/Ultimate/FX/P_FengMao_Ultimate_JumpDust.P_FengMao_Ultimate_JumpDust"));
        if(EnemyKind==EK::Scavenger)PowerFX=StrikeFX;
        if(EnemyKind==EK::CableThief)ChargeFX=WiraFX::Pattern(TEXT("/Game/ParagonRiktor/FX/Particles/Abilities/ShockingPunch/FX/P_Chains_ShockPunch_Activation.P_Chains_ShockPunch_Activation"));
        if(EnemyKind==EK::BossVIP)ChargeFX=WiraFX::Pattern(TEXT("/Game/ParagonSteel/FX/Particles/Steel/P_Steel_EmoteFX_ShieldSparks.P_Steel_EmoteFX_ShieldSparks"));
        if(EnemyKind==EK::CableThief)
            PowerFX=LoadObject<UParticleSystem>(nullptr,TEXT("/Game/ParagonRiktor/FX/Particles/Abilities/ShockingPunch/FX/P_Chains_ShockPunch_Impact_Burst.P_Chains_ShockPunch_Impact_Burst"));
        if(EnemyKind==EK::BossVIP)
        {
            PowerFX=LoadObject<UParticleSystem>(nullptr,TEXT("/Game/ParagonSteel/FX/Particles/Steel/Abilities/Bash/FX/P_ShieldBashImpact.P_ShieldBashImpact"));
            FailureFX=LoadObject<UParticleSystem>(nullptr,TEXT("/Game/ParagonKwang/FX/Particles/Abilities/LightStrike/FX/P_LightStrikeImpact.P_LightStrikeImpact"));
        }
    }
    if(EnemyKind!=EK::Training)
    {
        KeyLight=WiraFX::LocalKey(this,GetRootComponent(),193.f);
        // Keep this small direct light readable under the very dark city exposure.
        // The world, restoration lights and camera exposure remain untouched.
        if(KeyLight)KeyLight->SetInverseExposureBlend(.94f);
    }
    if(EnemyKind==EK::MatRempit)SetupRider();
    else
    {
        const TCHAR* Name=EnemyKind==EK::CableThief?TEXT("SK_Cable"):EnemyKind==EK::BossVIP?TEXT("SK_VIP"):
            EnemyKind==EK::Training?TEXT("SK_Hero"):TEXT("SK_Rover");
        if(auto* Body=WiraFX::Asset<USkeletalMesh>(Name))
        {
            GetMesh()->SetSkeletalMesh(Body);
            GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),FRotator(0,-90,0));
            GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
    }
    if(GetMesh()->GetSkeletalMeshAsset())
    {
        GetMesh()->SetAnimInstanceClass(UWiraPoseInstance::StaticClass());
        RiderGait=INDEX_NONE;UpdateGait();
        if(EnemyKind==EK::BossVIP)Dissolve=GetMesh()->CreateDynamicMaterialInstance(0);
    }
    auto* Root=GetRootComponent();
    if(EnemyKind==EK::MatRempit)
    {
        Bike=WiraFX::Part(this,Root,TEXT("SM_FinFrame"));
        Bike->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
        Front=WiraFX::Part(this,Bike,TEXT("SM_FinFront"));
        Rear=WiraFX::Part(this,Bike,TEXT("SM_FinRear"));
        Front->SetRelativeLocation(FVector(70.7,0,30));Rear->SetRelativeLocation(FVector(-69.2,0,32));
        for(int Side:{-1,1})
        {
            auto* Lamp=WiraFX::Part(this,Bike,TEXT("Plane"),TEXT("M_Vis_Bloom"));
            Lamp->SetRelativeLocationAndRotation(FVector(88,Side*10,79),FRotator(90,0,0));
            Lamp->SetRelativeScale3D(FVector(.31,.21,1));
            WiraFX::Style(Lamp,FLinearColor(3.2,7.2,13.5));
        }
        Bike->SetHiddenInGame(true,true);
    }
    const bool Electric=EnemyKind==EK::CableThief, Device=EnemyKind==EK::Scavenger;
    const FLinearColor Accent=Electric?FLinearColor(.55,.25,3.7):Device?FLinearColor(1.5,.1,3.3):
        EnemyKind==EK::BossVIP?FLinearColor(.2,1.6,2.9):FLinearColor(.15,.92,2.8);
    const FLinearColor Danger=Electric?FLinearColor(.85,.18,2.85):Device?FLinearColor(1.91,.13,2.72):FLinearColor(2.85,.13,.36);
    WarningStrip=WiraFX::Part(this,Root,TEXT("Plane"),TEXT("M_Vis_Lane"));
    AttackMarker->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
    AttackMarker->SetMaterial(0,Special.WarningSurface?Special.WarningSurface.Get():WiraFX::Asset<UMaterialInterface>(TEXT("M_Vis_Perimeter")));
    WiraFX::Style(WarningStrip,Danger,0);
    WiraFX::Style(AttackMarker,Danger,0);
    // A player looking at the thrower can have the entire landing circle below the viewport.
    // Reuse the short world-space rim indicators, with the device's own colour and radius.
    if(Electric || Device)
    {
        UMaterialInstanceDynamic* Shared=nullptr;
        for(int i=0;i<10;++i)
        {
            auto* Marker=WiraFX::Part(this,Root,TEXT("Plane"),TEXT("M_Vis_Pylon"));
            if(!Shared)Shared=WiraFX::Style(Marker,Accent,0);
            else Marker->SetMaterial(0,Shared);
            VoltageRim.Add(Marker);
        }
    }
    Shield=WiraFX::Part(this,Root,TEXT("Sphere"),TEXT("M_Vis_Barrier"));
    WiraFX::Style(Shield,Accent);
    Shield->SetRelativeScale3D(FVector(1.65,1.65,2.42));
    if(EnemyKind==EK::BossVIP)
    {
        PalmRelay=WiraFX::Part(this,Root,TEXT("Plane"),TEXT("M_Vis_Bloom"));
        Ripple=WiraFX::Part(this,Root,TEXT("Plane"),TEXT("M_Vis_Perimeter"));
        WiraFX::Style(Ripple,FLinearColor(.25,.8,1.55));
    }
    if(Device)
    {
        Disc=WiraFX::Part(this,Root,TEXT("Cylinder"),TEXT("M_Steel"));
        // One parent owns the entire prop, including its state indicators.
        Disc->SetRelativeScale3D(FVector(.244,.244,.054));
        auto* Recess=WiraFX::Part(this,Disc,TEXT("Cylinder"),TEXT("M_Carbon"));
        Recess->SetRelativeLocation(FVector(0,0,54));
        Recess->SetRelativeScale3D(FVector(.85,.85,.14));
        DeviceCore=WiraFX::Part(this,Disc,TEXT("Cylinder"),TEXT("M_Glow"));
        DeviceCore->SetRelativeLocation(FVector(0,0,62));
        DeviceCore->SetRelativeScale3D(FVector(.36,.36,.2));
        const int Parts=FParse::Param(FCommandLine::Get(),TEXT("WiraLowFX"))?3:6;
        for(int I=0;I<Parts;++I)
        {
            const float Angle=360.f*I/Parts;
            auto* Rail=WiraFX::Part(this,Disc,TEXT("Cylinder"),I%2?TEXT("M_Steel"):TEXT("M_Glow"));
            Rail->SetRelativeLocationAndRotation(FVector(33,0,65).RotateAngleAxis(Angle,FVector::UpVector),FRotator(0,Angle,0));
            Rail->SetRelativeScale3D(FVector(.146,.262,.135));
        }
        auto* Rim=WiraFX::Part(this,Disc,TEXT("Plane"),TEXT("M_Vis_Perimeter"));
        Rim->SetRelativeLocation(FVector(0,0,75));
        WiraFX::Style(Rim,Accent);
        Rim->SetHiddenInGame(false);
        // Its child must not outlive the visible device.
        Disc->SetHiddenInGame(true,true);
    }
    CoreGlow=WiraFX::Part(this,Root,TEXT("Plane"),TEXT("M_Vis_Bloom"));
    WiraFX::Style(CoreGlow,Accent);
    if(Bike || Device)
    {
        Wake=WiraFX::Part(this,Root,TEXT("Plane"),TEXT("M_Vis_Stream"));
        WiraFX::Style(Wake,Accent);
    }
    for(int i=0;i<2;++i)
    {
        auto* Ribbon=WiraFX::Part(this,Root,TEXT("Plane"),TEXT("M_Vis_Ion"));
        WiraFX::Style(Ribbon,Accent);
        Bolts.Add(Ribbon);
    }
    GetMesh()->RegisterOnBoneTransformsFinalizedDelegate(
        FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this,&AWiraEnemyCharacter::CheckFinalFist));
    SpecialReady=NowSec()+1.1f;
    UE_LOG(LogTemp,Display,TEXT("FIGHTER kind=%d body=%s hp=%.0f normal=%.0f special=%.0f"),int32(EnemyKind),*GetNameSafe(GetMesh()->GetSkeletalMeshAsset()),MaxHealth,AttackDamage,Special.Damage);
}
void AWiraEnemyCharacter::Face(FVector Position)
{
    FVector Dir=(Position-GetActorLocation()).GetSafeNormal2D();
    if(!Dir.IsNearlyZero())SetActorRotation(Dir.Rotation());
}
bool AWiraEnemyCharacter::Ground(FVector Point,FVector& Out,bool RequireNav)const
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(WiraFloor),false,this);Q.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));
    FHitResult H;
    if(!GetWorld()->LineTraceSingleByChannel(H,Point+FVector(0,0,12),Point-FVector(0,0,148),ECC_Pawn,Q) ||
       H.ImpactNormal.Z<.82 || H.bStartPenetrating)return false;
    Out=H.ImpactPoint+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2);
    if(FMath::Abs(Out.Z-Point.Z)>26)return false;
    if(RequireNav)
    {
        auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());FNavLocation NavPoint;
        if(!Nav || !Nav->ProjectPointToNavigation(H.ImpactPoint,NavPoint,FVector(36,36,42)) ||
            FVector::Dist2D(NavPoint.Location,H.ImpactPoint)>30 || FMath::Abs(NavPoint.Location.Z-H.ImpactPoint.Z)>30)return false;
    }
    return true;
}
bool AWiraEnemyCharacter::ClearRoute(FVector A,FVector B,float Width,bool RequireNav)const
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(WiraRouteSpace),false,this);Q.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this,0));
    const float Half=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if(GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Width,Half-3),Q))return false;
    const int Steps=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(A,B)/38.));
    FVector Floor;
    for(int i=0;i<=Steps;++i)
        if(!Ground(FMath::Lerp(A,B,double(i)/Steps),Floor,RequireNav))return false;
    return true;
}
void AWiraEnemyCharacter::SilenceMove()
{
    for(auto* Ref:{&EngineTone,&ChargeTone})
    {
        if(auto* Voice=Ref->Get())Voice->FadeOut(.085f,0);
        Ref->Reset();
    }
}
void AWiraEnemyCharacter::ClearAttack()
{
    SilenceMove();
    if(auto* AI=Cast<AAIController>(GetController()))AI->StopMovement();
    AttackMarker->SetHiddenInGame(true);WarningStrip->SetHiddenInGame(true);
    for(const auto& Marker:VoltageRim)Marker->SetHiddenInGame(true);
    if(Disc)Disc->SetHiddenInGame(true,true);
    if(CoreGlow)CoreGlow->SetHiddenInGame(true);
    if(Wake)Wake->SetHiddenInGame(true);
    ChargeLit=false;DiscLanded=false;
    if(Bike)Bike->SetHiddenInGame(true,true);
    GetMesh()->SetHiddenInGame(false);
    GetCharacterMovement()->StopMovementImmediately();
    PendingFist.Reset();PushLeft=0;Shifted=false;
}
void AWiraEnemyCharacter::Interrupt(ES Next,float Seconds)
{
    ClearAttack();State=Next;Entered=NowSec();RecoveryUntil=Entered+Seconds;
}
void AWiraEnemyCharacter::Recover()
{
    Interrupt(ES::Recovering,Move==EM::Strike?AttackInterval:Special.Recovery);
    if(EnemyKind==EK::Scavenger)RetreatAt=NowSec()+.55f;
    if(EnemyKind==EK::CableThief && Move==EM::Strike && SpecialReady>Entered)RecoveryUntil=FMath::Min(RecoveryUntil,FMath::Max(Entered+1,SpecialReady));
}
bool AWiraEnemyCharacter::ApplyStrike(float Amount,bool Electric,float Push,bool Live)
{
    auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(M && M->IsFinale() && (!M->FinaleArmed() || this!=M->FinaleTarget()))return false;
    if(!M || !M->IsGameplayActive() || M->IsPuzzleVisitActive() || Health<=0 || IsDefeated ||
        !FMath::IsFinite(Amount) || Amount<=0 || (bTrainingPassive && !M->TrainingReady()))return false;
    const float T=NowSec();
    LitAt=T;
    if(Shielded())
    {
        HitFlash=T;ShieldResponse=T;
        WiraFX::Play(this,Electric?TEXT("S_Surge"):TEXT("S_Punch"),Electric?.71f:1.67f,nullptr,.47f);
        if(!Electric)Flash(ChargeFX,GetActorLocation()+GetActorForwardVector()*54+FVector(0,0,28),.19f);
        if(!Electric){M->ShowFeedback(FText::FromString(TEXT("Shield active  /  Scan with R")),1);return false;}
        Flash(ChargeFX,GetActorLocation()+FVector(0,0,28),.27f);
        Flash(FailureFX,GetActorLocation(),.26f);
        OpenUntil=T+VulnerableSeconds;Interrupt(ES::Stunned,1.35f);
        M->ShowFeedback(FText::FromString(TEXT("Shield offline  /  Press 2 to switch")),1.5f);return true;
    }
    // Keep a single voice at the head of a combo. Every confirmed strike
    // still has its own contact, while knockdown owns the finishing beat.
    const bool StartReaction=T-Flinched>(EnemyKind==EK::BossVIP?1.4f:EnemyKind==EK::MatRempit?1.16f:.92f);
    LastSeenTime=T;Flinched=T;
    if(auto* Player=UGameplayStatics::GetPlayerPawn(this,0))
    {
        LastKnownPlayerLocation=Player->GetActorLocation();
        ImpactDirection=(GetActorLocation()-LastKnownPlayerLocation).GetSafeNormal2D();
        bHeavyReaction=Push>0 || Live;
        if(Electric)WiraMedia::Spatial(this,TEXT("sfx_stungun_zap"),.3f,1.09f);
    }
    Health=FMath::Max(EnemyKind==EK::BossVIP && !Live?1.f:0.f,Health-Amount);
    if(HitSound)WiraMedia::At(this,HitSound,GetActorLocation(),.48f);
    else if(StartReaction && Health>0)WiraMedia::Spatial(this,EnemyKind==EK::MatRempit?TEXT("vo_rempit_hit"):EnemyKind==EK::BossVIP?TEXT("vo_boss_hit"):
        EnemyKind==EK::CableThief?TEXT("vo_beggar_hit"):TEXT("vo_scavenger_hit"),.28f,FMath::FRandRange(.96f,1.04f));
    if(Health<=0)
    {
        if(EnemyKind!=EK::BossVIP)EnterDownedState();
        else
        {
            Flash(FailureFX,GetActorLocation(),.34f);
            Interrupt(ES::Collapse,3.3f); GetCharacterMovement()->DisableMovement();
            if(M->IsFinale())
                if(auto* Officer=Cast<AWiraCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn()))
                {
                    Officer->GetCharacterMovement()->StopMovementImmediately();
                    Officer->GetCharacterMovement()->DisableMovement();
                }
            GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
            WiraFX::Play(this,TEXT("S_Surge"),.68f);
        }
    }
    else if(EnemyKind==EK::BossVIP)AdvanceBossPhases();
    else if((T>=ResistUntil && Electric) || (Push>0 && (State!=ES::Stagger && State!=ES::Rushing)))
    {
        const float Length=Electric?StunSeconds:.46f;
        Interrupt(Electric?ES::Stunned:ES::Stagger,Length);
        if(Electric)ResistUntil=T+Length+ResistanceSeconds;
        if(Push>0)
        {
            PushDirection=(GetActorLocation()-LastKnownPlayerLocation).GetSafeNormal2D();
            PushLeft=FMath::Min(100.f,Push);
        }
    }
    M->OnHUDChanged.Broadcast();
    return true;
}
bool AWiraEnemyCharacter::ReceiveStrike(float Amount,bool Electric,float Push){return ApplyStrike(Amount,Electric,Push,false);}
bool AWiraEnemyCharacter::Lethal(float Amount,UWiraCombatComponent* Source)
{
    return EnemyKind==EK::BossVIP && Source && Source->LicensedFor(this) && Source->GetCurrentWeapon()==EWiraWeaponType::PulseRifle &&
        ApplyStrike(Amount,false,0,true);
}
bool AWiraEnemyCharacter::Disrupt()
{
    if(EnemyKind!=EK::CableThief || Health<=0 || NowSec()<ComboUntil || bPuzzleSuspended)return false;
    Interrupt(ES::Stunned,3);ComboUntil=NowSec()+18;SpecialReady=NowSec()+5;WiraFX::Play(this,TEXT("S_Surge"));return true;
}
void AWiraEnemyCharacter::DrawWarning(FVector A,FVector B,float Width)
{
    const FVector Drop(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-2);
    WarningStrip->SetHiddenInGame(false);
    WarningStrip->SetWorldLocationAndRotation((A+B)*.5-Drop,(B-A).GetSafeNormal2D().Rotation());
    WarningStrip->SetWorldScale3D(FVector(FVector::Dist2D(A,B),Width*2,3)*.01);
}
void AWiraEnemyCharacter::ShowBolt(FVector A,FVector B)
{
    for(int i=0;i<Bolts.Num();++i)
    {
        const FVector Lift(0,0,i?2.4:0);
        WiraFX::Ribbon(Bolts[i],A+Lift,B-Lift,i?7.f:15.f);
    }
    HitFlash=NowSec();
}
void AWiraEnemyCharacter::BeginMove(EM Action,AWiraCharacter* Player,float Time)
{
    ClearAttack(); ActiveEnd=-1;Move=Action;State=ES::Windup;Entered=NowSec();Delivered=false;
    Right=!Right;
    AttackTargetLocation=Player->GetActorLocation();Origin=GetActorLocation();
    Heading=(AttackTargetLocation-Origin).GetSafeNormal2D();
    Face(AttackTargetLocation);
    if(BossPhase==3)Time*=.86f;
    AttackAt=Entered+FMath::Max(.25f,Time);
    if(Action!=EM::Strike)SpecialReady=Entered+Special.Cooldown;
    if(Action==EM::Rush)
    {
        AttackAt+=.56f;
        WiraFX::Play(this,TEXT("S_Surge"));
    }
    else if(Action==EM::Voltage || Action==EM::Burst || Action==EM::Device)
    {
        if(Action==EM::Burst)AttackTargetLocation=Origin;
        const float Radius=Action==EM::Burst?260.f:Special.Radius;
        AttackMarker->SetWorldScale3D(FVector(Radius*.02,Radius*.02,.035));
        AttackMarker->SetWorldLocation(AttackTargetLocation-FVector(0,0,Player->GetSimpleCollisionHalfHeight()-2));
        AttackMarker->SetHiddenInGame(false);
        if(Action==EM::Voltage || Action==EM::Device)
        {
            for(int i=0;i<VoltageRim.Num();++i)
            {
                const auto Dir=FVector::ForwardVector.RotateAngleAxis(i*360.f/VoltageRim.Num(),FVector::UpVector);
                auto* Marker=VoltageRim[i].Get();
                Marker->SetWorldLocationAndRotation(AttackMarker->GetComponentLocation()+Dir*Radius+FVector(0,0,39),FRotator(90,Dir.Rotation().Yaw,0));
                Marker->SetWorldScale3D(FVector(.75,.24,1));
                Marker->SetHiddenInGame(false);
            }
        }
        if(Action==EM::Device)WiraFX::Play(this,TEXT("S_Surge"),1.64f,Special.ChargeSound,.26f);
        else ChargeTone=WiraFX::Play(this,TEXT("S_Arc"),Action==EM::Burst?.71f:.84f,Special.ChargeSound,.22f,true);
    }
    else
    {
        const float Dist=Action==EM::Palm?Special.Range:AttackRange;
        DrawWarning(Origin,Origin+Heading*Dist,Action==EM::Palm?Special.Radius:44.f);
        if(Action==EM::Palm)ChargeTone=WiraFX::Play(this,TEXT("S_Arc"),.65f,Special.ChargeSound,.32f,true);
        else WiraMedia::Spatial(this,TEXT("sfx_combat_swing_miss_01"),.38f,EnemyKind==EK::BossVIP?.65f:1.f);
    }
    OnAttackWarning(AttackAt-Entered);
    UE_LOG(LogTemp,Display,TEXT("COMBAT_TELL kind=%d move=%d seconds=%.2f"),int32(EnemyKind),int32(Action),AttackAt-Entered);
}
static bool WiraClearThrowPath(UWorld* World,AWiraEnemyCharacter* Owner,AWiraCharacter* Player,FVector Start,FVector End)
{
    FVector Last=Start;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(WiraThrow),false,Owner);Q.AddIgnoredActor(Player);
    for(int i=1;i<=12;++i)
    {
        const double T=i/12.;
        const FVector Next=FMath::Lerp(Start,End,T)+FVector(0,0,310*T*(1-T));
        if(World->SweepTestByChannel(Last,Next,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(4),Q))return false;
        Last=Next;
    }
    return true;
}
bool AWiraEnemyCharacter::BeginSignature(AWiraCharacter* Player,float Distance)
{
    if(EnemyKind==EK::Training || Distance<1)return false;
    if(EnemyKind==EK::BossVIP && BossPhase==3 && NextBurst && Distance<480)
    {
        NextBurst=false;BeginMove(EM::Burst,Player,2.05);return true;
    }
    if(Distance>Special.Range)return false;
    const FVector P=Player->GetActorLocation(),Here=GetActorLocation();
    FVector Target;
    if(EnemyKind==EK::MatRempit)
    {
        const FVector Dir=(P-Here).GetSafeNormal2D();
        for(float Angle:{0.f,25.f,-25.f,52.f,-52.f})
        {
            const FVector D=Dir.RotateAngleAxis(Angle,FVector::UpVector);
            const FVector A=P-D*FMath::Clamp(Distance+140,360.f,780.f);
            if(FVector::Dist2D(A,Here)>510 || !Ground(A,Target,true))continue;
            const FVector B=P+D*145;
            if(!ClearRoute(Here,Target,39,true) || !ClearRoute(Target-D*94,B+D*96,45,true))continue;
            Launch=Target;EndPoint=B;
            BeginMove(EM::Rush,Player,Special.Windup);Heading=D;return true;
        }
        SpecialReady=NowSec()+1;return false;
    }
    if(EnemyKind==EK::BossVIP)
    {
        BeginMove(EM::Palm,Player,Special.Windup);NextBurst=true;return true;
    }
    if(!Ground(P,Target,false))return false;
    if(EnemyKind==EK::CableThief){BeginMove(EM::Voltage,Player,Special.Windup);return true;}
    if(Distance<160)return false;
    ReleasedDisc=false;
    Launch=Here+FVector(0,0,52);
    EndPoint=Target-FVector(0,0,GetSimpleCollisionHalfHeight()-5);
    if(!WiraClearThrowPath(GetWorld(),this,Player,Launch,EndPoint)){SpecialReady=NowSec()+1;return false;}
    BeginMove(EM::Device,Player,FMath::Max(2.45f,Special.Windup));return true;
}
// A long frame may cover the entire strike window. The actor tick sees the
// previous pose, so recheck that same frame's authorized swing after evaluation.
void AWiraEnemyCharacter::CheckFinalFist()
{
    if(PendingFrame!=GFrameCounter || Delivered || !PendingFist.IsValid())return;
    auto* Victim=PendingFist.Get();
    PendingFist.Reset();
    if(State!=ES::Windup || Move!=EM::Strike || NowSec()<AttackAt || NowSec()>ActiveEnd ||
       bPuzzleSuspended || IsDefeated || Victim->GetHealth()<=0)return;
    const auto At=Victim->GetActorLocation(),Here=GetActorLocation();
    const double Along=FVector::DotProduct(At-Here,Heading);
    if(Along<=0 || Along>AttackRange || FVector::Dist(At,Here+Heading*Along)>44.f)return;
    const auto Fist=GetMesh()->GetSocketLocation(Right?TEXT("RightHand"):TEXT("LeftHand"));
    const float Gap=FVector::Dist2D(Fist,At);
    if(FParse::Param(FCommandLine::Get(),TEXT("WiraRouteTest")))
        UE_LOG(LogTemp,Display,TEXT("FEEL_FINAL_FIST gap=%.1f reach=%.1f"),Gap,Victim->GetSimpleCollisionRadius()+30);
    if(Gap>Victim->GetSimpleCollisionRadius()+30)return;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(WiraContactSight),true,this);
    Query.AddIgnoredActor(Victim);
    if(!GetWorld()->LineTraceTestByChannel(Here,At,ECC_Visibility,Query))TriggerHit(Victim);
}
void AWiraEnemyCharacter::TriggerHit(AWiraCharacter* P)
{
    if(Delivered || P->GetCombatComponent()->Protected())return;
    Delivered=true;
    const float Amount=Move==EM::Strike?AttackDamage:Special.Damage;
    const float Real=UGameplayStatics::ApplyDamage(P,Amount,GetController(),this,nullptr);
    if(Real<=0)return;
    if(P->GetHealth()>0 && Move==EM::Voltage)P->GetCombatComponent()->Shock();
    if(P->GetHealth()>0 && Move==EM::Device)
        GetWorld()->GetAuthGameMode<AWiraGameMode>()->ShowFeedback(FText::FromString(TEXT("ELECTRONIC INTERFERENCE  /  [R] Reacquire trail")),1.3f);
    // The release sound already played, even if the player dodged.
    if(Move==EM::Strike || Move==EM::Rush || Move==EM::Palm)
        WiraMedia::At(this,WiraFX::Asset<USoundWave>(TEXT("S_Punch")),P->GetActorLocation(),.52f,
            Move==EM::Rush?.63f:EnemyKind==EK::BossVIP?.74f:1.f);
    UE_LOG(LogTemp,Display,TEXT("COMBAT_IMPACT kind=%d move=%d applied=%.1f hp=%.1f"),int32(EnemyKind),int32(Move),Real,P->GetHealth());
}
void AWiraEnemyCharacter::BeginRetreat()
{
    RetreatAt=0;
    auto* AI=Cast<AAIController>(GetController());if(!AI)return;
    const FVector Here=GetActorLocation();
    FVector Goal;
    auto Choose=[&](const auto& List)
    {
        for(auto* Ref:List)
            if(IsValid(Ref) && FVector::Dist2D(Here,Ref->GetActorLocation())<950 &&
               Ground(Ref->GetActorLocation(),Goal,true) && AI->MoveToLocation(Goal,40,true,true,true,false,nullptr,false)==EPathFollowingRequestResult::RequestSuccessful)return true;
        return false;
    };
    TArray<AActor*> Choices;
    for(auto& C:RetreatPoints)Choices.Add(C.Get());
    for(auto& C:Cover)Choices.Add(C.Get());
    bool Found=bUseNavigation && Choose(Choices);
    const auto* Campaign=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    // No free-form retreat past the guardrails in Core Tower.
    if(!Found && Campaign && Campaign->CampaignStage()==3)return;
    if(!Found)
    {
        FVector Away=(Here-LastKnownPlayerLocation).GetSafeNormal2D();
        for(float Angle:{30.f,-45.f,80.f})
            if(Ground(Here+Away.RotateAngleAxis(Angle,FVector::UpVector)*300,Goal,bUseNavigation) && ClearRoute(Here,Goal,38,bUseNavigation))
            {Heading=(Goal-Here).GetSafeNormal2D();Found=!bUseNavigation || AI->MoveToLocation(Goal,35)!=EPathFollowingRequestResult::Failed;break;}
    }
    if(Found){State=ES::Retreat;Entered=NowSec();RecoveryUntil=Entered+1.38f;TracePoint=Here;LastTrail=Entered;}
}
bool AWiraEnemyCharacter::AdvanceAttack(AWiraCharacter* P,float DT,bool LOS)
{
    const float T=NowSec(),Age=PoseClock();
    const FVector Here=GetActorLocation(),At=P->GetActorLocation();
    if(EnemyKind==EK::Scavenger && State!=ES::Retreat && T-LastTrail>.94 && GetVelocity().Size2D()>30){TracePoint=Here;LastTrail=T;}
    if(State==ES::Retreat)
    {
        if(T<RecoveryUntil)
        {
            if(!bUseNavigation && FVector::Dist2D(Here,TracePoint)<259 && ClearRoute(Here,Here+Heading*44,38,false))
                AddMovementInput(Heading);
            return true;
        }
        Interrupt(ES::Hide,.62f);return true;
    }
    if(State==ES::Stagger && PushLeft>0)
    {
        // One frame may span several clearance probes. Keep every swept step
        // below the ground sampling interval and never spend more than PushLeft.
        float Travel=FMath::Min(PushLeft,DT*395);
        while(Travel>KINDA_SMALL_NUMBER)
        {
            const float Step=FMath::Min(Travel,24.f);
            const FVector Before=GetActorLocation();
            if(!ClearRoute(Before,Before+PushDirection*Step,GetSimpleCollisionRadius(),bUseNavigation))
            { PushLeft=0;break; }
            FHitResult Wall;
            AddActorWorldOffset(PushDirection*Step,true,&Wall);
            Travel-=Step;PushLeft=FMath::Max(0.f,PushLeft-Step);
            if(Wall.bBlockingHit){PushLeft=0;break;}
        }
    }
    if(State==ES::Recovering && RetreatAt>0 && T>=RetreatAt){BeginRetreat();return true;}
    if(State==ES::Stunned || State==ES::Stagger || State==ES::Recovering || State==ES::PhaseShift || State==ES::Hide)
        return T<RecoveryUntil;
    if(State==ES::Braking)
    {
        if(Age>.44f)Recover();
        return true;
    }
    if(State==ES::Rushing)
    {
        const double Alpha=FMath::Clamp(double(Age)/(RecoveryUntil-Entered),0.,1.);
        const double Ease=Alpha*Alpha*(3-2*Alpha);
        FVector Goal=FMath::Lerp(Launch,EndPoint,Ease);
        const FVector Nose=Heading*78;
        // Stop the front wheel at the player's capsule before the rider can overlap the view.
        const FVector PathNear=FMath::ClosestPointOnSegment(At,Here,Goal+Nose);
        const double Contact=P->GetSimpleCollisionRadius()+32.;
        if(LOS && FVector::Dist(At,PathNear)<Contact)
        {
            const double Along=FVector::DotProduct(At-Here,Heading);
            Goal=Here+Heading*FMath::Clamp(Along-122.,0.,FVector::Dist(Here,Goal));
        }
        if(auto* Voice=EngineTone.Get())Voice->SetPitchMultiplier(.92f+.58f*Alpha);
        if(!ClearRoute(Here,Goal+Nose,39,false))
        {
            SilenceMove();WiraFX::Play(this,TEXT("S_Skid"),.88f);
            State=ES::Braking;Entered=T;return true;
        }
        FHitResult Block;
        AddActorWorldOffset(Goal-Here,true,&Block);
        const FVector Actual=GetActorLocation();
        WheelAngle-=FVector::Distance(Actual,Here)*1.79;
        const FVector Closest=FMath::ClosestPointOnSegment(At,Here,Actual+Nose);
        if(LOS && FVector::Dist(At,Closest)<P->GetSimpleCollisionRadius()+32)TriggerHit(P);
        if(Delivered || Alpha>=1 || Block.bBlockingHit)
        {
            Flash(PowerFX,Actual-Heading*69-FVector(0,0,84),.43f);
            SilenceMove();
            State=ES::Braking;Entered=T;WiraFX::Play(this,TEXT("S_Skid"),Delivered?.94f:1.12f);ShowBolt(Actual-FVector(0,0,75),Actual-Heading*93-FVector(0,0,71));
        }
        return true;
    }
    if(State!=ES::Windup)return false;
    if(Move==EM::Rush)
    {
        if(!Shifted && Age>=.56f)
        {
            if(FVector::Dist2D(At,Launch)<160 || !ClearRoute(Here,Launch,39,true) || !ClearRoute(Launch-Heading*94,EndPoint+Heading*96,45,true))
            {Recover();return true;}
            FHitResult Block;AddActorWorldOffset(Launch-Here,true,&Block);
            if(Block.bBlockingHit){Recover();return true;}
            Shifted=true;SetActorRotation(Heading.Rotation());DrawWarning(Launch,EndPoint+Heading*78,P->GetSimpleCollisionRadius()+32);
            EngineTone=WiraFX::Play(this,TEXT("S_Rev"),.82f,Special.ChargeSound,.48f,true);
            Flash(PowerFX,Launch-FVector(0,0,81),.16f);
            AttackAt=T+Special.Windup;
        }
        if(T>=AttackAt && Shifted)
        {
            State=ES::Rushing;Entered=T;RecoveryUntil=T+FMath::Max(.58,FVector::Dist2D(Here,EndPoint)/990.);
            SilenceMove();
            EngineTone=WiraFX::Play(this,TEXT("S_Rev"),.92f,nullptr,.66f,true);
            Flash(PowerFX,Launch-Heading*65-FVector(0,0,84),.28f);
            WarningStrip->SetHiddenInGame(true);
        }
        return true;
    }
    if(Move==EM::Device && Age<=.43f && Disc)
    {
        Disc->SetHiddenInGame(false,true);
        Disc->SetWorldLocationAndRotation(GetMesh()->GetSocketLocation(TEXT("RightHand"))+GetActorForwardVector()*6,GetActorRotation());
    }
    if(Move==EM::Device && Age>.43f && Disc)
    {
        // Seed the visible arc from the actual release wrist. Preserve the target and warning time.
        if(!ReleasedDisc)
        {
            ReleasedDisc=true;
            WiraMedia::Spatial(this,TEXT("sfx_combat_swing_miss_02"),.31f,1.29f);
            const FVector Wrist=GetMesh()->GetSocketLocation(TEXT("RightHand"));
            if(GetMesh()->DoesSocketExist(TEXT("RightHand")) && WiraClearThrowPath(GetWorld(),this,P,Wrist,EndPoint))Launch=Wrist;
        }
        const float U=FMath::Clamp((Age-.43f)/.52f,0.f,1.f);
        Disc->SetHiddenInGame(false,true);Disc->SetWorldLocation(FMath::Lerp(Launch,EndPoint,U)+FVector(0,0,310*U*(1-U)));
        if(U>=1 && !DiscLanded)
        {
            DiscLanded=true;
            WiraMedia::At(this,WiraFX::Asset<USoundWave>(TEXT("S_Punch")),EndPoint,.31f,1.52f);
            ChargeTone=WiraMedia::At(this,WiraFX::Asset<USoundWave>(TEXT("S_Arc")),EndPoint,.12f,1.15f);
        }
        Disc->SetWorldRotation(FRotator(0,FMath::Min(Age,.95f)*680,0));
    }
    if(T<AttackAt)return true;
    if(ActiveEnd<Entered)
    {
        ActiveEnd=T+ContactSeconds;
        if(Move!=EM::Strike && Move!=EM::Device)LitAt=T;
        if(Move==EM::Device)Flash(PowerFX,EndPoint+FVector(0,0,16),.54f);
        if(Move==EM::Burst)Flash(FailureFX,Origin-FVector(0,0,55),.41f);
        if(Move==EM::Palm || Move==EM::Burst || EnemyKind==EK::CableThief)
            Flash(PowerFX,GetMesh()->GetSocketLocation(TEXT("RightHand")),Move==EM::Palm?.32f:.38f);
        if(Move==EM::Voltage || Move==EM::Burst || Move==EM::Device || Move==EM::Palm || EnemyKind==EK::CableThief)
        {
            if(Move!=EM::Device && Move!=EM::Burst)
                ShowBolt(GetMesh()->GetSocketLocation(TEXT("RightHand")),AttackTargetLocation+FVector(0,0,24));
            if(auto* Voice=ChargeTone.Get())Voice->FadeOut(.12f,0);
            ChargeTone.Reset();
            WiraMedia::At(this,WiraFX::Asset<USoundWave>(Move==EM::Palm?TEXT("S_Blast"):TEXT("S_Surge")),
                Move==EM::Device?EndPoint:GetActorLocation(),Move==EM::Strike?.31f:.56f,
                Move==EM::Device?1.33f:EnemyKind==EK::BossVIP?.63f:Move==EM::Strike?1.42f:.94f);
        }
    }
    const bool Zone=Move==EM::Device || Move==EM::Voltage || Move==EM::Burst;
    bool Hit=false;
    if(Zone)
    {
        const float Radius=Move==EM::Burst?260:Special.Radius;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(WiraRadius),true,this);Q.AddIgnoredActor(P);
        Hit=FVector::Dist2D(At,AttackTargetLocation)<=Radius && FMath::Abs(At.Z-AttackTargetLocation.Z)<150 &&
            !GetWorld()->LineTraceTestByChannel(AttackTargetLocation,At,ECC_Visibility,Q);
    }
    else
    {
        const float Range=Move==EM::Palm?Special.Range:AttackRange;
        const float Radius=Move==EM::Palm?Special.Radius:44.f;
        const double Along=FVector::DotProduct(At-Here,Heading);
        Hit=Along>0 && Along<=Range && FVector::Dist(At,Here+Heading*Along)<=Radius;
    }
    if(T<=ActiveEnd && Hit && (LOS || Move==EM::Device))
    {
        if(Move==EM::Strike && EnemyKind!=EK::CableThief)
        {
            const FVector Fist=GetMesh()->GetSocketLocation(Right?TEXT("RightHand"):TEXT("LeftHand"));
            const float Gap=FVector::Dist2D(Fist,At);
            if(FParse::Param(FCommandLine::Get(),TEXT("WiraRouteTest")))
                UE_LOG(LogTemp,Display,TEXT("WIRA_CONTACT kind=%d hand=%s gap=%.1f reach=%.1f"),int32(EnemyKind),Right?TEXT("R"):TEXT("L"),Gap,P->GetSimpleCollisionRadius()+30);
            if(Gap<=P->GetSimpleCollisionRadius()+30)TriggerHit(P);
            else if(!Delivered){PendingFist=P;PendingFrame=GFrameCounter;}
        }
        else TriggerHit(P);
    }
    if(T>=ActiveEnd)Recover();
    return true;
}
void AWiraEnemyCharacter::SetCombatLight(bool Visible,float Phase)
{
    if(!KeyLight)return;
    const auto* Eye=Visible?UGameplayStatics::GetPlayerCameraManager(this,0):nullptr;
    const float T=NowSec();
    const bool Active=Eye && !IsHidden() && !IsDefeated && (!IsDowned() || PoseClock()<1.5f) &&
        (State!=ES::Collapse || PoseClock()<2.55f) && FVector::DistSquared(Eye->GetCameraLocation(),GetActorLocation())<FMath::Square(1450.);
    if(KeyLight->IsVisible()!=Active)KeyLight->SetVisibility(Active);
    if(!Active)return;
    const bool Power=Move==EM::Voltage || Move==EM::Palm || Move==EM::Burst;
    const float Ramp=Power?Phase*Phase:0.f;
    const float FlashFactor=FMath::Clamp(1-(T-LitAt)/.18f,0.f,1.f);
    const bool Cable=EnemyKind==EK::CableThief, VIP=EnemyKind==EK::BossVIP;
    const auto Base=Cable?FLinearColor(.54,.71,1):VIP?FLinearColor(.58,.85,1):
        EnemyKind==EK::Scavenger?FLinearColor(.93,.56,1):FLinearColor(.82,.91,1);
    const auto Hue=FMath::Lerp(Base,Cable?FLinearColor(.54,.36,1):FLinearColor(.15,.74,1),Ramp);
    KeyLight->SetLightColor(FMath::Lerp(Hue,FLinearColor(1,.85,.65),FlashFactor*.46f));
    const FVector EyeDir=(Eye->GetCameraLocation()-GetActorLocation()).GetSafeNormal2D();
    const FVector Fill=GetActorLocation()+EyeDir*62+FVector::CrossProduct(FVector::UpVector,EyeDir)*(VIP?-41:43)+FVector(0,0,IsDowned()?6:66);
    const FVector Hand=GetMesh()->GetSocketLocation(TEXT("RightHand"))+EyeDir*33+FVector(0,0,27);
    KeyLight->SetWorldLocation(FMath::Lerp(Fill,Hand,Ramp*.72f));
    const float PowerScale=FParse::Param(FCommandLine::Get(),TEXT("WiraLowFX"))?.78f:1.f;
    KeyLight->SetIntensity(PowerScale*((Cable?5.1f:IsRiding()?6.5f:3.6f)+Ramp*6.f+FlashFactor*3.4f));
}
void AWiraEnemyCharacter::AnimateFighter()
{
    const float T=NowSec(),Age=PoseClock();
    if(State==ES::Knockdown && T>=RecoveryUntil){State=ES::Downed;Entered=T;}
    if(State==ES::Arrested && Age>.86f){SetActorHiddenInGame(true);SetActorTickEnabled(false);return;}
    if(State==ES::Collapse)
    {
        if(Dissolve)Dissolve->SetScalarParameterValue(TEXT("Fade"),FMath::Lerp(-.5f,1.f,FMath::Clamp(Age-2.2f,0.f,1.f)));
        if(T>=RecoveryUntil && !Resolved)
        {
            Resolved=true;IsDefeated=true;
            SetActorEnableCollision(false);SetActorHiddenInGame(true);
            UE_LOG(LogTemp,Display,TEXT("WIRA_VIP_RESOLVED after=%.2f"),Age);
            OnBossResolved.Broadcast();
            if(auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>())M->ResolveBoss(this);
            SetLifeSpan(.15f);return;
        }
    }
    if(T-HitFlash>.18f)for(auto& Ray:Bolts)if(!Ray->bHiddenInGame)Ray->SetHiddenInGame(true);
    const bool Shift=State==ES::Windup && Move==EM::Rush && !Shifted;
    const bool Charge=State==ES::Windup && (Move==EM::Voltage || Move==EM::Burst || Move==EM::Palm);
    if(Shift)
    {
        GetMesh()->SetHiddenInGame(Age>.36f);
        if(Age>.29f && !ChargeLit)
        {
            ChargeLit=true;
            Flash(PowerFX,GetActorLocation()-FVector(0,0,79),.17f);
        }
        WiraFX::Style(Shield,FLinearColor(.15,.74,1.75)*(.55f+1.4f*FMath::Sin(PI*FMath::Clamp(Age/.56f,0.f,1.f))));
    }
    else if(IsRiding())GetMesh()->SetHiddenInGame(false);
    if(Bike)
    {
        const bool Riding=IsRiding();
        if(Bike->bHiddenInGame==Riding)Bike->SetHiddenInGame(!Riding,true);
        if(Riding)
        {
            Front->SetRelativeRotation(FRotator(WheelAngle*32.f/30.f,0,0));Rear->SetRelativeRotation(FRotator(WheelAngle,0,0));
            if(State==ES::Windup)if(auto* Voice=EngineTone.Get())
                Voice->SetPitchMultiplier(.8f+.24f*FMath::Clamp(1.f-(AttackAt-T)/FMath::Max(.01f,Special.Windup),0.f,1.f));
        }
    }
    // Never paint an intact shield over the vulnerability window or phase three.
    const bool Field=EnemyKind==EK::BossVIP?Shielded():(Shift || State==ES::Stunned || State==ES::PhaseShift);
    if(Field && Shield->bHiddenInGame && EnemyKind==EK::BossVIP)
    {
        Flash(ChargeFX,GetActorLocation(),.25f);
        if(State!=ES::PhaseShift)WiraFX::Play(this,TEXT("S_Surge"),1.19f,nullptr,.36f);
    }
    Shield->SetHiddenInGame(!Field);
    const bool Wind=State==ES::Windup;
    const float Progress=Wind && Move==EM::Rush && Shifted?1.f-(AttackAt-T)/FMath::Max(.01f,Special.Windup):
        Age/FMath::Max(.01f,AttackAt-Entered);
    const float Phase=Wind?FMath::Clamp(Progress,0.f,1.f):0;
    if(auto* Tone=ChargeTone.Get())
    {
        Tone->SetPitchMultiplier((Move==EM::Device?1.06f:Move==EM::Voltage?.84f:.65f)+Phase*.28f);
        Tone->SetVolumeMultiplier((Move==EM::Device?.07f:.22f)+.29f*Phase);
    }
    SetCombatLight(bInSight,Phase);
    if(PalmRelay && Ripple)
    {
        const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
        const bool Failing=BossPhase==3 && Health>0;
        const bool Arm=bInSight && Camera && (Health>0 || Age<1.8f);
        PalmRelay->SetHiddenInGame(!Arm);
        const float Pulse=FMath::Clamp(1-(T-ShieldResponse)/.25f,0.f,1.f);
        if(Field)WiraFX::Style(Shield,FLinearColor(.15f+Pulse*.65f,.84f+Pulse,1.94f+Pulse));
        Ripple->SetHiddenInGame(!Arm || Pulse<=0);
        if(Arm)
        {
            const auto ToEye=(Camera->GetCameraLocation()-GetActorLocation()).GetSafeNormal();
            const auto FaceEye=FRotationMatrix::MakeFromZ(ToEye).Rotator();
            const auto Wrist=GetMesh()->GetSocketLocation(TEXT("RightHand"));
            const auto Forearm=GetMesh()->GetSocketLocation(TEXT("RightForeArm"));
            const auto Link=FMath::Lerp(Forearm,Wrist,.64)+ToEye*8;
            PalmRelay->SetWorldLocationAndRotation(Link,FaceEye);
            PalmRelay->SetWorldScale3D(FVector(.2f+.22f*Phase+.035f*FMath::Sin(T*9)));
            WiraFX::Style(PalmRelay,Failing?FLinearColor(2,.44,.12):FLinearColor(.12,1.05,2.8));
            if(Pulse>0)
            {
                Ripple->SetWorldLocationAndRotation(GetActorLocation()+ToEye*82,FaceEye);
                Ripple->SetWorldScale3D(FVector(.21f+.78f*(1-Pulse)));
                WiraFX::Style(Ripple,FLinearColor(.48,1.5,2.8)*Pulse,1-Pulse);
            }
            if(Failing && T-LastFault>2.8f && !Wind && !FParse::Param(FCommandLine::Get(),TEXT("WiraLowFX")))
            {
                LastFault=T;Flash(ChargeFX,Link,.14f);
                WiraFX::Play(this,TEXT("S_Surge"),1.52f,nullptr,.17f);
            }
        }
        if(State==ES::Collapse && Age>.9f && !bCollapseBeat)
        {
            bCollapseBeat=true;
            Flash(ChargeFX,GetMesh()->GetSocketLocation(TEXT("RightHand")),.16f);
            WiraFX::Play(this,TEXT("S_Blast"),.52f,nullptr,.37f);
        }
    }
    if(Wind)
    {
        auto Advance=[Phase](UStaticMeshComponent* Part)
        {
            if(auto* Mat=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
                Mat->SetScalarParameterValue(TEXT("Advance"),FMath::SmoothStep(0.f,1.f,Phase));
        };
        Advance(AttackMarker);Advance(WarningStrip);
        if(VoltageRim.Num())Advance(VoltageRim[0]);
    }
    const bool Device=Wind && Move==EM::Device && Disc;
    if(Device && DeviceCore)DeviceCore->SetRelativeScale3D(FVector(.36,.36,.13+.18*Phase));
    const bool Glow=(Charge || Device) && (T<AttackAt || Device);
    CoreGlow->SetHiddenInGame(!Glow);
    if(Glow)
    {
        const FVector Point=Device?Disc->GetComponentLocation()+FVector(0,0,4):GetMesh()->GetSocketLocation(TEXT("RightHand"));
        const auto* PC=UGameplayStatics::GetPlayerCameraManager(this,0);
        CoreGlow->SetWorldLocationAndRotation(Point,FRotationMatrix::MakeFromZ(PC?PC->GetCameraLocation()-Point:FVector::UpVector).Rotator());
        const float Decay=Device && T>=AttackAt?FMath::Clamp(1-(T-AttackAt)/FMath::Max(ContactSeconds,.01f),0.f,1.f):1.f;
        CoreGlow->SetWorldScale3D(FVector((Device?.13f+.29f*Phase:.24f+.38f*Phase)*Decay));
        if(!ChargeLit && Phase>.49f)
        {
            ChargeLit=true;
            Flash(ChargeFX,Point,.21f);
        }
    }
    if(Wake)
    {
        const bool Riding=State==ES::Rushing, Escape=State==ES::Retreat && Age<.38f;
        Wake->SetHiddenInGame(!Riding && !Escape);
        if(Riding || Escape)
        {
            const FVector D=Riding?Heading:GetVelocity().GetSafeNormal2D();
            const FVector Tail=GetActorLocation()-D*(Riding?76:16)-FVector(0,0,Riding?63:4);
            WiraFX::Ribbon(Wake,Tail-D*(Riding?137:70),Tail,Riding?42:62);
        }
    }
    if((Charge && T<AttackAt) || Shift || State==ES::Stunned || (State==ES::Collapse && Age<1.35f))
    {
        const FVector Hand=GetMesh()->GetSocketLocation(TEXT("RightHand"));
        ShowBolt(Hand,Hand+GetActorRightVector()*(Charge?18+Age*19:27)+FVector(0,0,32));
        if(Charge && EnemyKind==EK::CableThief && Phase>.56f && Bolts.Num()>1)
            WiraFX::Ribbon(Bolts[1],Hand,GetMesh()->GetSocketLocation(TEXT("LeftHand")),7.f+6.f*Phase);
    }
}
