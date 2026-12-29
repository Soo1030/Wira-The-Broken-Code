#pragma once
#include "CoreMinimal.h"
#include "Characters/WiraCharacter.h"
#include "Game/WiraMissionRules.h"
#include "WiraVRCharacter.generated.h"
class UMotionControllerComponent;
class UTextRenderComponent;
class AWiraPuzzleGateway;
class UWiraRoomHUD;
class USkeletalMeshComponent;
class UWiraProgressSubsystem;
class UWidgetComponent;
class UWidgetInteractionComponent;
class USceneComponent;
class UStaticMeshComponent;
class UMaterialInterface;
enum class EWidgetBlendMode : uint8;
/** Optional first-person VR adapter. Select this pawn in a VR child GameMode. */
UCLASS()
class WIRA_API AWiraVRCharacter : public AWiraCharacter
{
    GENERATED_BODY()
public:
    AWiraVRCharacter();
    void PulseHand(bool bLeft,float Strength);
    virtual AActor* FindInteractionTarget(FHitResult* Contact=nullptr) const override;
    virtual void GetActorEyesViewPoint(FVector& Location,FRotator& Rotation) const override;
    bool CanScanFromHand() const;
    void SetChamber(AWiraPuzzleGateway* Room,UWiraRoomHUD* RoomHUD);
    void AlignAfterTravel();
    void Comfort(int32 Option);
    void RecenterXR();
    static FString Instructions(FString Text);
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="VR") TObjectPtr<UMotionControllerComponent> LeftAim;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="VR") TObjectPtr<USkeletalMeshComponent> LeftGlove;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="VR") TObjectPtr<USkeletalMeshComponent> RightGlove;
    UFUNCTION(BlueprintPure,Category="VR") bool IsHeadBlocked() const { return bHeadBlocked; }
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="VR") TObjectPtr<USceneComponent> VROrigin;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="VR") TObjectPtr<UMotionControllerComponent> LeftHand;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="VR") TObjectPtr<UMotionControllerComponent> RightHand;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="VR") TObjectPtr<UMotionControllerComponent> RightAim;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="VR") TObjectPtr<UWidgetComponent> VRPanel;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="VR") TObjectPtr<UWidgetInteractionComponent> WidgetPointer;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="VR",meta=(ClampMin="30")) float PunchSpeedThreshold=120;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="VR",meta=(ClampMin="1")) float SnapTurnDegrees=30;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="VR",meta=(ClampMin="1")) float SmoothTurnDegreesPerSecond=60;
protected:
    virtual void BeginPlay() override;
    // Keep the HMD camera on VROrigin; never apply desktop attachment or mouse rotation.
    virtual void ConfigureDesktopFirstPerson() override {}
    virtual void Tick(float DT) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual FRotator MovementRotation() const override;
private:
    friend class FWiraXRProbe;
    friend class FWiraXRFlow;
    enum class EContext : uint8 { Blocked, Menu, Equipment, Chamber, Detective, Unarmed, Armed, Cinema };
    EContext Context() const;
    void InitTools();
    void UpdateTools(float DT);
    void UpdateDisplay();
    void SetPose(bool Left,float DT);
    bool Live(const UMotionControllerComponent* Source) const;
    bool ClearTo(const FVector& To) const;
    void Observe();
    void Inspect();
    void Equipment();
    void VirtualKick();
    void SprintDown();
    void SprintUp();
    void JumpDown();
    void JumpUp();
    void FingerL(float V);
    void FingerR(float V);
    void Squeeze(bool Left,float V);
    bool TryReach(bool Left);
    void DrawPointer(UStaticMeshComponent* Line,const FVector& A,const FVector& B);
    int32 PointedOption() const;
    bool bSelector=false,bPressedMenu=false,bWasMenu=false,bSprint=false,bCinema=false;
    bool bSupported=false,bSimulated=false,bSimLeft=false,bSimRight=false;
    float WalkRate=220,StrengthScale=1,SeatedOffset=0,NextStatus=0,Recoil=0;
    double HapticScaleTime=0;
    FVector InitialPosition=FVector::ZeroVector,LastPunchOrigin=FVector::ZeroVector;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ScanRay;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Stunner;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Bullpup;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> KickArc;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PadBack;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Wrist;
    UPROPERTY() TObjectPtr<UTextRenderComponent> TargetInfo;
    UPROPERTY() TObjectPtr<UTextRenderComponent> EquipmentLabel;
    UPROPERTY() TObjectPtr<UTextRenderComponent> PadText;
    UPROPERTY() TObjectPtr<UWidgetComponent> ChamberHUD;
    TWeakObjectPtr<AWiraPuzzleGateway> Chamber;
    FVector GunMuzzle=FVector::ZeroVector;
    FRotator GunAim=FRotator::ZeroRotator;
    struct FHandState { FVector Previous=FVector::ZeroVector; bool Valid=false; WiraRules::SwingGate Gate; float Grip=0,HapticEnd=0,Trigger=0; bool bHold=false; FVector First=FVector::ZeroVector; };
    FHandState LeftState,RightState;
    bool bHeadBlocked=false,bSnapReady=true;
    bool bMenuWidgetCreated=false;
    bool bTitlePanelActive=false;
    double TitleRefreshAt=0;
    EWidgetBlendMode OriginalWidgetBlend;
    UPROPERTY() TObjectPtr<UMaterialInterface> OriginalWidgetMaterial;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> MenuAimBeam;
    void MoveVRForward(float Value);
    void MoveVRRight(float Value);
    void TurnVR(float Value);
    void LeftGrip(float Value);
    void RightGrip(float Value);
    void TraceMenuRay();
    void TriggerPressed();
    void TriggerReleased();
    void TickHand(UMotionControllerComponent* Hand,FHandState& State,bool bLeft,float DT);
    void UpdateRoomScale();
};
