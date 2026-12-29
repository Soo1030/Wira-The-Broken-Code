#include "Interaction/WiraMapBoundary.h"
#include "Components/BoxComponent.h"
AWiraMapBoundary::AWiraMapBoundary()
{
    Barrier=CreateDefaultSubobject<UBoxComponent>(TEXT("Barrier")); RootComponent=Barrier;
    Barrier->SetBoxExtent(FVector(50,500,300)); Barrier->SetCollisionProfileName(TEXT("BlockAll"));
    Barrier->SetCanEverAffectNavigation(true); Barrier->SetHiddenInGame(true);
}
