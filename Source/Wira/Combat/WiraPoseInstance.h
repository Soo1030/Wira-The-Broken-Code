#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "WiraPoseInstance.generated.h"

// Solve on the game thread. Animation workers consume a local-transform snapshot only.
UCLASS(Transient)
class WIRA_API UWiraPoseInstance : public UAnimInstance
{
    GENERATED_BODY()
public:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
    UPROPERTY(Transient) TObjectPtr<class UFKControlRig> Rig;
    UPROPERTY(Transient) TObjectPtr<class UAnimSequence> Gait;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<class UAnimMontage>> Performances;
    TSet<FName> Missing;
};
