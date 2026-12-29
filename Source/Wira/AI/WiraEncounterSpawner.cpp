#include "AI/WiraEncounterSpawner.h"
#include "AI/WiraEnemyCharacter.h"
#include "Game/WiraGameMode.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"
AWiraEncounterSpawner::AWiraEncounterSpawner()
{ PrimaryActorTick.bCanEverTick=true; PrimaryActorTick.TickInterval=.25f; RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
void AWiraEncounterSpawner::BeginPlay()
{
    Super::BeginPlay();
    if (Waves.IsEmpty()) { bFinished=true; return; }
    if (auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode())) M->AddPendingEncounter(this);
    if (bStartAutomatically) StartEncounter();
}
void AWiraEncounterSpawner::StartEncounter() { if (!bFinished) bStarted=true; }
void AWiraEncounterSpawner::Tick(float DT)
{
    Super::Tick(DT);
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    if (bFinished || !M || !M->IsGameplayActive() || M->IsPuzzleVisitActive()) return;
    if (!bStarted)
    {
        APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
        if (P && PlayerTriggerDistance>0 && FVector::DistSquared(P->GetActorLocation(),GetActorLocation())<=FMath::Square(PlayerTriggerDistance)) StartEncounter();
        else return;
    }
    const float Now=GetWorld()->GetTimeSeconds();
    if (Now<NextSpawnTime) return;
    if (!Waves.IsValidIndex(WaveIndex)) { bFinished=true; M->FinishEncounter(this); return; }
    const FWiraEnemyWave& Wave=Waves[WaveIndex];
    const int32 Count=FMath::Clamp(Wave.Count,1,32);
    if (SpawnedThisWave<Count)
    {
        const int32 I=SpawnedThisWave;
        FVector Location=GetActorLocation()+FVector(FMath::Cos(I*2.4f)*200,FMath::Sin(I*2.4f)*200,0);
        FRotator Rotation=GetActorRotation();
        if (SpawnPoints.Num()>0 && IsValid(SpawnPoints[I%SpawnPoints.Num()]))
        { Location=SpawnPoints[I%SpawnPoints.Num()]->GetActorLocation(); Rotation=SpawnPoints[I%SpawnPoints.Num()]->GetActorRotation(); }
        if (bRequireNavMesh)
        {
            auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()); FNavLocation Projected;
            if (!Nav || !Nav->ProjectPointToNavigation(Location,Projected,FVector(120,120,300)))
            { UE_LOG(LogTemp,Warning,TEXT("Wira: %s spawn point needs NavMesh. Encounter remains pending."),*GetName()); NextSpawnTime=Now+3; return; }
            Location=Projected.Location+FVector(0,0,100);
        }
        TSubclassOf<AWiraEnemyCharacter> Class=Wave.EnemyClass;
        if (!Class) Class=AWiraEnemyCharacter::StaticClass();
        const FTransform Transform(Rotation,Location);
        auto* Enemy=GetWorld()->SpawnActorDeferred<AWiraEnemyCharacter>(Class,Transform,this,nullptr,ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
        if (!Enemy) { NextSpawnTime=Now+3; return; }
        Enemy->EnemyKind=Wave.Kind; Enemy->bUseNavigation=bRequireNavMesh;
        UGameplayStatics::FinishSpawningActor(Enemy,Transform);
        if (!IsValid(Enemy)) { NextSpawnTime=Now+3; return; }
        WaveEnemies.Add(Enemy); ++SpawnedThisWave; return;
    }
    // Destruction is not an arrest: missing enemies intentionally keep the encounter pending.
    for (auto E:WaveEnemies) if (!E.IsValid() || !E->IsDefeated) return;
    WaveEnemies.Reset(); SpawnedThisWave=0; ++WaveIndex; NextSpawnTime=Now+WaveDelay;
}
