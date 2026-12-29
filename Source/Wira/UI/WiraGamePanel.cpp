#include "UI/WiraGamePanel.h"
#include "UI/WiraStyle.h"
#include "UI/WiraPlayerController.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Components/Image.h"
#include "Characters/WiraCharacter.h"
#include "Characters/WiraVRCharacter.h"
#include "AI/WiraEnemyCharacter.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraMissionSetup.h"
#include "Game/WiraProgressSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/VerticalBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
namespace
{
    UTextBlock* Label(UWidgetTree* Tree,const TCHAR* Name,const FString& Value,int32 Size=20)
    {
        auto* T=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),FName(Name));
        T->SetText(FText::FromString(Value)); FSlateFontInfo Font=T->GetFont(); Font.Size=Size; T->SetFont(Font);
        T->SetColorAndOpacity(FSlateColor(FLinearColor::White)); T->SetAutoWrapText(true); return T;
    }
}
TSharedRef<SWidget> UWiraGamePanel::RebuildWidget()
{
    if (!WidgetTree) WidgetTree=NewObject<UWidgetTree>(this,TEXT("WidgetTree"));
    if(!bVRPanel && !Cast<AWiraVRCharacter>(GetOwningPlayerPawn()))
    {
        DetachCombat();Segments.Reset();Pips.Reset();VoltageBars.Reset();
        Layers.Reset();Checks.Reset();Goals.Reset();Results.Reset();ResultCodex.Reset();
        PreviousFlags=LastPage=LastMenuScreen=-1;
        bShowingControls=false;
        BuildCampaign();
        return Super::RebuildWidget();
    }
    bVRPanel=true;
    LastMenuScreen=-1;
    bShowingControls=false;
    auto* Root=WidgetTree->ConstructWidget<UOverlay>(); WidgetTree->RootWidget=Root;
    auto* Overlay=WidgetTree->ConstructWidget<UOverlay>();
    VRHUDRoot=Overlay;
    auto* GameplaySlot=Root->AddChildToOverlay(Overlay);
    GameplaySlot->SetHorizontalAlignment(HAlign_Fill);GameplaySlot->SetVerticalAlignment(VAlign_Fill);
    auto* Border=WidgetTree->ConstructWidget<UBorder>(); Border->SetBrushColor(FLinearColor(.015f,.025f,.045f,.85f)); Border->SetPadding(FMargin(18));
    auto* PanelWidth=WidgetTree->ConstructWidget<USizeBox>(); PanelWidth->SetWidthOverride(570); PanelWidth->SetContent(Border);
    auto* OS=Overlay->AddChildToOverlay(PanelWidth); OS->SetHorizontalAlignment(HAlign_Center); OS->SetVerticalAlignment(VAlign_Center);
    auto* Column=WidgetTree->ConstructWidget<UVerticalBox>(); Border->SetContent(Column);
    Title=Label(WidgetTree,TEXT("Title"),TEXT("WIRA: THE BROKEN CODE"),26); Title->SetColorAndOpacity(WiraStyle::Ink(TEXT("65EAFF"))); Column->AddChildToVerticalBox(Title);
    Stats=Label(WidgetTree,TEXT("Stats"),TEXT("")); Column->AddChildToVerticalBox(Stats);
    HealthBar=WidgetTree->ConstructWidget<UProgressBar>(); HealthBar->SetFillColorAndOpacity(FLinearColor(.1f,.9f,.3f,1)); Column->AddChildToVerticalBox(HealthBar);
    Objective=Label(WidgetTree,TEXT("Objective"),TEXT("")); Column->AddChildToVerticalBox(Objective);
    Boss=Label(WidgetTree,TEXT("Boss"),TEXT("")); Column->AddChildToVerticalBox(Boss);
    BossBar=WidgetTree->ConstructWidget<UProgressBar>(); BossBar->SetFillColorAndOpacity(FLinearColor(.9f,.15f,.1f,1)); Column->AddChildToVerticalBox(BossBar);
    Controls=Label(WidgetTree,TEXT("Controls"),TEXT("WASD Move | Shift Sprint | Space Jump\nLMB Stun Gun | E Collect / Arrest\nZ/X Punch | C/V Kick | P Pause | F5 Retry"),16); Column->AddChildToVerticalBox(Controls);
    Notice=Label(WidgetTree,TEXT("Notice"),TEXT(""),17);
    Notice->SetColorAndOpacity(FSlateColor(FLinearColor(.3f,.85f,1.0f)));
    Column->AddChildToVerticalBox(Notice);
    Interaction=Label(WidgetTree,TEXT("Interaction"),TEXT(""),20);
    auto* IS=Overlay->AddChildToOverlay(Interaction); IS->SetHorizontalAlignment(HAlign_Center); IS->SetVerticalAlignment(VAlign_Bottom); IS->SetPadding(FMargin(20,20,20,100));
    Interaction->SetVisibility(ESlateVisibility::HitTestInvisible);
    MenuFrame=WidgetTree->ConstructWidget<USizeBox>(); MenuFrame->SetHeightOverride(454);
    Column->AddChildToVerticalBox(MenuFrame);
    auto* MenuScroll=WidgetTree->ConstructWidget<UScrollBox>(); MenuFrame->SetContent(MenuScroll);
    Buttons=WidgetTree->ConstructWidget<UVerticalBox>(); MenuScroll->AddChild(Buttons);
    auto Button=[&](const TCHAR* Name,const TCHAR* Text,UTextBlock*& Out)
    {
        auto* B=WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),FName(Name));
        FButtonStyle ButtonSkin;
        ButtonSkin.SetNormal(WiraStyle::Brush(TEXT("btn_menu_normal"),20));
        ButtonSkin.SetHovered(WiraStyle::Brush(TEXT("btn_menu_hover"),20));
        ButtonSkin.SetPressed(WiraStyle::Brush(TEXT("btn_menu_pressed"),20));
        ButtonSkin.SetNormalPadding(0).SetPressedPadding(0);
        B->SetStyle(ButtonSkin);
        Out=Label(WidgetTree,*(FString(Name)+TEXT("Label")),Text,17); Out->SetAutoWrapText(false); Out->SetJustification(ETextJustify::Center); B->SetContent(Out);
        auto* Row=WidgetTree->ConstructWidget<USizeBox>(); Row->SetHeightOverride(34); Row->SetContent(B);
        Buttons->AddChildToVerticalBox(Row)->SetPadding(FMargin(0,1)); return B;
    };
    UTextBlock* T=nullptr;
    StartButton=Button(TEXT("StartButton"),TEXT("Resume"),T); StartLabel=T; StartButton->OnClicked.AddDynamic(this,&UWiraGamePanel::Start);
    Button(TEXT("RetryButton"),TEXT("Retry mission"),T)->OnClicked.AddDynamic(this,&UWiraGamePanel::Retry);
    NextButton=Button(TEXT("NextButton"),TEXT("Continue to next level"),T); NextButton->OnClicked.AddDynamic(this,&UWiraGamePanel::Next);DeployText=T;
    Button(TEXT("MainButton"),TEXT("Main menu"),T)->OnClicked.AddDynamic(this,&UWiraGamePanel::MainMenu);
    Button(TEXT("TurnButton"),TEXT("Turn: Snap"),T)->OnClicked.AddDynamic(this,&UWiraGamePanel::TurnSetting); TurnLabel=T;
    ComfortLabels.Reset();
    Button(TEXT("XRWalk"),TEXT("Speed"),T)->OnClicked.AddDynamic(this,&UWiraGamePanel::WalkSetting);ComfortLabels.Add(T);
    Button(TEXT("XRBuzz"),TEXT("Haptics"),T)->OnClicked.AddDynamic(this,&UWiraGamePanel::BuzzSetting);ComfortLabels.Add(T);
    Button(TEXT("XRPunch"),TEXT("Punch"),T)->OnClicked.AddDynamic(this,&UWiraGamePanel::PunchSetting);ComfortLabels.Add(T);
    Button(TEXT("XRSeat"),TEXT("Height"),T)->OnClicked.AddDynamic(this,&UWiraGamePanel::SeatSetting);ComfortLabels.Add(T);
    Button(TEXT("XRAngle"),TEXT("Turn"),T)->OnClicked.AddDynamic(this,&UWiraGamePanel::AngleSetting);ComfortLabels.Add(T);
    Button(TEXT("XRCenter"),TEXT("Recenter position"),T)->OnClicked.AddDynamic(this,&UWiraGamePanel::CenterSetting);
    Button(TEXT("QuitButton"),TEXT("Quit"),T)->OnClicked.AddDynamic(this,&UWiraGamePanel::Quit);
    RenderedMapCount=-1;
    auto* Cross=Label(WidgetTree,TEXT("Aim"),TEXT("+"),20);
    auto* CS=Overlay->AddChildToOverlay(Cross); CS->SetHorizontalAlignment(HAlign_Center); CS->SetVerticalAlignment(VAlign_Center);
    Cross->SetVisibility(ESlateVisibility::Collapsed);

    // Same native title and controls as desktop, rendered in the tracked world widget.
    auto* Scale=WidgetTree->ConstructWidget<UScaleBox>();Scale->SetStretch(EStretch::ScaleToFit);
    VRTitleRoot=Scale;
    auto* TitleSlot=Root->AddChildToOverlay(Scale);
    TitleSlot->SetHorizontalAlignment(HAlign_Fill);TitleSlot->SetVerticalAlignment(VAlign_Fill);
    auto* Size=WidgetTree->ConstructWidget<USizeBox>();Size->SetWidthOverride(1280);Size->SetHeightOverride(720);
    Scale->SetContent(Size);
    auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();Size->SetContent(Canvas);
    auto AddPage=[&](const TCHAR* Name)
    {
        auto* Page=WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),FName(Name));
        auto* Slot=Canvas->AddChildToCanvas(Page);Slot->SetPosition({0,0});Slot->SetSize({1280,720});
        return Page;
    };
    VRTitlePage=AddPage(TEXT("WBP_VRMainMenu"));BuildMainTitle(VRTitlePage,true);
    VRControlsPage=AddPage(TEXT("WBP_VRControls"));BuildMenuControls(VRControlsPage,true);
    RefreshVRMenu();
    return Super::RebuildWidget();
}
void UWiraGamePanel::RefreshVRMenu()
{
    auto* PC=Cast<AWiraPlayerController>(GetOwningPlayer());
    if(!PC || !VRTitleRoot || !VRHUDRoot || !VRTitlePage || !VRControlsPage)return;
    const int32 Screen=PC->GetMenuScreen();
    if(LastMenuScreen!=Screen){LastMenuScreen=Screen;bShowingControls=false;}
    const bool TitleMenu=Screen==2;
    VRHUDRoot->SetVisibility(TitleMenu?ESlateVisibility::Collapsed:ESlateVisibility::SelfHitTestInvisible);
    VRTitleRoot->SetVisibility(TitleMenu?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
    VRTitlePage->SetVisibility(TitleMenu && !bShowingControls?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
    VRControlsPage->SetVisibility(TitleMenu && bShowingControls?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
}
void UWiraGamePanel::NativeTick(const FGeometry& G,float DT)
{
    Super::NativeTick(G,DT);
    if(!Title)
    {
        if(LastPage==0 && ScanFrame && Reticle && HotRing)
        {
            const auto* Officer=Cast<AWiraCharacter>(GetOwningPlayerPawn());
            const auto* Scan=Officer?Officer->GetDetective():nullptr;
            const float Fade=Scan?Scan->EffectAlpha():0;
            ScanFrame->SetOpacity(.82f*Fade);
            Reticle->SetOpacity(.78f*Fade);
            HotRing->SetOpacity(.86f*Fade);
            DistanceTag->SetOpacity(Fade);
            RangeText->SetRenderOpacity(Fade);
        }
        return;
    }
    auto* PC=Cast<AWiraPlayerController>(UGameplayStatics::GetPlayerController(this,0));
    auto* M=Cast<AWiraGameMode>(UGameplayStatics::GetGameMode(this));
    if (!PC || !M) return;
    auto* Player=Cast<AWiraCharacter>(PC->GetPawn());
    const bool Menu=PC->IsMenuOpen();
    SetRenderOpacity(M->IsPuzzleVisitActive()&&!Menu?0.f:1.f);
    Interaction->SetText(!Menu && Player ? Player->GetFocusedInteractionPrompt() : FText::GetEmpty());
    Notice->SetText(M->GetFeedback());
    MenuFrame->SetVisibility(Menu?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    const int32 Screen=PC->GetMenuScreen();
    RefreshVRMenu();
    LevelButtons->SetVisibility(Screen==2 && bShowingControls?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if(Screen!=2) RenderedMapCount=-1;
    if (auto* S=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>(); S && Screen==2 && RenderedMapCount<0)
    {
        const TArray<FString> Maps=S->GetUnlockedMaps();
        if (Maps.Num()!=RenderedMapCount)
        {
            RenderedMapCount=Maps.Num(); LevelButtons->ClearChildren();
            for (const FString& Map:Maps)
            {
                auto* B=WidgetTree->ConstructWidget<UWiraLevelButton>(); B->MapPackage=Map;
                const FString MapLabel=Map.EndsWith(TEXT("/TutorialMap"))?FString(TEXT("Play: Tutorial / practice")):
                    Map.EndsWith(TEXT("/Main"))?FString(TEXT("Play: Level 1 - Main")):
                    Map.EndsWith(TEXT("/Lvl_FirstPerson"))?FString(TEXT("Play: Level 3 - Core Tower")):
                    Map.EndsWith(TEXT("/Lvl2"))?FString(TEXT("Play: Level 2 - Lvl2")):
                    FString(TEXT("Play: "))+FPackageName::GetShortName(Map);
                auto* Text=WidgetTree->ConstructWidget<UTextBlock>();Text->SetText(FText::FromString(MapLabel));
                Text->SetColorAndOpacity(WiraStyle::Ink(TEXT("EAF4FF")));
                auto Font=Text->GetFont();Font.Size=15;Text->SetFont(Font);Text->SetJustification(ETextJustify::Center);
                FButtonStyle Style;
                Style.SetNormal(WiraStyle::Brush(TEXT("btn_menu_normal"),20));
                Style.SetHovered(WiraStyle::Brush(TEXT("btn_menu_hover"),20));
                Style.SetPressed(WiraStyle::Brush(TEXT("btn_menu_pressed"),20));
                Style.SetNormalPadding(0).SetPressedPadding(0);B->SetStyle(Style);
                B->SetContent(Text);B->OnClicked.AddDynamic(B,&UWiraLevelButton::OpenUnlockedMap);
                auto* Row=WidgetTree->ConstructWidget<USizeBox>();Row->SetHeightOverride(44);Row->SetContent(B);
                LevelButtons->AddChildToVerticalBox(Row)->SetPadding(FMargin(0,3));
            }
        }
    }
    const FString Name=M->GetSetup()?M->GetSetup()->MissionTitle.ToString():TEXT("Wira: The Broken Code");
    Title->SetText(FText::FromString(Screen==2?TEXT("MAIN MENU"):Screen==1?TEXT("PAUSED"):M->CampaignWon()?TEXT("GAME COMPLETE"):M->IsMissionComplete()?TEXT("MISSION COMPLETE"):TEXT("MISSION FAILED")));
    Stats->SetText(FText::FromString(FString::Printf(TEXT("HP %.0f/%.0f   %s %d/%d   Cuffs %d/%d"),Player?Player->GetHealth():0,Player?Player->GetMaxHealth():0,*M->GetCollectionLabel().ToString(),M->GetEvidenceCollected(),M->GetEvidenceRequired(),M->GetArrestedCount(),M->GetEnemiesTotal())));
    if(M->IsPracticeMap()) Stats->SetText(FText::FromString(TEXT("WIRA   /   NEO-NUSANTARA")));
    HealthBar->SetPercent(Player?Player->GetHealth()/FMath::Max(1.0f,Player->GetMaxHealth()):0);
    HealthBar->SetFillColorAndOpacity(Player && Player->GetHealth()<=25 ? FLinearColor(1.0f,.2f,.15f) : FLinearColor(.1f,.9f,.3f));
    FString ObjectiveText=M->GetMissionObjective().ToString();
    if (Screen==2 && M->GetSetup()) ObjectiveText=M->GetSetup()->MissionBriefing.ToString();
    if (!Menu && Player && !Player->GetCombatFeedback().IsEmpty()) ObjectiveText+=TEXT("\n")+Player->GetCombatFeedback();
    Objective->SetText(FText::FromString(AWiraVRCharacter::Instructions(ObjectiveText)));
    if (Screen==2 && M->IsPracticeMap()) Objective->SetText(FText::FromString(TEXT("Recover three fragments and upload the evidence at the exit. Choose Tutorial below for free practice.")));
    StartLabel->SetText(FText::FromString(Screen==2?(M->IsPracticeMap()?TEXT("Start Level 1"):TEXT("Start / restart")):M->IsMissionComplete()?TEXT("CONTINUE EXPLORING"):TEXT("Resume")));
    StartButton->SetIsEnabled(Screen==2 || (!M->CampaignWon() && M->GetMissionState()!=EWiraMissionState::Failed));
    NextButton->SetIsEnabled(Screen==3 && !M->CampaignWon() && (M->CanStartFinale() || (M->IsMissionComplete() && M->CanDeploy())));
    DeployText->SetText(FText::FromString(M->CanStartFinale()?TEXT("FINAL ENCOUNTER"):TEXT("NEXT LEVEL")));
    if (auto* S=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>())
    {
        TurnLabel->SetText(FText::FromString(S->UsesSmoothTurn()?TEXT("Turn: Smooth (click for Snap)"):TEXT("Turn: Snap (click for Smooth)")));
        if(ComfortLabels.Num()==5)
        {
            ComfortLabels[0]->SetText(FText::FromString(FString::Printf(TEXT("Walk speed  %.0f cm/s"),S->XRWalk)));
            ComfortLabels[1]->SetText(FText::FromString(FString::Printf(TEXT("Haptics  %.0f%%"),S->XRStrength*100)));
            ComfortLabels[2]->SetText(FText::FromString(FString::Printf(TEXT("Punch threshold  %.0f cm/s"),S->XRSpeed)));
            ComfortLabels[3]->SetText(FText::FromString(S->bSeatedXR?TEXT("Seated   /   +42 cm"):TEXT("Standing   /   Floor")));
            ComfortLabels[4]->SetText(FText::FromString(FString::Printf(TEXT("Snap  %.0f deg    Smooth  %.0f deg/s"),S->XRTurn,2*S->XRTurn)));
        }
        if(VRMenuTurnLabel)VRMenuTurnLabel->SetText(FText::FromString(S->UsesSmoothTurn()?TEXT("TURN: SMOOTH"):TEXT("TURN: SNAP")));
    }
    Controls->SetVisibility(ESlateVisibility::Collapsed);
    Notice->SetVisibility(ESlateVisibility::Collapsed);
    if(auto* B=Cast<UButton>(WidgetTree->FindWidget(TEXT("RetryButton"))))B->SetIsEnabled(!M->CampaignWon());
    if(Menu && Screen!=2)
    {
        // Hide the wrapping SizeBox as well so there are no dead rows in a result panel.
        const bool Pause=Screen==1;
        for(auto* Row:Buttons->GetAllChildren())
        {
            auto* Box=Cast<USizeBox>(Row);
            auto* B=Box?Cast<UButton>(Box->GetContent()):nullptr;
            if(!B)continue;
            const bool Setting=B->GetFName()==TEXT("TurnButton") || B->GetName().StartsWith(TEXT("XR"));
            Row->SetVisibility(B->GetIsEnabled() && (!Setting || Pause)?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
            Box->SetHeightOverride(Pause?35.f:52.f);
        }
        MenuFrame->SetHeightOverride(Pause?454.f:M->CampaignWon()?125.f:280.f);
    }
    FString BossString; float BossHealth=0;
    for(TActorIterator<AWiraEnemyCharacter> It(GetWorld());It;++It)
        if(It->EnemyKind==EWiraEnemyKind::BossVIP && !It->IsDefeated) { BossHealth=It->Health/FMath::Max(1.0f,It->GetMaxHealth()); BossString=FString::Printf(TEXT("BOSS HP %.0f/%.0f | Phase %d"),It->Health,It->GetMaxHealth(),It->GetBossPhase()); break; }
    Boss->SetText(FText::FromString(BossString));
    BossBar->SetVisibility(BossString.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::Visible); BossBar->SetPercent(BossHealth);
}
void UWiraGamePanel::Start() { if(auto* P=Cast<AWiraPlayerController>(UGameplayStatics::GetPlayerController(this,0))) P->ResumeOrStart(); }
void UWiraGamePanel::Retry() { if(auto* P=Cast<AWiraPlayerController>(UGameplayStatics::GetPlayerController(this,0))) P->Retry(); }
void UWiraGamePanel::Next() { if(auto* P=Cast<AWiraPlayerController>(UGameplayStatics::GetPlayerController(this,0))) P->ContinueMission(); }
void UWiraGamePanel::MainMenu() { if(auto* P=Cast<AWiraPlayerController>(UGameplayStatics::GetPlayerController(this,0))) P->ShowMainMenu(); }
void UWiraGamePanel::TurnSetting() { if(auto* P=Cast<AWiraPlayerController>(UGameplayStatics::GetPlayerController(this,0))) P->ToggleTurning(); }
void UWiraGamePanel::Quit() { if(auto* P=Cast<AWiraPlayerController>(UGameplayStatics::GetPlayerController(this,0))) P->QuitGame(); }

void UWiraLevelButton::OpenUnlockedMap()
{
    if (!GetWorld() || !GetWorld()->GetGameInstance()) return;
    auto* S=GetWorld()->GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>();
    if (!S || !S->GetUnlockedMaps().Contains(MapPackage) || !FPackageName::DoesPackageExist(MapPackage)) return;
    S->bSkipStartMenuOnce=true; UGameplayStatics::SetGamePaused(this,false);
    const auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    UGameplayStatics::OpenLevel(this,FName(*MapPackage),true,Mode?Mode->TravelOptions():FString());
}

void UWiraGamePanel::WalkSetting(){if(auto* XR=Cast<AWiraVRCharacter>(GetOwningPlayerPawn()))XR->Comfort(0);}

void UWiraGamePanel::BuzzSetting(){if(auto* XR=Cast<AWiraVRCharacter>(GetOwningPlayerPawn()))XR->Comfort(1);}

void UWiraGamePanel::PunchSetting(){if(auto* XR=Cast<AWiraVRCharacter>(GetOwningPlayerPawn()))XR->Comfort(2);}

void UWiraGamePanel::SeatSetting(){if(auto* XR=Cast<AWiraVRCharacter>(GetOwningPlayerPawn()))XR->Comfort(3);}

void UWiraGamePanel::AngleSetting(){if(auto* XR=Cast<AWiraVRCharacter>(GetOwningPlayerPawn()))XR->Comfort(4);}

void UWiraGamePanel::CenterSetting(){if(auto* XR=Cast<AWiraVRCharacter>(GetOwningPlayerPawn()))XR->Comfort(5);}
