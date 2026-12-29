#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Game/WiraGameplayTypes.h"
#include "WiraEnemyCharacter.generated.h"
class UParticleSystem;
class UStaticMeshComponent;
class UTextRenderComponent;
class USphereComponent;
class USoundBase;
class UBehaviorTree;
class UWidgetComponent;
class AWiraEncounterSpawner;
class AWiraDamageZone;
class UWiraCombatComponent;
class AWiraCharacter;
class UMaterialInstanceDynamic;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWiraBossResolved);
UENUM(BlueprintType)
enum class EWiraMove : uint8 { Strike, Rush, Voltage, Device, Palm, Burst };
USTRUCT(BlueprintType)
struct FWiraSignature
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Damage=40;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Windup=1.5f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Cooldown=8;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Recovery=2;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Range=700;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Radius=175;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TObjectPtr<USoundBase> ChargeSound;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TObjectPtr<class UMaterialInterface> WarningSurface;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TObjectPtr<class UAnimSequence> OverrideAnimation;
};
UCLASS()
class WIRA_API AWiraEnemyCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AWiraEnemyCharacter();
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat") FWiraSignature Special;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat") float StunSeconds=1.2f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat") float ResistanceSeconds=1.5f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat") float ContactSeconds=.14f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat") float VulnerableSeconds=6;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat") TArray<TObjectPtr<AActor>> Cover;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Combat") TArray<TObjectPtr<AActor>> RetreatPoints;
    UPROPERTY(BlueprintAssignable) FWiraBossResolved OnBossResolved;
    UPROPERTY(BlueprintReadOnly,Category="Combat") EWiraMove Move=EWiraMove::Strike;
    UFUNCTION(BlueprintPure) bool Shielded() const;
    void ShowMeleeContact(FVector Where,int32 Hand=0,bool Heavy=false);
    bool ReceiveStrike(float Amount,bool Electric,float Push);
    bool Lethal(float Amount,UWiraCombatComponent* Source);
    bool Disrupt();
    float PoseClock()const;
    float Reaction()const;
    FVector ImpactDirection=FVector::ZeroVector;
    bool bHeavyReaction=false;
    bool RightSwing() const {return Right;}
    bool IsRiding()const;
    float NormalDamage() const { return AttackDamage; }
    bool VisibleToPlayer() const { return bInSight; }
    bool Trail(FVector& Location)const;
    bool HasDevice(FVector& Location)const;
    float Deadline()const{return AttackAt;}
    virtual float TakeDamage(float DamageAmount,const FDamageEvent& DamageEvent,AController* EventInstigator,AActor* DamageCauser) override;
    UFUNCTION(BlueprintCallable,Category="Combat") void TakeWiraDamage(float DamageAmount,bool bStun);
    UFUNCTION(BlueprintCallable,Category="Combat") bool TryArrest();
    UFUNCTION(BlueprintCallable,Category="Combat") bool TryArrestAt(FVector HandLocation,AActor* Interactor);
    UFUNCTION(BlueprintPure,Category="Combat") bool IsDowned() const { return State==EWiraEnemyState::Downed; }
    UFUNCTION(BlueprintPure,Category="Combat") float GetMaxHealth() const { return MaxHealth; }
    UFUNCTION(BlueprintPure,Category="Combat") EWiraEnemyState GetEnemyState() const { return State; }
    UFUNCTION(BlueprintPure,Category="Combat") int32 GetBossPhase() const { return BossPhase; }
    void SetPuzzleSuspended(bool Suspended);
    UFUNCTION(BlueprintCallable,Category="AI") void UpdateCombatAI(float DeltaSeconds);
    UFUNCTION(BlueprintImplementableEvent,Category="Feedback") void OnAttackWarning(float AttackWindupDuration);
    UFUNCTION(BlueprintImplementableEvent,Category="Feedback") void OnKnockedDown();
    UFUNCTION(BlueprintImplementableEvent,Category="Feedback") void OnArrested();
    UFUNCTION(BlueprintImplementableEvent,Category="Feedback") void OnBossPhaseChanged(int32 NewPhase);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI") bool bUseNavigation=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI") bool bTrainingPassive=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI") EWiraEnemyKind EnemyKind=EWiraEnemyKind::Scavenger;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="AI") TObjectPtr<UBehaviorTree> BehaviorTree;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="AI") TArray<TObjectPtr<AActor>> PatrolPoints;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="AI",meta=(ClampMin="0")) float DetectionRange=1400.0f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="AI",meta=(ClampMin="0")) float LoseInterestSeconds=5.0f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Boss") TArray<TObjectPtr<AWiraEncounterSpawner>> PhaseEncounters;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Boss") TArray<TObjectPtr<AWiraDamageZone>> PhaseHazards;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Feedback") TObjectPtr<USoundBase> HitSound;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Feedback") TObjectPtr<USoundBase> ArrestSound;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Combat") float Health=100.0f;
    // Legacy flags retained so existing Blueprints load. IsStunned now means permanently downed.
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Combat") bool IsStunned=false;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Combat") bool IsDefeated=false;
protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Visual") TObjectPtr<UStaticMeshComponent> BlockoutBody;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Visual") TObjectPtr<UStaticMeshComponent> BlockoutHead;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Visual") TObjectPtr<UStaticMeshComponent> AttackMarker;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Visual") TObjectPtr<UTextRenderComponent> StatusText;
    UPROPERTY() TObjectPtr<UWidgetComponent> HealthWidget;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Visual") TObjectPtr<USphereComponent> CuffTarget;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Combat",meta=(ClampMin="1")) float MaxHealth=100.0f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="AI",meta=(ClampMin="1")) float AttackRange=150.0f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="AI",meta=(ClampMin="0")) float AttackDamage=10.0f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="AI",meta=(ClampMin="0.1")) float AttackInterval=1.2f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="AI",meta=(ClampMin="0.1")) float WindupSeconds=0.65f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="AI") bool bUseArchetypeDefaults=true;
    /** Legacy serialized property retained; the GDD downed state has no recovery timer. */
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Legacy",meta=(DeprecatedProperty,DeprecationMessage="Downed enemies no longer recover")) float StunDuration=3.0f;
private:
    UPROPERTY(Transient) TArray<TObjectPtr<class UAnimSequence>> RiderClips;
    int32 RiderGait=INDEX_NONE;
    void SetupRider();
    void UpdateGait();
    float DisplayedHealth=-1.f;
    EWiraEnemyState State=EWiraEnemyState::Idle;
    bool bPuzzleSuspended=false;
    float PuzzlePausedAt=0;
    float NextPathUpdateTime=0, AttackAt=0, RecoveryUntil=0, LastSeenTime=-100;
    bool bInSight=false;
    int32 PatrolIndex=0, BossPhase=1;
    bool bUsingBehaviorTree=false;
    FVector AttackTargetLocation=FVector::ZeroVector;
    FVector LastKnownPlayerLocation=FVector::ZeroVector;
    void EnterDownedState();
    void AdvanceBossPhases();
    void ConfigureFighter();
    void AnimateFighter();
    bool AdvanceAttack(AWiraCharacter* Player,float DT,bool LOS);
    bool BeginSignature(AWiraCharacter* Player,float Distance);
    void BeginMove(EWiraMove Action,AWiraCharacter* Player,float Time);
    void TriggerHit(AWiraCharacter* Player);
    void Recover();
    void Interrupt(EWiraEnemyState Next,float Seconds);
    bool ApplyStrike(float Amount,bool Electric,float Push,bool Live);
    bool ClearRoute(FVector A,FVector B,float Width,bool RequireNav)const;
    bool Ground(FVector Point,FVector& Out,bool RequireNav)const;
    void BeginRetreat();
    void DrawWarning(FVector A,FVector B,float Width);
    void ShowBolt(FVector A,FVector B);
    UPROPERTY(Transient) TObjectPtr<UParticleSystem> StrikeFX;
    UPROPERTY(Transient) TObjectPtr<UParticleSystem> PowerFX;
    UPROPERTY(Transient) TObjectPtr<UParticleSystem> FailureFX;
    UPROPERTY(Transient) TObjectPtr<UParticleSystem> ChargeFX;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> CoreGlow;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Wake;
    UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> KeyLight;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Sparks;
    FTimerHandle SparkExpiry;
    void SetCombatLight(bool Visible,float Phase=0);
    float LitAt=-10;
    TWeakObjectPtr<class UAudioComponent> EngineTone,ChargeTone;
    void SilenceMove();
    TWeakObjectPtr<AWiraCharacter> PendingFist;
    uint64 PendingFrame=MAX_uint64;
    void CheckFinalFist();
    bool ChargeLit=false;
    void Flash(UParticleSystem* Effect,FVector Where,float Scale);
    bool ReleasedDisc=false,DiscLanded=false,bCollapseBeat=false;
    float ShieldResponse=-5,LastFault=-10;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> DeviceCore;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> PalmRelay;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Ripple;
    void ClearAttack();
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Bike;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Front;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rear;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> WarningStrip;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shield;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Disc;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bolts;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> VoltageRim;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Dissolve;
    float Entered=0,SpecialReady=0,ResistUntil=0,OpenUntil=0,Flinched=-5,HitFlash=-5,ComboUntil=0;
    float WheelAngle=0,RetreatAt=0,LastTrail=-10,LiveStart=0,ActiveEnd=0,PushLeft=0;
    bool Right=false,Delivered=false,Shifted=false,Resolved=false,NextBurst=false;
    FVector Origin,Heading,Launch,EndPoint,PushDirection,TracePoint;
    float NowSec()const;
    void Face(FVector Position);
    friend struct FWiraCombatProbe;
};
