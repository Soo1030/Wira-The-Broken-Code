#pragma once
#include "CoreMinimal.h"
#include "Interaction/WiraInteractables.h"
#include "WiraFieldNode.generated.h"

UENUM(BlueprintType)
enum class EWiraScanKind : uint8 { Evidence, Technology, Suspect, Verified };

UENUM(BlueprintType)
enum class EWiraDevice : uint8 { Legacy, Patrol, Uplink, Aid, Grid, Dispatch, Air, Cable, Cargo };

USTRUCT(BlueprintType)
struct FWiraCaseFile
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadOnly) EWiraDevice Device=EWiraDevice::Legacy;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) TObjectPtr<class UStaticMesh> DeviceMesh;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) bool bRequiresVerification=false;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) int32 PuzzleIndex=INDEX_NONE;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FName MountReference;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FVector ScanOffset=FVector(0,0,6);
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FVector ScanExtent=FVector(18,37,27);
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FVector DisplayOffset=FVector(13,0,0);
    UPROPERTY(EditAnywhere,BlueprintReadOnly) TObjectPtr<class UStaticMesh> MovingMesh;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FTransform DamagedPose;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FTransform RestoredPose;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString Fault;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString OfflineLabel;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) FString OnlineLabel;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName EvidenceID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName CaseID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName ObjectiveID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName EnvironmentGroup;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName SuspectID;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FString Title;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FString ShortDescription;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FString Analysis;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FString Report;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FString Completion;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) EWiraScanKind Category=EWiraScanKind::Evidence;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bInspect=true;
    // The mission owns its prerequisites. This flag describes the brief only.
    UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bRequired=false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly,meta=(ClampMin="0.25",ClampMax="5")) float FocusSeconds=.85f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly,meta=(ClampMin="100",ClampMax="3000")) float RangeCm=1150;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bHighlight=true;
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FName ScanSound=TEXT("sfx_ui_navigate");
};

// An in-world case file. Power, discovery and arrest are independent states.
UCLASS()
class WIRA_API AWiraFieldNode : public AActor, public IWiraInteractable
{
    GENERATED_BODY()
public:
    AWiraFieldNode();
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Investigation") FWiraCaseFile File;
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Investigation") TObjectPtr<class AWiraPuzzleGateway> Gateway;
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    bool HasDevice() const {return IsValid(Body);}
    bool DisplayOnline() const {return Online;}
    virtual void OnConstruction(const FTransform& Transform) override;
    void Configure(const FWiraCaseFile& Data, bool Training);
    bool RequiresInspection() const {return File.bInspect && !File.bRequiresVerification;}
    FVector ScanPoint() const {return GetActorTransform().TransformPosition(File.ScanOffset);}
    bool IsResolved() const;
    bool Verify();
    FString Destination() const;
    void Refresh(bool Power,bool Secured);
    bool Discover();
    float VerifiedAt=-1;
    bool IsLogged() const {return Logged;}
    bool IsScanned() const {return Scanned;}
    const FString& Label() const {return File.Title;}
    bool MechanicalState(bool Repaired) const;
    bool MatchesPower(bool Power) const;
    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* Interactor) override;
private:
    void FitDevice();
    void FitMount();
    void PoseMount(float T);
    void Pose(float T);
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Moving;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Dial;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Meter;
    float AnimationTime=0;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Display;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Strip;
    UPROPERTY() TObjectPtr<class UTextRenderComponent> Caption;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Signal;
    UPROPERTY() TObjectPtr<class UMaterialInterface> Palette;
    bool Scanned=false,Logged=false,TrainingNode=false,Online=false,Secure=false;
};
