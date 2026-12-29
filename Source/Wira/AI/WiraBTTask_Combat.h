#pragma once
#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "WiraBTTask_Combat.generated.h"
/** Place below the root sequence in an enemy Behavior Tree; the native fallback uses the same logic. */
UCLASS()
class WIRA_API UWiraBTTask_Combat : public UBTTaskNode
{
    GENERATED_BODY()
public:
    UWiraBTTask_Combat();
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory) override;
    virtual void TickTask(UBehaviorTreeComponent& OwnerComp,uint8* NodeMemory,float DeltaSeconds) override;
};
