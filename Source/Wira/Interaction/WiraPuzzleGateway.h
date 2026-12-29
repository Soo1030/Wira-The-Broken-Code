#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/WiraRoomRules.h"
#include "WiraPuzzleGateway.generated.h"
class UBoxComponent;class USceneComponent;class UStaticMeshComponent;class UTextRenderComponent;class UMaterialInterface;
class UWorldPartitionStreamingSourceComponent;class AWiraPuzzleStation;class AWiraPuzzleRoom;class ACharacter;class UWiraRoomHUD;
enum class EWiraGatePhase : uint8 { HiddenLocked, Activating, Available, InProgress, Completed };

UCLASS()
class WIRA_API AWiraPuzzleGateway : public AActor
{
    GENERATED_BODY()
public:
    AWiraPuzzleGateway();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DT) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(EditInstanceOnly,BlueprintReadOnly,Category="Gateway") TObjectPtr<AWiraPuzzleStation> Station;
    UPROPERTY(EditInstanceOnly,BlueprintReadOnly,Category="Gateway") TObjectPtr<AWiraPuzzleRoom> Room;
    /** TargetPoint on safe ground outside the pad; location is floor height, not capsule centre. */
    UPROPERTY(EditInstanceOnly,BlueprintReadOnly,Category="Gateway") TObjectPtr<AActor> ReturnPoint;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Style") TObjectPtr<UMaterialInterface> PaletteMaterial;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Style") int32 CollectionStage=1;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Style") int32 EntranceNumber=1;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Gateway") TObjectPtr<UBoxComponent> Trigger;
    UFUNCTION(BlueprintCallable,Category="Gateway") void RequestReturn();
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Gateway",meta=(ClampMin="0.5",ClampMax="12")) float SuccessSeconds=3.f;
    UFUNCTION(BlueprintCallable,Category="Gateway") void ShowHint();
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Gateway") bool bEvidenceRequired=false;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Gateway",meta=(ClampMin="0.5",ClampMax="1")) float RevealSeconds=.95f;
    bool CanCommitEntry() const;
    bool CanAccess() const;
    EWiraGatePhase AccessPhase() const;
    bool NeedsExit() const {return bStepOff;}
    void RefreshAccess();
    FString ScanStatus() const;
    UFUNCTION(BlueprintCallable,Category="Editor Setup") void RefreshAppearance();
    UFUNCTION(BlueprintPure,Category="Gateway") bool IsInsideFor(AActor* Actor) const;
    UFUNCTION(BlueprintPure,Category="Gateway") FText GetVisitTitle() const;
    UFUNCTION(BlueprintPure,Category="Gateway") FText GetVisitStatus() const;
private:
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PadParts;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Label;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Hint;
    UPROPERTY() TObjectPtr<UWorldPartitionStreamingSourceComponent> ReturnSource;
    UPROPERTY() TObjectPtr<UWiraRoomHUD> HUD;
    UPROPERTY() TWeakObjectPtr<ACharacter> Visitor;
    WiraRoomRules::Flow Flow;
    FVector SavedLocation=FVector::ZeroVector;
    FRotator SavedRotation=FRotator::ZeroRotator;
    float PhaseTime=0, SolvedTime=0, ReleaseSourceAt=-1;
    bool bOwnInputLock=false;
    bool bAutoReturnAttempted=false;
    float RevealStart=-1;
    bool bStepOff=false;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Halo;
    void SetPadLive(bool Live);
    bool ConfigurationOK() const;
    void UpdateStyle();
    void BeginVisit(ACharacter* Player);
    void EnterRoom();
    void FinishReturn();
    void CleanupVisit();
    void LockInput(bool Lock);
    void Fade(bool Out);
    void Tell(const FString& Message) const;
};
