#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/WiraGameplayTypes.h"
#include "WiraEncounterSpawner.generated.h"
class AWiraEnemyCharacter;
USTRUCT(BlueprintType)
struct FWiraEnemyWave
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TSubclassOf<AWiraEnemyCharacter> EnemyClass;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) EWiraEnemyKind Kind=EWiraEnemyKind::Scavenger;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,meta=(ClampMin="1",ClampMax="32")) int32 Count=2;
};
UCLASS()
class WIRA_API AWiraEncounterSpawner : public AActor
{
    GENERATED_BODY()
public:
    AWiraEncounterSpawner();
    UFUNCTION(BlueprintCallable) void StartEncounter();
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Encounter") TArray<FWiraEnemyWave> Waves;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Encounter") TArray<TObjectPtr<AActor>> SpawnPoints;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Encounter") bool bStartAutomatically=false;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Encounter",meta=(ClampMin="0")) float PlayerTriggerDistance=500;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Encounter") bool bRequireNavMesh=true;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Encounter",meta=(ClampMin="0")) float WaveDelay=2;
protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DT) override;
private:
    TArray<TWeakObjectPtr<AWiraEnemyCharacter>> WaveEnemies;
    bool bStarted=false,bFinished=false;
    int32 WaveIndex=0,SpawnedThisWave=0;
    float NextSpawnTime=0;
};
