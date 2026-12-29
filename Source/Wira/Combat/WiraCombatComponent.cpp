#include "Combat/WiraCombatComponent.h"
#include "Combat/WiraEffects.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AI/WiraEnemyCharacter.h"
#include "Characters/WiraCharacter.h"
#include "Characters/WiraVRCharacter.h"
#include "Camera/CameraComponent.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraMedia.h"
#include "Game/WiraMissionSetup.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "Kismet/GameplayStatics.h"
UWiraCombatComponent::UWiraCombatComponent() { PrimaryComponentTick.bCanEverTick=true; }
bool UWiraCombatComponent::CanAct() const
{
    auto* P=Cast<AWiraCharacter>(GetOwner());
    auto* M=GetWorld()?Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()):nullptr;
    return !Locked() && P && P->GetHealth()>0 && M && M->IsGameplayActive() && !M->IsPuzzleVisitActive();
}
bool UWiraCombatComponent::LegacyEnabled() const
{ auto* M=GetWorld()?Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()):nullptr; return M && M->GetSetup() && M->GetSetup()->bEnableLegacyAbilities; }
void UWiraCombatComponent::SwitchWeapon()
{ if (Authorized()) SetWeapon(CurrentWeapon==EWiraWeaponType::StunGun?EWiraWeaponType::PulseRifle:EWiraWeaponType::StunGun); }
void UWiraCombatComponent::ResetForVIP()
{
    CurrentWeapon=Pending=EWiraWeaponType::StunGun;
    LicensedBoss.Reset();
    NextFireTime=Grace=Decay=Swap=Elapsed=Duration=Ready=Flinch=ShockLeft=LightLeft=0;
    Aiming=false;Action=-1;HitAt=-1;QueuedPunch=-1;Stacks=0;
    if(Beam)Beam->SetHiddenInGame(true);
    if(Flash)Flash->SetHiddenInGame(true);
}
bool UWiraCombatComponent::Authorized() const
{
    auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(Mode && Mode->IsFinale())return !Mode->CampaignWon() && LicensedBoss.IsValid() &&
        LicensedBoss.Get()==Mode->FinaleTarget() && LicensedBoss->Health>0;
    return Mode && Mode->CampaignStage()<0 && Mode->GetSetup() && Mode->GetSetup()->bBossMission && (Mode->GetSetup()->CollectionStage<0 || Mode->GetSetup()->CollectionStage==4) && !Mode->GetSetup()->bTutorial &&
        LicensedBoss.IsValid() && !LicensedBoss->IsDefeated && LicensedBoss->Health>0;
}
bool UWiraCombatComponent::ClaimRifle(AWiraEnemyCharacter* Boss)
{
    if(!CanAct() || Swap>0 || HitAt>=0 || !IsValid(Boss) || Boss->GetWorld()!=GetWorld() || Boss->EnemyKind!=EWiraEnemyKind::BossVIP)return false;
    LicensedBoss=Boss;
    if(!Authorized()){LicensedBoss.Reset();return false;}
    if(auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>())M->ActivateVIP(Boss);
    SetWeapon(EWiraWeaponType::PulseRifle);
    return true;
}
void UWiraCombatComponent::SetWeapon(EWiraWeaponType Weapon)
{
    if(!CanAct() || HitAt>=0 || Swap>0)return;
    auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(Weapon==EWiraWeaponType::PulseRifle && !Authorized())
    { M->ShowFeedback(FText::FromString(TEXT("Locked  /  Final encounter authorization required")),1);return; }
    if(CurrentWeapon==Weapon)return;
    Pending=Weapon;Swap=.32f;Aiming=false;QueuedPunch=-1;
    WiraMedia::Play(this,TEXT("sfx_stungun_equip"));
    M->ShowFeedback(FText::FromString(Weapon==EWiraWeaponType::Unarmed?TEXT("Guard  /  LMB left   RMB right   F kick"):
        Weapon==EWiraWeaponType::StunGun?TEXT("Stun Gun  /  LMB fire   RMB aim"):TEXT("Authorized  /  VIP only")),1.3f);
}
void UWiraCombatComponent::Secondary()
{
    if(!CanAct() || Swap>0)return;
    if(CurrentWeapon==EWiraWeaponType::Unarmed)RightPunch();else Aiming=true;
}
void UWiraCombatComponent::KickOrEMP(){if(LegacyEnabled())UseEMP();else RightKick();}
void UWiraCombatComponent::Cuff(){QueuedPunch=-1;Action=5;Elapsed=0;Duration=.68f;HitAt=-1;Aiming=false;}
void UWiraCombatComponent::OnHurt(float Damage,AActor* From)
{
    Flinch=.32f;OnImpact.Broadcast(Damage,From?(From->GetActorLocation()-GetOwner()->GetActorLocation()).GetSafeNormal():FVector::ZeroVector);
}
void UWiraCombatComponent::Shock()
{
    if(!CanAct() || Protected())return;
    ++Stacks;Decay=VoltageDecay;
    if(Stacks>=3)WiraFX::Play(GetOwner(),TEXT("S_Arc"),.72f,nullptr,.25f);
    ShockLeft=FMath::Max(.1f,Stacks>=3?OverloadSeconds:ShockSeconds);
    Grace=ShockLeft+.8f;
    ShockFrame=GFrameCounter;
    Aiming=false;Action=-1;HitAt=-1;QueuedPunch=-1;
    CastChecked<ACharacter>(GetOwner())->GetCharacterMovement()->StopMovementImmediately();
    GetWorld()->GetAuthGameMode<AWiraGameMode>()->ShowFeedback(FText::FromString(Stacks==3?TEXT("OVERLOAD   /   Systems restarting"):
        Stacks==2?TEXT("Voltage 2/3   /   Dodge the next charge!"):TEXT("Voltage 1/3   /   Leave the marked zone")),ShockLeft+.6f);
    OnVoltage.Broadcast(Stacks,ShockLeft);
}
void UWiraCombatComponent::TickComponent(float DT,ELevelTick Type,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(DT,Type,Fn);
    auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(!M || !M->IsGameplayActive() || M->IsPuzzleVisitActive())
    {
        HitAt=-1;Action=-1;Aiming=false;Swap=0;QueuedPunch=-1;
        if(Beam)Beam->SetHiddenInGame(true);
        if(Flash)Flash->SetHiddenInGame(true);
        return;
    }
    const auto BeforeSwap=CurrentWeapon;
    if(CurrentWeapon==EWiraWeaponType::PulseRifle && !Authorized())CurrentWeapon=EWiraWeaponType::StunGun;
    if(Swap>0 && (Swap-=DT)<=.16f)CurrentWeapon=Pending==EWiraWeaponType::PulseRifle && !Authorized()?EWiraWeaponType::StunGun:Pending;
    if(BeforeSwap!=CurrentWeapon)M->OnHUDChanged.Broadcast();
    if((LightLeft-=DT)<=0){if(Beam)Beam->SetHiddenInGame(true);if(Flash)Flash->SetHiddenInGame(true);}
    // An AI tick before the component must not spend the preceding long frame
    // on a shock that was only just applied. Preserve the existing pause gates.
    const float VoltageDT=ShockFrame==GFrameCounter?0.f:DT;
    Flinch=FMath::Max(0.f,Flinch-DT); Grace=FMath::Max(0.f,Grace-VoltageDT);
    if(ShockLeft>0 && (ShockLeft-=VoltageDT)<=0)
    {
        if(Stacks>=3)Stacks=0;
        OnVoltage.Broadcast(Stacks,0);
    }
    if(Stacks>0 && (Decay-=VoltageDT)<=0 && !Locked()){--Stacks;Decay=VoltageDecay;OnVoltage.Broadcast(Stacks,0);}
    if(Action<0)return;
    Elapsed+=DT;
    if(HitAt>=0 && Elapsed>=HitAt){HitAt=-1;if(CanAct())Contact();}
    if(Elapsed>=Duration)
    {
        if(QueuedPunch>=0 && IsOnCooldown(Ready))return;
        Action=-1;
        const int8 Buffered=QueuedPunch;
        QueuedPunch=-1;
        if(Buffered>=0 && CurrentWeapon==EWiraWeaponType::Unarmed)Melee(Buffered==0,false);
    }
}
bool UWiraCombatComponent::GetCameraView(FVector& Location,FRotator& Rotation) const
{
    if (!GetOwner()) return false;
    if (const auto* Player=Cast<AWiraCharacter>(GetOwner()))
    {
        if (const auto* AimCamera=Player->GetGameplayCamera())
        {
            Location=AimCamera->GetComponentLocation(); Rotation=AimCamera->GetComponentRotation(); return true;
        }
    }
    if (auto* Camera=GetOwner()->FindComponentByClass<UCameraComponent>()) { Location=Camera->GetComponentLocation(); Rotation=Camera->GetComponentRotation(); return true; }
    GetOwner()->GetActorEyesViewPoint(Location,Rotation); return true;
}
bool UWiraCombatComponent::IsOnCooldown(float NextTime) const { return !GetWorld() || GetWorld()->GetTimeSeconds()<NextTime; }
void UWiraCombatComponent::FireWeapon()
{
    if(CurrentWeapon==EWiraWeaponType::Unarmed){LeftPunch();return;}
    FVector L;FRotator R;if(GetCameraView(L,R))FireFrom(L,R);
}
void UWiraCombatComponent::FireFrom(FVector Origin,FRotator Direction)
{
    if(!CanAct() || IsOnCooldown(Ready) || Swap>0 || CurrentWeapon==EWiraWeaponType::Unarmed)return;
    const bool Live=CurrentWeapon==EWiraWeaponType::PulseRifle;
    if(Live && !Authorized())return;
    const float Now=GetWorld()->GetTimeSeconds();
    if(IsOnCooldown(NextFireTime))return;
    Ready=Now+.2f;
    NextFireTime=Now+FMath::Max(.1f,Live?FireCooldown:StunInterval);
    Action=4;Elapsed=0;Duration=.24f;
    auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    M->RecordAction(EWiraAction::Fire);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WiraGun),true,GetOwner()); FHitResult Hit;
    const FVector End=Origin+Direction.Vector()*WeaponRange;
    const bool Blocked=GetWorld()->LineTraceSingleByChannel(Hit,Origin,End,ECC_Visibility,Params);
    auto* Enemy=Cast<AWiraEnemyCharacter>(Hit.GetActor());
    const bool ShieldContact=Enemy && Enemy->Shielded();
    const bool Connected=Enemy && (Live?Enemy==LicensedBoss.Get() && Enemy->Lethal(PulseRifleDamage,this):
        Enemy->ReceiveStrike(StunGunDamage,true,0));
    if(Live)WiraFX::Play(GetOwner(),TEXT("S_Blast"),FMath::FRandRange(.94f,1.01f),nullptr,.68f);
    else if(ShotSound)WiraMedia::At(GetOwner(),ShotSound,Origin,.65f,FMath::FRandRange(.98f,1.04f));
    if(!Beam)Beam=WiraFX::Part(GetOwner(),GetOwner()->GetRootComponent(),TEXT("Plane"),TEXT("M_Vis_Ion"));
    WiraFX::Style(Beam,FLinearColor(.16,1.27,3.2),Live?0.f:1.f);
    FVector Muzzle=Origin+Direction.RotateVector(Live?FVector(68,Aiming?4:17,Aiming?-13:-17):FVector(55,Aiming?4:15,-11));
    const bool Tracked=GetOwner()->IsA<AWiraVRCharacter>();
    if(Tracked)Muzzle=Origin;
    if(Live)
    {
        TInlineComponentArray<UStaticMeshComponent*> Parts;
        GetOwner()->GetComponents(Parts);
        for(auto* Part:Parts)
            if(!Tracked && Part->ComponentHasTag(TEXT("WiraBullpup")) && Part->DoesSocketExist(TEXT("Muzzle")))
            { Muzzle=Part->GetSocketLocation(TEXT("Muzzle"));break; }
        if(Connected)WiraMedia::At(Enemy,WiraFX::Asset<USoundWave>(TEXT("S_Punch")),Hit.ImpactPoint,.46f,1.37f);
    }
    WiraFX::Ribbon(Beam,Muzzle,Blocked?Hit.ImpactPoint:End,Live?4.f:12.f);
    if(!Flash)Flash=WiraFX::Part(GetOwner(),GetOwner()->GetRootComponent(),TEXT("Plane"),TEXT("M_Vis_Bloom"));
    WiraFX::Style(Flash,Live?FLinearColor(3,1.38,.43):FLinearColor(.23,1.7,3.3));
    Flash->SetWorldLocationAndRotation(Muzzle,FRotationMatrix::MakeFromZ(Tracked?-Direction.Vector():Origin-Muzzle).Rotator());
    Flash->SetWorldScale3D(FVector(Live?.24:.15));Flash->SetHiddenInGame(false);LightLeft=.075f;
    if(Connected && !ShieldContact)
    {
        if(Live)
        {
            Enemy->ShowMeleeContact(Hit.ImpactPoint,0,true);
        }
        else
        {
            auto* Contact=WiraFX::Pattern(TEXT("/Game/ParagonKwang/FX/Particles/Abilities/Sword/FX/P_Kwang_Sword_Bolts.P_Kwang_Sword_Bolts"));
            WiraFX::Burst(GetOwner(),Contact,Hit.ImpactPoint+Hit.ImpactNormal*3,.24f,.38f);
        }
    }
    if(auto* P=Cast<AWiraCharacter>(GetOwner()))P->PlayActionFeedback(4,Connected,ShieldContact);
    OnAttackFeedback(Connected,false);
    if(auto* VR=Cast<AWiraVRCharacter>(GetOwner()))VR->PulseHand(false,Connected?.65f:.2f);
}
bool UWiraCombatComponent::SweepAttack(FVector Start,FVector End,float Radius,float Damage,bool Kick)
{
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WiraMelee),true,GetOwner()); FHitResult Hit;
    // Single blocking hit means walls stop melee before targets behind them.
    if (!GetWorld()->SweepSingleByChannel(Hit,Start,End,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(Radius),Params)) return false;
    auto* Enemy=Cast<AWiraEnemyCharacter>(Hit.GetActor());
    if (!Enemy || Enemy->IsDowned() || Enemy->IsDefeated) return false;
    if(GetWorld()->LineTraceTestByChannel(GetOwner()->GetActorLocation(),Start,ECC_Visibility,Params))return false;
    const bool Applied=Enemy->ReceiveStrike(Damage,false,Kick?KickTravel:0);
    if(Applied)
    {
        Enemy->ShowMeleeContact(Hit.ImpactPoint,Kick?0:Action==0?1:-1,Kick);
        const TCHAR* Key=Kick?TEXT("sfx_combat_kick_02"):Action==0?TEXT("sfx_combat_punch_02"):TEXT("sfx_combat_punch_03");
        WiraMedia::At(Enemy,MeleeSound?MeleeSound.Get():WiraMedia::Sound(Key),Hit.ImpactPoint,Kick?.74f:.59f,
            FMath::FRandRange(.96f,1.05f)*(Kick?.89f:1.f));
    }
    return Applied;
}
void UWiraCombatComponent::Melee(bool Left,bool Kick)
{
    if(!CanAct() || Swap>0 || HitAt>=0)return;
    if(IsOnCooldown(Ready))
    {
        // One opposite hand only, within the last 150 ms of recovery. No extra hit on press.
        if(!Kick && CurrentWeapon==EWiraWeaponType::Unarmed && Action==(Left?1:0) && Duration-Elapsed<=.15f)
            QueuedPunch=Left?0:1;
        return;
    }
    QueuedPunch=-1;
    Duration=FMath::Max(.24f,Kick?KickInterval:MeleeInterval);Elapsed=0;
    Ready=GetWorld()->GetTimeSeconds()+Duration;HitAt=Duration*(Kick?.43f:.4f);
    WiraMedia::Spatial(GetOwner(),Left?TEXT("sfx_combat_swing_miss_01"):TEXT("sfx_combat_swing_miss_02"),
        Kick?.4f:.27f,Kick?.8f:FMath::FRandRange(.96f,1.08f));
    bActionContact=false;
    Action=Kick?(Left?2:3):(Left?0:1);Aiming=false;
}
void UWiraCombatComponent::Contact()
{
    const bool Kick=Action==2 || Action==3, Left=Action==0 || Action==2;
    FVector Camera; FRotator Rotation; if (!GetCameraView(Camera,Rotation)) return;
    Rotation.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch),-38.f,38.f); Rotation.Roll=0;
    const FVector Start=GetOwner()->GetActorLocation()+FVector(0,0,Kick?-25:25);
    const bool Hit=SweepAttack(Start,Start+Rotation.Vector()*(Kick?109:90),Kick?18:15,Kick?KickDamage:PunchDamage,Kick);
    UE_LOG(LogTemp,Verbose,TEXT("Melee contact %d result %d"),Action,int(Hit));
    bActionContact=Hit;

    if (auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode())) M->RecordAction(Kick?(Left?EWiraAction::LeftKick:EWiraAction::RightKick):(Left?EWiraAction::LeftPunch:EWiraAction::RightPunch));
    if (auto* Player=Cast<AWiraCharacter>(GetOwner())) Player->PlayActionFeedback(Kick?(Left?2:3):(Left?0:1),Hit);
    OnAttackFeedback(Hit,Left);
    if (auto* VR=Cast<AWiraVRCharacter>(GetOwner())) VR->PulseHand(Left,Hit?.65f:.15f);
}
bool UWiraCombatComponent::TrackedPunch(FVector Start,FVector End,bool Left)
{
    if (!CanAct() || CurrentWeapon!=EWiraWeaponType::Unarmed || Swap>0 || HitAt>=0 || IsOnCooldown(Ready)) return false;
    const int8 PreviousAction=Action;
    Action=Left?0:1;
    const bool Hit=SweepAttack(Start,End,9,PunchDamage);
    Action=PreviousAction;
    if(Hit)
    {
        Ready=GetWorld()->GetTimeSeconds()+FMath::Max(.24f,MeleeInterval);
        if(auto* P=Cast<AWiraCharacter>(GetOwner()))P->PlayActionFeedback(Left?0:1,true);
    }
    if (Hit)
    {
        OnAttackFeedback(true,Left);
        if (auto* VR=Cast<AWiraVRCharacter>(GetOwner())) VR->PulseHand(Left,.65f);
    }
    return Hit;
}
void UWiraCombatComponent::LeftPunch() { Melee(true,false); }
void UWiraCombatComponent::RightPunch() { Melee(false,false); }
void UWiraCombatComponent::LeftKick() { Melee(true,true); }
void UWiraCombatComponent::RightKick() { Melee(false,true); }

