#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WiraDamageZone.generated.h"
class UBoxComponent;
class UTextRenderComponent;
UCLASS()
class WIRA_API AWiraDamageZone : public AActor
{
    GENERATED_BODY()
public:
    AWiraDamageZone();
    UFUNCTION(BlueprintCallable) void SetZoneEnabled(bool Enabled);
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Zone") TObjectPtr<UBoxComponent> Area;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Zone") bool bEnabled=true;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Zone",meta=(ClampMin="0")) float Damage=10;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Zone",meta=(ClampMin="0.1")) float DamageInterval=1;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Cycle",meta=(ClampMin="0")) float WarningSeconds=1.5f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Cycle",meta=(ClampMin="0.1")) float ActiveSeconds=2;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Cycle",meta=(ClampMin="0")) float SafeSeconds=2;
    UFUNCTION(BlueprintImplementableEvent,Category="Feedback") void OnZoneStateChanged(bool bDamaging,bool bWarning);
protected:
    virtual void Tick(float DT) override;
private:
    UPROPERTY() TObjectPtr<UTextRenderComponent> Label;
    float CycleTime=0,NextDamageTime=0;
    int32 LastPhase=-1;
};
