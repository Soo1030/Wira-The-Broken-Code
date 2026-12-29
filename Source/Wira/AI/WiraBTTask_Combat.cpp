#include "AI/WiraBTTask_Combat.h"
#include "AI/WiraEnemyCharacter.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
UWiraBTTask_Combat::UWiraBTTask_Combat() { NodeName=TEXT("Wira Combat Driver"); bNotifyTick=true; }
EBTNodeResult::Type UWiraBTTask_Combat::ExecuteTask(UBehaviorTreeComponent& C,uint8* Memory)
{ return C.GetAIOwner() && Cast<AWiraEnemyCharacter>(C.GetAIOwner()->GetPawn()) ? EBTNodeResult::InProgress : EBTNodeResult::Failed; }
void UWiraBTTask_Combat::TickTask(UBehaviorTreeComponent& C,uint8* Memory,float DT)
{
    auto* Enemy=C.GetAIOwner()?Cast<AWiraEnemyCharacter>(C.GetAIOwner()->GetPawn()):nullptr;
    if (!Enemy) { FinishLatentTask(C,EBTNodeResult::Failed); return; }
    Enemy->UpdateCombatAI(DT);
    if (Enemy->IsDefeated) FinishLatentTask(C,EBTNodeResult::Succeeded);
}