void UWiraCombatComponent::UseEMP()
{
    UWorld* World = GetWorld();
    AActor* OwnerActor = GetOwner();
    if (!CanAct() || !LegacyEnabled() || !World || !OwnerActor || IsOnCooldown(NextEMPTime))
    {
        return;
    }

    NextEMPTime = World->GetTimeSeconds() + FMath::Max(0.0f, EMPCooldown);

    FCollisionObjectQueryParams ObjectTypes;
    ObjectTypes.AddObjectTypesToQuery(ECC_Pawn);

    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WiraEMPOverlap), false, OwnerActor);
    TArray<FOverlapResult> Overlaps;
    const FCollisionShape Sphere = FCollisionShape::MakeSphere(FMath::Max(0.0f, EMPRadius));
    World->OverlapMultiByObjectType(
        Overlaps,
        OwnerActor->GetActorLocation(),
        FQuat::Identity,
        ObjectTypes,
        Sphere,
        QueryParams);

    for (const FOverlapResult& Overlap : Overlaps)
    {
        if (AWiraEnemyCharacter* Enemy = Cast<AWiraEnemyCharacter>(Overlap.GetActor()))
        {
            // EMP applies the configured damage and requests a stun through the shared damage API.
            Enemy->TakeWiraDamage(EMPDamage, true);
        }
    }
}

