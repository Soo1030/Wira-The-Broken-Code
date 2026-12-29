#pragma once
#include "CoreMinimal.h"
#include "WiraGameplayTypes.generated.h"
UENUM(BlueprintType)
enum class EWiraMissionState : uint8 { Preparing, Playing, Complete, Failed, AwaitingDeployment, Transitioning };
UENUM(BlueprintType)
enum class EWiraEnemyKind : uint8 { Scavenger, MatRempit, CableThief, BossVIP, Training };
UENUM(BlueprintType)
enum class EWiraEnemyState : uint8 { Idle, Chasing, Windup, Recovering, Downed, Arrested, Stunned, Stagger, Knockdown, Rushing, Braking, Retreat, Hide, Collapse, PhaseShift, Investigate };
UENUM(BlueprintType)
enum class EWiraAction : uint8 { Move, Turn, LeftPunch, RightPunch, LeftKick, RightKick, Fire, Arrest, Collect, Sprint, Jump };

UENUM(BlueprintType)
enum class EWiraCollectibleKind : uint8 { Codex = 0, DataFragment = 1, DataCore = 2, CodexSphere = 3 };
