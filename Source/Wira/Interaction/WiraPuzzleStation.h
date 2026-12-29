#pragma once
#include "CoreMinimal.h"
#include "Interaction/WiraInteractables.h"
#include "Game/WiraPuzzleRules.h"
#include "WiraPuzzleStation.generated.h"
class UTextRenderComponent;
class UWidgetComponent;
class AWiraEnemyCharacter;
class AWiraPuzzleGateway;
class UMaterialInterface;
UENUM(BlueprintType)
enum class EWiraPuzzleKind : uint8 { CodeLock=0, Circuit=1, Records=2, Pressure=3, Timing=4, Crane=5, Firewall=6, Memory=7, Integrity=8 };

/** PC world-space panel: aim at a control and press LMB or E. No modal UI or world loads. */
UCLASS()
class WIRA_API AWiraPuzzleStation : public AActor, public IWiraInteractable
{
    GENERATED_BODY()
public:
    AWiraPuzzleStation();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* InteractingActor) override;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Puzzle") EWiraPuzzleKind PuzzleKind=EWiraPuzzleKind::CodeLock;
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Puzzle") TObjectPtr<AWiraEvidencePickup> Reward;
    /** Every listed guard must be arrested. Empty = no area guard requirement. */
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Puzzle") TArray<TObjectPtr<AWiraEnemyCharacter>> Guards;
    /** Half-width of each timing success zone; larger is easier. Default total zone = 32%. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Puzzle", meta=(ClampMin="0.08",ClampMax="0.40")) float TimingWindowHalfWidth=0.16f;
    /** Seconds per memory symbol including its blank gap; 0.6-2.0. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Puzzle", meta=(ClampMin="0.6",ClampMax="2.0")) float MemorySignalSeconds=1.0f;
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Room") TObjectPtr<AWiraPuzzleGateway> SessionGateway;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room") TObjectPtr<UMaterialInterface> PaletteMaterial;
    UFUNCTION(BlueprintCallable, Category="Room") void RefreshRoomStyle();
    bool bTrainingExercise=false;
    bool IsTrainingExercise() const;
    bool CanStartRoomVisit() const;
    bool CanReadRoomClue(AActor* Reader) const { return CanUse(Reader); }
    FText GetRoomNotice() const { return FText::FromString(Notice); }
    const WiraPuzzleRules::State& GuideState() const { return State; }
    uint32 GuideRevision() const { return Revision; }
    FString ClueLine(int32 Index) const;
    void SetDisplayActive(bool Active);
    FString ControlVerb() const;
    int32 FocusedKey() const {return HoverButton;}
    int32 FocusedSign=INDEX_NONE;
    int32 Stroke=INDEX_NONE;
    float StrokeTime=-100;
    bool bStrokeRejected=false;
    bool HasDisplay() const {return Display!=nullptr;}
    void ReleaseRoomReward();
    UFUNCTION(BlueprintPure, Category="Puzzle") bool IsSolved() const { return State.Solved; }
    UFUNCTION(BlueprintPure, Category="Puzzle") bool IsAreaClear() const;
    UFUNCTION(BlueprintCallable, Category="Puzzle") void DiscoverClue(int32 Index);
    UFUNCTION(BlueprintImplementableEvent, Category="Puzzle") void OnPuzzleSolved();
    UFUNCTION(BlueprintImplementableEvent, Category="Puzzle") void OnWrongAnswer();
private:
    UPROPERTY(Transient) TObjectPtr<UWidgetComponent> Display;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Panel;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Title;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Status;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Buttons;
    UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Labels;
    UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Ports;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FrameParts;
    void ApplyRoomStyle();
    WiraPuzzleRules::State State;
    void PanelCue(bool Rejected);
    double NextCueAt=0;
    int32 HoverButton=INDEX_NONE;
    bool bConfigurationValid=false;
    uint32 Revision=0;
    FString Notice;
    void RefreshPanel();
    bool ValidateConfiguration() const;
    int32 ButtonUnderAim(AActor* Interactor) const;
    bool CanUse(AActor* Interactor) const;
    void SubmitAnswer();
    FString RewardName() const;
    void RefreshIndustrialPanel();
    void RefreshCodexPanel();
    void Feedback(const FString& Message) const;
};

/** Readable clue sign. Place three for the CodeLock with indices 0, 1, 2. */
UCLASS()
class WIRA_API AWiraPuzzleClue : public AActor, public IWiraInteractable
{
    GENERATED_BODY()
public:
    AWiraPuzzleClue();
    virtual void BeginPlay() override;
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* InteractingActor) override;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room") TObjectPtr<UMaterialInterface> PaletteMaterial;
    UFUNCTION(BlueprintCallable, Category="Room") void RefreshRoomStyle();
    void SetDisplayActive(bool Active);
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Clue") TObjectPtr<AWiraPuzzleStation> Station;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Clue", meta=(ClampMin="0",ClampMax="2")) int32 ClueIndex=0;
private:
    UPROPERTY(Transient) TObjectPtr<UWidgetComponent> Display;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Board;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Text;
};

/** Campaign console binds to the authored mesh. Legacy maps keep direct travel. */
UCLASS()
class WIRA_API AWiraExitTerminal : public AWiraSecurityTerminal
{
    GENERATED_BODY()
public:
    // Runtime settings leave the serialized BP_WiraExitScreen class layout unchanged.
    float InteractionRange=150.f;
    void Configure(AActor* Console,const FVector& Face,const FVector& Out);
    void SetUnlocked(bool Ready);
    void ShowStatus(bool Visible);
    bool OwnsSurface(AActor* Hit) const { return Hit==this || (Hit && Surface.Get()==Hit); }
    FVector AimPoint() const { return ScreenPoint; }
    bool IsUnlocked() const { return bUnlocked; }
    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(AActor* InteractingActor) override;
private:
    TWeakObjectPtr<AActor> Surface;
    FVector ScreenPoint=FVector::ZeroVector;
    TWeakObjectPtr<class UPointLightComponent> StatusLamp;
    TWeakObjectPtr<class UTextRenderComponent> StatusLabel;
    bool bUnlocked=false;
};
