#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/Interface.h"
#include "Game/WiraGameplayTypes.h"
#include "WiraInteractables.generated.h"

class UStaticMeshComponent;
class USoundBase;
class UStaticMesh;
class UMaterialInterface;


UINTERFACE(BlueprintType)
class WIRA_API UWiraInteractable : public UInterface
{
    GENERATED_BODY()
};

/** Contract for actors that can be interacted with in the world. */
class WIRA_API IWiraInteractable
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
    FText GetInteractionPrompt() const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
    void Interact(AActor* InteractingActor);
};

UCLASS()
class WIRA_API AWiraEvidencePickup : public AActor, public IWiraInteractable
{
    GENERATED_BODY()

public:
    AWiraEvidencePickup();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    UFUNCTION(BlueprintPure, Category="Codex") EWiraCollectibleKind GetEffectiveCollectibleKind() const;
    UFUNCTION(BlueprintCallable, Category="Codex") void RefreshCollectionVisual();
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Codex") EWiraCollectibleKind CollectibleKind = EWiraCollectibleKind::Codex;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Codex") FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Codex") TObjectPtr<UMaterialInterface> FallbackMaterial;
    /** Optional imported mesh. Existing VisualMesh and Blueprint assignments remain valid when null. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Codex") TObjectPtr<UStaticMesh> PickupMesh;
    UFUNCTION(BlueprintPure, Category="Codex") FText GetCollectibleName() const;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Codex") FName CodexID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feedback") TObjectPtr<USoundBase> PickupSound;
    UFUNCTION(BlueprintPure, Category="Codex") FName GetCodexID() const;
    // Keep locked actors registered; visibility is presentation, never authorization.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Puzzle") bool bStartLocked=false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Puzzle") bool bHideWhileLocked=true;
    UFUNCTION(BlueprintPure, Category="Puzzle") bool IsPickupLocked() const { return bPickupLocked; }
    UFUNCTION(BlueprintPure, Category="Puzzle") bool IsCollected() const { return bEvidenceCollected; }
    UFUNCTION(BlueprintCallable, Category="Puzzle") void UnlockPickup();
    UFUNCTION(BlueprintImplementableEvent, Category="Puzzle") void OnPickupUnlocked();

    UFUNCTION(BlueprintImplementableEvent, Category="Feedback") void OnCollected();

    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* InteractingActor) override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
    TObjectPtr<UStaticMeshComponent> VisualMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
    bool bEvidenceCollected = false;
    bool bPickupLocked = false;
};

UCLASS()
class WIRA_API AWiraSecurityTerminal : public AActor, public IWiraInteractable
{
    GENERATED_BODY()

public:
    AWiraSecurityTerminal();

    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* InteractingActor) override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
    TObjectPtr<UStaticMeshComponent> VisualMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
    bool bTerminalHacked = false;
};
