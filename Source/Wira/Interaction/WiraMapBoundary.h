#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WiraMapBoundary.generated.h"
class UBoxComponent;
/** Scale the Box Extent in Details to form invisible map-edge walls. */
UCLASS()
class WIRA_API AWiraMapBoundary : public AActor
{
    GENERATED_BODY()
public:
    AWiraMapBoundary();
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Boundary") TObjectPtr<UBoxComponent> Barrier;
};
