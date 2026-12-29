#include "Interaction/WiraLevelPortal.h"
#include "Game/WiraMedia.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraMissionSetup.h"
#include "Kismet/GameplayStatics.h"
AWiraLevelPortal::AWiraLevelPortal()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickInterval=0.2f;
    Trigger=CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger")); RootComponent=Trigger;
    Trigger->SetBoxExtent(FVector(80,120,150));
    Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly); Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    Trigger->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap); Trigger->SetGenerateOverlapEvents(true);
    Trigger->OnComponentBeginOverlap.AddDynamic(this,&AWiraLevelPortal::OnTriggerOverlap);
}
void AWiraLevelPortal::OnTriggerOverlap(UPrimitiveComponent* Component,AActor* Other,UPrimitiveComponent* OtherComp,int32 Index,bool Sweep,const FHitResult& Hit)
{
    if (bTravelRequested || Other!=UGameplayStatics::GetPlayerPawn(this,0)) return;
    TravelGate.Reset();
    if (auto* Mode=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()))
        if (!Mode->IsMissionComplete() && !Mode->AwaitingDeployment()) Mode->ShowFeedback(Mode->CampaignStage()==0?Mode->GetMissionObjective():Mode->GetExitStatus(),4.0f);
}
void AWiraLevelPortal::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bTravelRequested) return;
    auto* Mode=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    const APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if (!Mode) return;
    if (!TravelGate.ShouldAttempt(Player && Trigger->IsOverlappingActor(Player),Mode->CampaignStage()==0?Mode->AwaitingDeployment():Mode->IsMissionComplete(),UGameplayStatics::IsGamePaused(this))) return;
    // Also handles a player already inside when the last objective completes.
    const TSoftObjectPtr<UWorld> Target=Mode->GetSetup() && !Mode->GetSetup()->NextLevel.IsNull() ? Mode->GetSetup()->NextLevel : NextLevel;
    WiraMedia::Play(this,TEXT("sfx_ui_navigate"));
    bTravelRequested=Mode->TravelToMission(Target);
}
