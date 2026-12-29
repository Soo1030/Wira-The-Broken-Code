#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/WiraMissionRules.h"
#include "WiraLevelPortal.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class UWorld;

/** Place inside the blue portal opening; only the local player can trigger travel. */
UCLASS()
class WIRA_API AWiraLevelPortal : public AActor
{
    GENERATED_BODY()
public:
    AWiraLevelPortal();
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal")
    TObjectPtr<UBoxComponent> Trigger;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal")
    TSoftObjectPtr<UWorld> NextLevel;

private:
    UFUNCTION()
    void OnTriggerOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
        const FHitResult& SweepResult);

    bool bTravelRequested = false;
    WiraRules::PortalGate TravelGate;
};
