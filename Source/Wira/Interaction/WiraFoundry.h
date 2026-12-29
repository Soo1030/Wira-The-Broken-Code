#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace WiraFoundry
{
// All kit pieces live under the project's existing Campaign AlwaysCook root.
inline UStaticMesh* Mesh(const TCHAR* Name)
{
    const auto Path=FString::Printf(TEXT("/Game/Wira/Campaign/Foundry/SM_%s.SM_%s"),Name,Name);
    return LoadObject<UStaticMesh>(nullptr,*Path);
}

inline UStaticMeshComponent* Attach(AActor* Owner,USceneComponent* Parent,UStaticMesh* Asset,
    FVector At,FRotator Turn=FRotator::ZeroRotator,FVector Size=FVector::OneVector)
{
    auto* Component=NewObject<UStaticMeshComponent>(Owner);
    Owner->AddInstanceComponent(Component);
    Component->SetupAttachment(Parent);
    Component->SetCanEverAffectNavigation(false);
    Component->SetGenerateOverlapEvents(false);
    Component->SetCastShadow(false);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetStaticMesh(Asset);
    Component->SetRelativeTransform(FTransform(Turn,At,Size));
    Component->RegisterComponent();
    return Component;
}
}
