#pragma once
#include "CoreMinimal.h"
#include "Interaction/WiraInteractables.h"
#include "WiraRifleLocker.generated.h"

UCLASS()
class WIRA_API AWiraRifleLocker : public AActor, public IWiraInteractable
{
    GENERATED_BODY()
public:
    AWiraRifleLocker();
    UPROPERTY(EditInstanceOnly,BlueprintReadOnly,Category="Encounter") TObjectPtr<class AWiraEnemyCharacter> LinkedBoss;
    virtual void BeginPlay() override;
    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* InteractingActor) override;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Stand;
    bool Claimed=false;
};
