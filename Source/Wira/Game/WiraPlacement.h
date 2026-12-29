#pragma once
#include "CoreMinimal.h"
class AWiraFieldNode;
class UPointLightComponent;

// Runtime source of truth stays in SetupField and the existing mission actors.
// Optional ATargetPoint handles only override world-space poses.
namespace WiraPlacement
{
    void Apply(AWiraFieldNode* Node,UPointLightComponent* LocalLight,int32 Stage,int32 Index);
}
