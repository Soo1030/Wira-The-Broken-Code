#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Interaction/WiraFieldNode.h"
#include "WiraDetectiveComponent.generated.h"

class AWiraGameMode;
class UPostProcessComponent;
class UMaterialInstanceDynamic;

struct FWiraScanMark
{
    TWeakObjectPtr<AActor> Target;
    FVector Center, Extent;
    FString Label, Status;
    FLinearColor Color;
    EWiraScanKind Kind;
};

// Local perception and presentation. Case files, stations and GameMode own gameplay state.
UCLASS(ClassGroup=(Wira), meta=(BlueprintSpawnableComponent))
class WIRA_API UWiraDetectiveComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UWiraDetectiveComponent();
    UFUNCTION(BlueprintCallable, Category="Investigation") void Toggle();
    UFUNCTION(BlueprintCallable, Category="Investigation") void SetScanSource(USceneComponent* Source);
    UFUNCTION(BlueprintPure, Category="Investigation") bool IsEnabled() const {return Enabled;}
    UFUNCTION(BlueprintPure, Category="Investigation") AActor* FocusActor() const {return Focus.Get();}
    UFUNCTION(BlueprintPure, Category="Investigation") float AnalysisProgress() const {return Fraction;}
    UFUNCTION(BlueprintPure, Category="Investigation") bool SuspectIdentified() const;
    void ForgetArrested(AActor* Target);
    float FocusAge() const {return FocusedSeconds;}
    float FadeFor(const AActor* A) const;
    float EffectAlpha() const {return Alpha;}
    float Pulse() const {return Enabled?FMath::Clamp(1.f-(GetWorldTime()-StartedPulse)/.68f,0.f,1.f):0.f;}
    float GetWorldTime() const;
    int32 SignalSector() const {return WeakSector;}
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Investigation") bool bUseSignals=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Investigation",meta=(ClampMin="0",ClampMax="5000")) float SignalRangeCm=2250;
    const TArray<FWiraScanMark>& Marks() const {return Visible;}
    FString CaseTitle() const;
    FString CaseSummary() const;
    FString FocusDetail() const;
    FString FocusAction() const;
    void Stop();
    void PlayCue(FName Key,float Pitch=1.f,float Volume=.55f) const;
    virtual void TickComponent(float DT,ELevelTick Type,FActorComponentTickFunction* Fn) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Investigation",meta=(ClampMin=".03",ClampMax=".25")) float ScanInterval=.07f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Investigation",meta=(ClampMin=".1",ClampMax="1")) float FadeSeconds=.28f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Investigation",meta=(ClampMin="0",ClampMax="1")) float FilterStrength=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Investigation",meta=(ClampMin="0",ClampMax="1")) float CueVolume=.75f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Investigation",meta=(ClampMin="200",ClampMax="2400")) float ContactRange=1150;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Investigation",meta=(ClampMin="1",ClampMax="252")) int32 FirstStencil=221;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Investigation") bool bUseOutlines=true;
private:
    void Sample(AWiraGameMode& Mode,const FVector& Eye,const FVector& Forward,float Delta);
    void UpdateVisuals();
    void UpdateOutlines();
    void ResetFocus();
    void RefreshTargets();
    float LastStrength=-1,CacheUntil=0,StartedPulse=0;
    int32 WeakSector=-1;
    int32 LastBase=0;
    bool LastOutline=false;
    TArray<TWeakObjectPtr<class AWiraPuzzleGateway>> Gateways;
    TArray<TWeakObjectPtr<class AWiraEvidencePickup>> Rewards;
    bool Enabled=false,Identified=false;
    float Alpha=0,Elapsed=0,Fraction=0,FocusedSeconds=0;
    TWeakObjectPtr<USceneComponent> Origin;
    TWeakObjectPtr<AActor> Focus,Leaving;
    float LeftAt=-1;
    TArray<FWiraScanMark> Visible;
    TSet<FName> Heard;
    TMap<TWeakObjectPtr<UPrimitiveComponent>,int32> Outlined;
    UPROPERTY(Transient) TObjectPtr<UPostProcessComponent> Lens;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> OutlineMaterial;
};
