#include "Combat/WiraRifleLocker.h"
#include "Combat/WiraEffects.h"
#include "Combat/WiraCombatComponent.h"
#include "Characters/WiraCharacter.h"
#include "AI/WiraEnemyCharacter.h"
#include "Game/WiraMissionSetup.h"
#include "Game/WiraGameMode.h"

AWiraRifleLocker::AWiraRifleLocker()
{
    Stand=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Locker"));
    SetRootComponent(Stand);
    Stand->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Stand->SetRelativeScale3D(FVector(.45,.72,1));
    Stand->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}
void AWiraRifleLocker::BeginPlay()
{
    Super::BeginPlay();
    Stand->SetMaterial(0,WiraFX::Asset<UMaterialInterface>(TEXT("M_Carbon")));
    auto* Kit=WiraFX::Part(this,Stand,TEXT("SM_FinBullpup"));
    Kit->SetRelativeLocationAndRotation(FVector(0,12,64),FRotator(0,90,0));
    Kit->SetWorldScale3D(FVector::OneVector);Kit->SetHiddenInGame(false);
    auto* Stripe=WiraFX::Part(this,Stand,TEXT("Cube"),TEXT("M_Gold"));
    Stripe->SetRelativeLocation(FVector(0,0,41));Stripe->SetRelativeScale3D(FVector(1.02,1.02,.05));Stripe->SetHiddenInGame(false);
}
FText AWiraRifleLocker::GetInteractionPrompt_Implementation() const
{
    return FText::FromString(TEXT("Collect Bullpup Rifle"));
}
void AWiraRifleLocker::Interact_Implementation(AActor* InteractingActor)
{
    auto* Officer=Cast<AWiraCharacter>(InteractingActor);
    if(Claimed || !Officer || Officer->FindInteractionTarget()!=this || !IsValid(LinkedBoss) ||
       !Officer->GetCombatComponent()->ClaimRifle(LinkedBoss))return;
    Claimed=true;SetActorHiddenInGame(true);SetActorEnableCollision(false);
}
