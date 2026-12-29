#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/WiraGameplayTypes.h"
#include "WiraMissionSetup.generated.h"
class USoundBase;
class UStaticMesh;
/** Exactly one per map. Configure these fields in Details; no asset generation required. */
UCLASS()
class WIRA_API AWiraMissionSetup : public AActor
{
    GENERATED_BODY()
public:
    AWiraMissionSetup();
    virtual void BeginPlay() override;
    /** -1 legacy/custom, 0 tutorial, 1 fragments, 2 cores, 3 spheres, 4 boss/no pickups. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Collection", meta=(ClampMin="-1",ClampMax="4")) int32 CollectionStage=-1;
    /** Optional shared visual for this stage. A pickup's own PickupMesh has priority. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Collection") TObjectPtr<UStaticMesh> CollectionMesh;
    UFUNCTION(BlueprintCallable, Category="Collection") bool ConfigureCollectionStage(int32 NewStage);
    UFUNCTION(BlueprintPure, Category="Collection") EWiraCollectibleKind GetRequiredCollectibleKind() const;
    UFUNCTION(BlueprintPure, Category="Collection") FText GetCollectionLabel() const;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mission") FText MissionBriefing;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mission") FText CompletionMessage;
    UFUNCTION(BlueprintCallable, Category="Editor Setup") void ConfigureCleanMission(bool bTraining);
    UFUNCTION(BlueprintCallable, Category="Editor Setup") bool SnapPlacement(AActor* PlacedActor, float HeightAboveGround);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mission") FText MissionTitle;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mission", meta=(ClampMin="0")) int32 RequiredCodex = 3;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mission") bool bBossMission = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mission") bool bTutorial = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mission") bool bShowMainMenuAtStart = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mission") TSoftObjectPtr<UWorld> NextLevel;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mission") bool bFinalMission = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Extensions") bool bRequireTerminal = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Extensions") bool bEnableLegacyAbilities = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feedback") TObjectPtr<USoundBase> AmbientMusic;
    UFUNCTION(BlueprintImplementableEvent, Category="Mission") void OnMissionStarted();
    UFUNCTION(BlueprintImplementableEvent, Category="Mission") void OnMissionEnded(bool bSucceeded);
};
