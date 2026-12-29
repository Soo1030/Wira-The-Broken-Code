#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "WiraCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UWiraCombatComponent;

/** Native player foundation for the Streets of Chaos blockout. */
UCLASS()
class WIRA_API AWiraCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AWiraCharacter();
    virtual void Tick(float DeltaSeconds) override;
    class UWiraDetectiveComponent* GetDetective() const {return Detective.Get();}
    void PlayActionFeedback(int32 ActionIndex,bool bHit,bool ShieldContact=false);
    void ClearArrestPrompt(AActor* Suspect);
    FText GetFocusedInteractionPrompt() const { return FocusedInteractionPrompt; }
    FString GetCombatFeedback() const { return FeedbackRemaining>0 ? CombatFeedback : FString(); }

    virtual void FellOutOfWorld(const class UDamageType& DamageType) override;
    virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

    UFUNCTION(BlueprintPure, Category = "Health")
    float GetHealth() const { return Health; }
    void RestoreForVIP();

    UFUNCTION(BlueprintPure, Category = "Health")
    float GetMaxHealth() const { return MaxHealth; }

    UFUNCTION(BlueprintPure, Category = "Combat")
    UWiraCombatComponent* GetCombatComponent() const { return CombatComponent; }

    /** Shared aim source for desktop and tracked VR cameras. */
    UCameraComponent* GetGameplayCamera() const { return FollowCamera.Get(); }

protected:
    virtual void BeginPlay() override;
    /** Applied after Blueprint BeginPlay so existing third-person defaults do not win. */
    virtual void ConfigureDesktopFirstPerson();
    virtual FRotator MovementRotation() const;
    bool CanPlay() const;
public:
    // Target selection can take a tracked ray later. All callers still enforce body reach and sight.
    bool TraceUseRay(const FVector& Origin,const FVector& Direction,FHitResult& Hit) const;
    virtual AActor* FindInteractionTarget(FHitResult* Contact=nullptr) const;
protected:
    void SafeJump();
    void Interact();
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|First Person", meta = (ClampMin = "60.0", ClampMax = "110.0"))
    float DesktopFirstPersonFOV = 90.0f;

    /** Height above the capsule centre, in centimetres; constrained inside the capsule. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|First Person", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float DesktopFirstPersonEyeHeight = 64.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UWiraCombatComponent> CombatComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
    TObjectPtr<UStaticMeshComponent> BlockoutTorso;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
    TObjectPtr<UStaticMeshComponent> BlockoutHead;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
    TObjectPtr<UStaticMeshComponent> BlockoutLeftArm;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
    TObjectPtr<UStaticMeshComponent> BlockoutRightArm;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
    TObjectPtr<UStaticMeshComponent> BlockoutLeftLeg;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
    TObjectPtr<UStaticMeshComponent> BlockoutRightLeg;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
    float Health = 100.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "1.0"))
    float MaxHealth = 100.0f;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Investigation", meta=(AllowPrivateAccess="true"))
    TObjectPtr<class UWiraDetectiveComponent> Detective;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FPLeftHand;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FPRightHand;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FPGun;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FPBoot;
    UPROPERTY() TObjectPtr<class USkeletalMeshComponent> ViewBody;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rifle;
    float ActionRemaining=0, FeedbackRemaining=0;
    int32 ActiveAction=-1;
    virtual void OnJumped_Implementation() override;
    bool bStepRequested=false;
    UPROPERTY() TObjectPtr<class UAudioComponent> StepLoop;
    bool bDesktopVisuals=false;
    FString CombatFeedback;
    FVector TrainingStartLocation=FVector::ZeroVector;
    void PrimaryPressed();
    uint64 LastRoomPress=MAX_uint64;
    UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> GripLight;
    FText FocusedInteractionPrompt;
    float NextFocusUpdate=0;
    bool RecoverTutorialFall();
    double NextFallRecovery=0;
    float NextDamageNotice=0;
    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);
    void StartSprint();
    void StopSprint();
    void Scan();
    void FieldHelp();
};
