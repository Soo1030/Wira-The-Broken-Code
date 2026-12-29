#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WiraCombatComponent.generated.h"

class AWiraEnemyCharacter;
class USoundBase;

UENUM(BlueprintType)
enum class EWiraWeaponType : uint8
{
    StunGun UMETA(DisplayName = "Stun Gun"),
    PulseRifle UMETA(DisplayName = "Pulse Rifle"), Unarmed
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWiraVoltage, int32, Stacks, float, IncapacitatedSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWiraImpact, float, Damage, FVector, Direction);

/** Player-owned native combat actions. Attach this component to AWiraCharacter. */
UCLASS(ClassGroup = (Wira), meta = (BlueprintSpawnableComponent))
class WIRA_API UWiraCombatComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UWiraCombatComponent();

    virtual void TickComponent(float DT,ELevelTick Type,FActorComponentTickFunction* Fn) override;
    UPROPERTY(BlueprintAssignable) FWiraVoltage OnVoltage;
    UPROPERTY(BlueprintAssignable) FWiraImpact OnImpact;
    UPROPERTY(EditAnywhere,Category="Combat") float KickInterval=.9f;
    UPROPERTY(EditAnywhere,Category="Combat") float KickTravel=80;
    UPROPERTY(EditAnywhere,Category="Combat") float StunInterval=1;
    UPROPERTY(EditAnywhere,Category="Combat") float VoltageDecay=8;
    UPROPERTY(EditAnywhere,Category="Combat") float ShockSeconds=1;
    UPROPERTY(EditAnywhere,Category="Combat") float OverloadSeconds=3;
    UPROPERTY(BlueprintReadOnly,Category="Combat") int32 Stacks=0;
    float AimRange() const {return WeaponRange;}
    bool Locked() const {return ShockLeft>0;}
    bool Protected() const {return Grace>0;}
    bool Authorized() const;
    bool LicensedFor(const AWiraEnemyCharacter* Target)const {return LicensedBoss.Get()==Target && Authorized();}
    void ResetForVIP();
    bool ClaimRifle(AWiraEnemyCharacter* Boss);
    void Shock();
    void OnHurt(float Damage,AActor* From);
    void Unarm(){SetWeapon(EWiraWeaponType::Unarmed);}
    void SelectStun(){SetWeapon(EWiraWeaponType::StunGun);}
    void SelectPulse(){SetWeapon(EWiraWeaponType::PulseRifle);}
    void Secondary();
    void EndAim(){Aiming=false;}
    void KickOrEMP();
    void Cuff();
    bool Aiming=false;
    bool bActionContact=false;
    int32 Action=-1;
    float Elapsed=0,Duration=0,Flinch=0,ShockLeft=0;
    float Cycle() const {return Duration>0?FMath::Clamp(Elapsed/Duration,0.f,1.f):0.f;}
    float EquipMotion() const {return FMath::Max(0.f,Swap/.32f);}
    /** Toggle between the Stun Gun and Pulse Rifle. */
    UFUNCTION(BlueprintCallable, Category = "Combat|Weapon")
    void SwitchWeapon();

    /** Select a specific weapon. */
    UFUNCTION(BlueprintCallable, Category = "Combat|Weapon")
    void SetWeapon(EWiraWeaponType NewWeapon);

    UFUNCTION(BlueprintCallable, Category = "Combat|Weapon")
    void FireWeapon();
    UFUNCTION(BlueprintCallable, Category="Combat") void FireFrom(FVector Origin, FRotator Direction);
    UFUNCTION(BlueprintCallable, Category="Combat") void LeftPunch();
    UFUNCTION(BlueprintCallable, Category="Combat") void RightPunch();
    UFUNCTION(BlueprintCallable, Category="Combat") void LeftKick();
    UFUNCTION(BlueprintCallable, Category="Combat") void RightKick();
    bool TrackedPunch(FVector Start, FVector End, bool bLeft);
    UFUNCTION(BlueprintImplementableEvent, Category="Feedback") void OnAttackFeedback(bool bHit, bool bLeftHand);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Melee") float PunchDamage=10;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Melee") float KickDamage=10;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Melee") float MeleeInterval=.45f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feedback") TObjectPtr<USoundBase> ShotSound;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Feedback") TObjectPtr<USoundBase> MeleeSound;

    UFUNCTION(BlueprintCallable, Category = "Combat|Abilities")
    void UseEMP();

    UFUNCTION(BlueprintCallable, Category = "Combat|Traversal")
    void FireGrapple();

    UFUNCTION(BlueprintPure, Category = "Combat|Weapon")
    EWiraWeaponType GetCurrentWeapon() const { return CurrentWeapon; }

protected:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Weapon")
    EWiraWeaponType CurrentWeapon = EWiraWeaponType::StunGun;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Weapon", meta = (ClampMin = "0.0"))
    float StunGunDamage = 15.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Weapon", meta = (ClampMin = "0.0"))
    float PulseRifleDamage = 20.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Weapon", meta = (ClampMin = "0.0"))
    float WeaponRange = 10000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Weapon", meta = (ClampMin = "0.0"))
    float FireCooldown = 0.25f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Abilities", meta = (ClampMin = "0.0"))
    float EMPRadius = 500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Abilities", meta = (ClampMin = "0.0"))
    float EMPDamage = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Abilities", meta = (ClampMin = "0.0"))
    float EMPCooldown = 8.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Traversal", meta = (ClampMin = "0.0"))
    float GrappleRange = 3000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Traversal", meta = (ClampMin = "0.0"))
    float GrappleLaunchSpeed = 1200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Traversal", meta = (ClampMin = "0.0"))
    float GrappleCooldown = 1.0f;

private:
    bool CanAct() const;
    bool LegacyEnabled() const;
    void Melee(bool bLeft, bool bKick);
    bool SweepAttack(FVector Start, FVector End, float Radius, float Damage, bool Kick=false);
    void Contact();
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Beam;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Flash;
    float LightLeft=0;
    uint64 ShockFrame=MAX_uint64;
    float Grace=0,Decay=0,Swap=0,HitAt=-1,Ready=0;
    EWiraWeaponType Pending=EWiraWeaponType::StunGun;
    TWeakObjectPtr<AWiraEnemyCharacter> LicensedBoss;
    int8 QueuedPunch=-1;
    bool GetCameraView(FVector& OutLocation, FRotator& OutRotation) const;
    bool IsOnCooldown(float NextReadyTime) const;

    float NextFireTime = 0.0f;
    float NextEMPTime = 0.0f;
    float NextGrappleTime = 0.0f;
};