void UWiraCombatComponent::FireGrapple()
{
    UWorld* World = GetWorld();
    ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
    if (!CanAct() || !LegacyEnabled() || !World || !OwnerCharacter || IsOnCooldown(NextGrappleTime))
    {
        return;
    }

    FVector CameraLocation;
    FRotator CameraRotation;
    if (!GetCameraView(CameraLocation, CameraRotation))
    {
        return;
    }

    const FVector TraceEnd = CameraLocation + CameraRotation.Vector() * FMath::Max(0.0f, GrappleRange);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WiraGrappleTrace), true, OwnerCharacter);
    FHitResult Hit;
    if (!World->LineTraceSingleByChannel(Hit, CameraLocation, TraceEnd, ECC_Visibility, QueryParams))
    {
        return;
    }

    NextGrappleTime = World->GetTimeSeconds() + FMath::Max(0.0f, GrappleCooldown);

    const FVector ToTarget = Hit.ImpactPoint - OwnerCharacter->GetActorLocation();
    if (!ToTarget.IsNearlyZero())
    {
        const FVector LaunchVelocity = ToTarget.GetSafeNormal() * FMath::Max(0.0f, GrappleLaunchSpeed);
        OwnerCharacter->LaunchCharacter(LaunchVelocity, true, true);
    }
}
