#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WiraPuzzleRoom.generated.h"
class UStaticMeshComponent;class UTextRenderComponent;class UMaterialInterface;class AWiraPuzzleStation;class AWiraPuzzleClue;
UCLASS()
class WIRA_API AWiraPuzzleRoom : public AActor
{
    GENERATED_BODY()
public:
    AWiraPuzzleRoom();
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Chamber") bool bUseChamberKit=true;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Chamber") FVector AssistLocation=FVector(95,620,158);
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Chamber",meta=(ClampMin="0",ClampMax="1")) float CueVolume=.48f;
    void SetAssistTier(int32 Tier,bool Manual);
    void RestoreDisplay(float Elapsed);
    int32 AssistTier() const {return CurrentTier;}
    FVector AssistPoint() const {return GetActorTransform().TransformPosition(AssistLocation);}
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Room") TObjectPtr<UMaterialInterface> PaletteMaterial;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Room") int32 CollectionStage=1;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Room") FText RoomTitle;
    UPROPERTY(EditInstanceOnly,BlueprintReadOnly,Category="Room") TObjectPtr<AWiraPuzzleStation> Station;
    UPROPERTY(EditInstanceOnly,BlueprintReadOnly,Category="Room") TArray<TObjectPtr<AWiraPuzzleClue>> Clues;
    UFUNCTION(BlueprintCallable,Category="Room") void SetVisitVisible(bool Visible);
    UFUNCTION(BlueprintCallable,Category="Editor Setup") bool IsBuildAreaClear() const;
    FVector SpawnLocation(float CapsuleHalfHeight) const;
    UFUNCTION(BlueprintCallable,Category="Editor Setup") void RefreshAppearance();
    UFUNCTION(BlueprintCallable,Category="Editor Setup") void SetPersistentActor(AActor* Actor,bool Persistent);
    UFUNCTION(BlueprintPure,Category="Editor Setup") bool IsPartitionedWorld() const;
private:
    void InstallKit();
    UPROPERTY(Transient) TObjectPtr<class UWidgetComponent> AssistWall;
    UPROPERTY(Transient) TObjectPtr<class UWiraAssistDisplay> Diagram;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Indicators;
    int32 CurrentTier=0,GreenCount=0;
    bool Restored=false;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Surfaces;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Trims;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Heading;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Footer;
};
