#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "WiraGamePanel.generated.h"
class UTextBlock;
class UVerticalBox;
class UProgressBar;
class USizeBox;
class UCanvasPanel;
class UImage;
UCLASS()
class WIRA_API UWiraMenuButton : public UButton
{
    GENERATED_BODY()
public:
    void StyleButton(UTextBlock* Text,const FString& Tone);
private:
    UPROPERTY() TObjectPtr<UTextBlock> Caption;
    UFUNCTION() void Hover();
    UFUNCTION() void Pressed();
    UFUNCTION() void Released();
    UFUNCTION() void Click();
};
UCLASS()
class WIRA_API UWiraLevelButton : public UButton
{
    GENERATED_BODY()
public:
    FString MapPackage;
    UFUNCTION() void OpenUnlockedMap();
};
/** Native clickable menu and shared desktop/world-space VR HUD. Replace visuals in a child widget if desired. */
UCLASS()
class WIRA_API UWiraGamePanel : public UUserWidget
{
    GENERATED_BODY()
public:
    void RefreshCampaign();
    void SetVRPanelMode() { bVRPanel=true; }
    void RefreshGuidance();
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeTick(const FGeometry& Geometry,float DT) override;
private:
    void BuildCampaign();
    void BuildVisor(UCanvasPanel* Page);
    void UpdateVitals(class AWiraCharacter* Player);
    void DetachCombat();
    virtual void NativeDestruct() override;
    UFUNCTION() void Impact(float Damage,FVector Incoming);
    UFUNCTION() void Voltage(int32 Stacks,float Seconds);
    TWeakObjectPtr<class UWiraCombatComponent> Observed;
    UPROPERTY() TArray<TObjectPtr<UImage>> Segments;
    UPROPERTY() TArray<TObjectPtr<UImage>> Pips;
    UPROPERTY() TArray<TObjectPtr<UImage>> VoltageBars;
    UPROPERTY() TObjectPtr<UImage> Reticle;
    UPROPERTY() TObjectPtr<UImage> HotRing;
    UPROPERTY() TObjectPtr<UImage> ScanFrame;
    UPROPERTY() TObjectPtr<UImage> DamageArc;
    UPROPERTY() TObjectPtr<UImage> DistanceTag;
    UPROPERTY() TObjectPtr<UImage> TerminalIcon;
    UPROPERTY() TObjectPtr<UImage> Banner;
    UPROPERTY() TObjectPtr<UImage> WeaponImage;
    UPROPERTY() TObjectPtr<UCanvasPanel> FistArt;
    UPROPERTY() TObjectPtr<UCanvasPanel> RifleArt;
    UPROPERTY() TObjectPtr<UCanvasPanel> LocationCard;
    UPROPERTY() TObjectPtr<UCanvasPanel> ObjectivesCard;
    UPROPERTY() TObjectPtr<UTextBlock> RangeText;
    UPROPERTY() TObjectPtr<UTextBlock> ModeText;
    UPROPERTY() TObjectPtr<UTextBlock> District;
    UPROPERTY() TObjectPtr<UTextBlock> Vitals;
    UPROPERTY() TObjectPtr<UTextBlock> VoltageText;
    UPROPERTY() TObjectPtr<UTextBlock> Loadout;
    UPROPERTY() TObjectPtr<UTextBlock> LoadoutType;
    UPROPERTY() TObjectPtr<UTextBlock> Threat;
    UPROPERTY() TObjectPtr<UTextBlock> BossStatus;
    UPROPERTY() TObjectPtr<UTextBlock> BossTask;
    float HitUntil=0,SignalUntil=0;
    FVector DamageBearing=FVector::ZeroVector;
    FString Signal;
    bool HadContact=false,LostContact=false;
    int32 PreviousHP=-1,PreviousWeapon=-1;
    void BuildMainTitle(UCanvasPanel* Page,bool VR);
    void BuildMenuControls(UCanvasPanel* Page,bool VR);
    void RefreshVRMenu();
    UFUNCTION() void Help();
    UFUNCTION() void CloseHelp();
    bool bVRPanel=false;
    bool bShowingControls=false;
    int32 LastMenuScreen=-1;
    UPROPERTY() TObjectPtr<UWidget> VRHUDRoot;
    UPROPERTY() TObjectPtr<UWidget> VRTitleRoot;
    UPROPERTY() TObjectPtr<UCanvasPanel> VRTitlePage;
    UPROPERTY() TObjectPtr<UCanvasPanel> VRControlsPage;
    UPROPERTY() TObjectPtr<UTextBlock> VRMenuTurnLabel;
    UPROPERTY() TArray<TObjectPtr<UCanvasPanel>> Layers;
    UPROPERTY() TArray<TObjectPtr<UImage>> Checks;
    UPROPERTY() TArray<TObjectPtr<UTextBlock>> Goals;
    UPROPERTY() TArray<TObjectPtr<UTextBlock>> Results;
    UPROPERTY() TArray<TObjectPtr<UTextBlock>> ResultCodex;
    UPROPERTY() TObjectPtr<UTextBlock> LevelLine;
    UPROPERTY() TObjectPtr<UTextBlock> PausedLevel;
    UPROPERTY() TObjectPtr<UTextBlock> HealthNumber;
    UPROPERTY() TObjectPtr<UTextBlock> CodexLabel;
    UPROPERTY() TObjectPtr<UTextBlock> CodexValue;
    UPROPERTY() TObjectPtr<UTextBlock> ArrestLabel;
    UPROPERTY() TObjectPtr<UImage> ArrestIcon;
    UPROPERTY() TObjectPtr<UTextBlock> ArrestValue;
    UPROPERTY() TObjectPtr<UTextBlock> Direction;
    UPROPERTY() TObjectPtr<UCanvasPanel> CaseCard;
    UPROPERTY() TObjectPtr<UTextBlock> CaseName;
    UPROPERTY() TObjectPtr<UTextBlock> CaseProgress;
    UPROPERTY() TObjectPtr<UTextBlock> ScanSubject;
    UPROPERTY() TObjectPtr<UTextBlock> ScanDetail;
    UPROPERTY() TObjectPtr<UTextBlock> ScanAction;
    UPROPERTY() TObjectPtr<UImage> CodexIcon;
    UPROPERTY() TObjectPtr<UImage> PromptIcon;
    UPROPERTY() TObjectPtr<UImage> PromptRing;
    UPROPERTY() TObjectPtr<UImage> BossFrame;
    int32 LastPage=-1;
    int32 PreviousFlags=-1;
    UPROPERTY() TObjectPtr<UProgressBar> HealthBar;
    UPROPERTY() TObjectPtr<UProgressBar> BossBar;
    UPROPERTY() TObjectPtr<UTextBlock> Title;
    UPROPERTY() TObjectPtr<UTextBlock> Stats;
    UPROPERTY() TObjectPtr<UTextBlock> Objective;
    UPROPERTY() TObjectPtr<UTextBlock> Boss;
    UPROPERTY() TObjectPtr<UTextBlock> TurnLabel;
    UPROPERTY() TObjectPtr<UTextBlock> StartLabel;
    UPROPERTY() TObjectPtr<UTextBlock> Controls;
    UPROPERTY() TObjectPtr<UTextBlock> Interaction;
    UPROPERTY() TObjectPtr<UTextBlock> Notice;
    UPROPERTY() TObjectPtr<UVerticalBox> Buttons;
    UPROPERTY() TObjectPtr<UVerticalBox> LevelButtons;
    UPROPERTY() TObjectPtr<USizeBox> MenuFrame;
    int32 RenderedMapCount=-1;
    UPROPERTY() TObjectPtr<UButton> StartButton;
    UPROPERTY() TObjectPtr<UButton> NextButton;
    UFUNCTION() void Start();
    UFUNCTION() void Retry();
    UFUNCTION() void Next();
    UFUNCTION() void MainMenu();
    UFUNCTION() void TurnSetting();
    UFUNCTION() void WalkSetting();
    UFUNCTION() void BuzzSetting();
    UFUNCTION() void PunchSetting();
    UFUNCTION() void SeatSetting();
    UFUNCTION() void AngleSetting();
    UFUNCTION() void CenterSetting();
    UPROPERTY() TArray<TObjectPtr<UTextBlock>> ComfortLabels;
    UPROPERTY() TObjectPtr<UTextBlock> DeployText;
    UFUNCTION() void Quit();
};
