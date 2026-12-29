#include "UI/WiraGamePanel.h"
#include "UI/WiraPlayerController.h"
#include "Characters/WiraCharacter.h"
#include "AI/WiraEnemyCharacter.h"
#include "Combat/WiraCombatComponent.h"
#include "Game/WiraMissionSetup.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraMedia.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Interaction/WiraFieldNode.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/VerticalBox.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "UI/WiraStyle.h"

using namespace WiraStyle;
void UWiraMenuButton::Pressed(){Caption->SetColorAndOpacity(Ink(TEXT("0D1218")));}
void UWiraMenuButton::Released(){Caption->SetColorAndOpacity(Ink(TEXT("EAF4FF")));}
void UWiraMenuButton::Hover(){WiraMedia::Play(this,TEXT("sfx_ui_hover"),.25f);}
void UWiraMenuButton::Click(){WiraMedia::Play(this,TEXT("sfx_ui_click"),.4f);}
void UWiraMenuButton::StyleButton(UTextBlock* Text,const FString& Tone)
{
    Caption=Text;
    const FString Prefix=TEXT("btn_menu_")+Tone;
    FButtonStyle Look;
    Look.SetNormal(Brush(Prefix+TEXT("normal"),20));
    Look.SetHovered(Brush(Prefix+TEXT("hover"),20));
    Look.SetPressed(Brush(Prefix+TEXT("pressed"),20));
    Look.SetDisabled(Brush(Prefix+TEXT("normal"),20));
    Look.SetNormalPadding(0).SetPressedPadding(0);
    SetStyle(Look);
    SetContent(Caption);
    OnPressed.AddDynamic(this,&UWiraMenuButton::Pressed);
    OnReleased.AddDynamic(this,&UWiraMenuButton::Released);
    OnHovered.AddDynamic(this,&UWiraMenuButton::Hover);
    OnClicked.AddDynamic(this,&UWiraMenuButton::Click);
}
namespace
{
void PlaceMenu(UCanvasPanel* Parent,UWidget* Widget,float X,float Y,float Width,float Height)
{
    auto* Slot=Parent->AddChildToCanvas(Widget);
    Slot->SetPosition({X,Y});
    Slot->SetSize({Width,Height});
}
}
void UWiraGamePanel::BuildMainTitle(UCanvasPanel* Page,bool VR)
{
    auto* Cover=WidgetTree->ConstructWidget<UImage>();
    Cover->SetBrush(Brush(TEXT("T_MenuCover")));
    Cover->SetVisibility(ESlateVisibility::HitTestInvisible);
    PlaceMenu(Page,Cover,0,0,1280,720);

    auto* Frame=WidgetTree->ConstructWidget<UImage>();
    Frame->SetBrush(Brush(TEXT("menu_panel_bg"),VR?0.f:48.f));
    Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
    PlaceMenu(Page,Frame,112,366,435,344);

    auto Button=[&](const TCHAR* Caption,float Y)
    {
        auto* B=WidgetTree->ConstructWidget<UWiraMenuButton>();
        auto* T=WidgetTree->ConstructWidget<UTextBlock>();
        T->SetText(FText::FromString(Caption));
        T->SetColorAndOpacity(Ink(TEXT("EAF4FF")));
        auto Font=T->GetFont();Font.Size=22;Font.TypefaceFontName=TEXT("Bold");Font.LetterSpacing=35;
        T->SetFont(Font);
        T->SetJustification(ETextJustify::Center);
        B->StyleButton(T,TEXT(""));
        if(VR)
        {
            // The title button textures already match this aspect ratio.
            FButtonStyle Style=B->GetStyle();
            Style.SetNormal(Brush(TEXT("btn_menu_normal")));
            Style.SetHovered(Brush(TEXT("btn_menu_hover")));
            Style.SetPressed(Brush(TEXT("btn_menu_pressed")));
            Style.SetDisabled(Brush(TEXT("btn_menu_normal")));
            B->SetStyle(Style);
        }
        PlaceMenu(Page,B,158,Y,344,68);
        return B;
    };
    Button(TEXT("START"),404)->OnClicked.AddDynamic(this,&UWiraGamePanel::Start);
    Button(TEXT("CONTROLS"),488)->OnClicked.AddDynamic(this,&UWiraGamePanel::Help);
    Button(TEXT("QUIT"),572)->OnClicked.AddDynamic(this,&UWiraGamePanel::Quit);
    auto* Prompt=WidgetTree->ConstructWidget<UTextBlock>();
    Prompt->SetText(FText::FromString(VR?TEXT("Point with controller · Trigger to select"):TEXT("Point with mouse · Click to select")));
    Prompt->SetColorAndOpacity(Ink(TEXT("D4E5F2")));
    auto Font=Prompt->GetFont();Font.Size=13;Prompt->SetFont(Font);
    Prompt->SetJustification(ETextJustify::Center);
    Prompt->SetVisibility(ESlateVisibility::HitTestInvisible);
    PlaceMenu(Page,Prompt,140,657,380,24);
}
void UWiraGamePanel::BuildMenuControls(UCanvasPanel* Page,bool VR)
{
    auto* Cover=WidgetTree->ConstructWidget<UImage>();
    Cover->SetBrush(Brush(TEXT("T_MenuCover")));
    Cover->SetColorAndOpacity(FLinearColor(.19f,.22f,.27f,1));
    Cover->SetVisibility(ESlateVisibility::HitTestInvisible);
    PlaceMenu(Page,Cover,0,0,1280,720);

    auto* Frame=WidgetTree->ConstructWidget<UImage>();
    Frame->SetBrush(Brush(TEXT("menu_panel_bg"),48));
    Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
    PlaceMenu(Page,Frame,210,80,860,560);

    auto Text=[&](const FString& Caption,float X,float Y,float W,float H,int32 FontSize,bool Center)
    {
        auto* Label=WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetText(FText::FromString(Caption));
        Label->SetColorAndOpacity(Ink(TEXT("EAF4FF")));
        auto Font=Label->GetFont();Font.Size=FontSize;Font.TypefaceFontName=FontSize>=24?TEXT("Bold"):TEXT("Regular");Label->SetFont(Font);
        Label->SetJustification(Center?ETextJustify::Center:ETextJustify::Left);
        Label->SetAutoWrapText(true);
        Label->SetVisibility(ESlateVisibility::HitTestInvisible);
        PlaceMenu(Page,Label,X,Y,W,H);
        return Label;
    };
    Text(VR?TEXT("VR CONTROLS"):TEXT("PC CONTROLS"),270,115,740,54,34,true);
    if(VR)
    {
        Text(TEXT("L stick  Move / click Sprint\nR stick  Turn / click Jump\nX  Scanner    Y  Pause\nLT  Inspect / use / cuff\nRT  Fire / select\nGrip  Reach / unarmed punch\nA  Kick    B  Equipment\nPuzzle   X Hint / B Return"),265,198,414,300,19,false);
        Text(TEXT("TURNING & UNLOCKED LEVELS"),704,185,319,46,15,true);
        auto* Turn=WidgetTree->ConstructWidget<UWiraMenuButton>();
        VRMenuTurnLabel=WidgetTree->ConstructWidget<UTextBlock>();
        VRMenuTurnLabel->SetText(FText::FromString(TEXT("TURN: SNAP")));
        VRMenuTurnLabel->SetColorAndOpacity(Ink(TEXT("EAF4FF")));
        Turn->StyleButton(VRMenuTurnLabel,TEXT(""));
        Turn->OnClicked.AddDynamic(this,&UWiraGamePanel::TurnSetting);
        PlaceMenu(Page,Turn,710,241,300,52);
        LevelButtons=WidgetTree->ConstructWidget<UVerticalBox>();
        PlaceMenu(Page,LevelButtons,710,310,300,175);
    }
    else
    {
        Text(TEXT("WASD   Move     Shift   Sprint     Space   Jump\nMouse   Look     E   Interact / Arrest     F   Kick\nR   Detective Mode     H   Hint     Q   Return from puzzle\nLMB / E   Operate focused puzzle controls\n0   Fists  LMB / RMB punch     1   Stun  LMB fire / RMB aim\nP   Pause     F5   Retry mission"),295,220,690,290,19,false);
    }
    auto* Back=WidgetTree->ConstructWidget<UWiraMenuButton>();
    auto* Caption=WidgetTree->ConstructWidget<UTextBlock>();
    Caption->SetText(FText::FromString(TEXT("BACK")));
    Caption->SetColorAndOpacity(Ink(TEXT("EAF4FF")));
    auto Font=Caption->GetFont();Font.Size=20;Font.TypefaceFontName=TEXT("Bold");Caption->SetFont(Font);
    Caption->SetJustification(ETextJustify::Center);
    Back->StyleButton(Caption,TEXT(""));
    Back->OnClicked.AddDynamic(this,&UWiraGamePanel::CloseHelp);
    PlaceMenu(Page,Back,465,548,350,62);
}
void UWiraGamePanel::BuildCampaign()
{
    auto* Scale=WidgetTree->ConstructWidget<UScaleBox>();
    WidgetTree->RootWidget=Scale;
    Scale->SetStretch(EStretch::ScaleToFit);
    auto* Size=WidgetTree->ConstructWidget<USizeBox>();
    Size->SetWidthOverride(1280); Size->SetHeightOverride(720);
    Scale->SetContent(Size);
    auto* Root=WidgetTree->ConstructWidget<UCanvasPanel>();
    Size->SetContent(Root);
    auto Put=[](UCanvasPanel* Parent,UWidget* W,float X,float Y,float Width,float Height)
    {
        auto* S=Parent->AddChildToCanvas(W);
        S->SetPosition({X,Y}); S->SetSize({Width,Height});
    };
    auto Layer=[&](const TCHAR* Name)
    {
        auto* C=WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),FName(Name));
        Put(Root,C,0,0,1280,720); Layers.Add(C);return C;
    };
    auto* Page=Layer(TEXT("WBP_HUD"));
    auto Art=[&](const FString& Name,float X,float Y,float W,float H,float Edge=0.f)
    {
        auto* A=WidgetTree->ConstructWidget<UImage>();
        A->SetBrush(Brush(Name,Edge));Put(Page,A,X,Y,W,H);return A;
    };
    const TCHAR *White=TEXT("EAF4FF"),*Blue=TEXT("3DA9FF"),*Gold=TEXT("F5C542"),*Dim=TEXT("9FB3C8"),*Red=TEXT("FF5A5A");
    auto Txt=[&](const FString& Str,float X,float Y,float W,float H,int PX,const TCHAR* Color,bool Left=false)
    {
        auto* Text=WidgetTree->ConstructWidget<UTextBlock>();
        Text->SetText(FText::FromString(Str));Text->SetColorAndOpacity(Ink(Color));
        auto Font=Text->GetFont();Font.Size=FMath::RoundToInt(PX*.75f);
        Font.TypefaceFontName=PX>=18?TEXT("Bold"):TEXT("Regular");
        Text->SetFont(Font);Text->SetJustification(Left?ETextJustify::Left:ETextJustify::Center);
        Text->SetAutoWrapText(true);
        if(W>0)Put(Page,Text,X,Y,W,H);
        return Text;
    };
    auto Btn=[&](const TCHAR* Caption,float X,float Y,const TCHAR* Tone=TEXT(""),bool Compact=false)
    {
        auto* B=WidgetTree->ConstructWidget<UWiraMenuButton>();
        auto* T=Txt(Caption,0,0,0,0,Compact?20:22,White);
        auto F=T->GetFont(); F.LetterSpacing=60;T->SetFont(F);T->SetAutoWrapText(false);
        B->StyleButton(T,Tone);
        Put(Page,B,X,Y,Compact?290:360,Compact?64:68);return B;
    };
    BuildVisor(Page);
    // Keep case text in the gameplay page so it follows the same safe area and menu visibility.
    CaseCard=WidgetTree->ConstructWidget<UCanvasPanel>();
    Put(Page,CaseCard,22,22,406,72);
    Page=CaseCard;
    Art(TEXT("objective_panel_bg"),0,0,406,72,18)->SetOpacity(.82f);
    const TCHAR* Cyan=TEXT("70EEFF");
    Txt(TEXT("WIRA  //  DETECTIVE"),18,12,185,22,16,Cyan,true);
    Txt(TEXT("[R] EXIT"),316,12,80,22,14,White);
    CaseName=Txt(TEXT(""),193,12,121,22,13,White,true);
    CaseProgress=Txt(TEXT(""),18,35,369,22,15,TEXT("B9D0EB"),true);
    ScanSubject=Txt(TEXT(""),18,79,398,23,17,Gold,true);
    ScanDetail=Txt(TEXT(""),18,104,397,41,15,White,true);
    ScanAction=Txt(TEXT(""),18,148,397,42,15,Cyan,true);
    CaseCard->SetVisibility(ESlateVisibility::Collapsed);

    Page=Layer(TEXT("WBP_Pause"));
    Art(TEXT("menu_panel_bg"),410,80,460,560,48);
    Txt(TEXT("PAUSED"),445,117,390,58,40,White);
    PausedLevel=Txt(TEXT(""),436,172,408,26,15,Blue);
    Stats=Txt(TEXT(""),438,217,404,50,20,White);
    Btn(TEXT("RESUME"),460,285)->OnClicked.AddDynamic(this,&UWiraGamePanel::Start);
    Btn(TEXT("RESTART"),460,365)->OnClicked.AddDynamic(this,&UWiraGamePanel::Retry);
    Btn(TEXT("CONTROLS"),460,445)->OnClicked.AddDynamic(this,&UWiraGamePanel::Help);
    Btn(TEXT("MAIN MENU"),460,525)->OnClicked.AddDynamic(this,&UWiraGamePanel::MainMenu);
    Page=Layer(TEXT("WBP_MainMenu"));
    BuildMainTitle(Page,false);
    for(int i=0;i<2;i++)
    {
        Page=Layer(i?TEXT("WBP_MissionFailed"):TEXT("WBP_MissionComplete"));
        Art(i?TEXT("menu_panel_fail_bg"):TEXT("menu_panel_gold_bg"),i?260:280,i?190:170,i?760:720,i?340:455,48);
        Txt(i?TEXT("MISSION FAILED"):TEXT("MISSION COMPLETE"),320,222,640,65,48,i?Red:Gold);
        Results.Add(Txt(TEXT(""),320,290,640,40,16,i?White:Blue));
        Txt(TEXT("ARRESTED"),321,351,213,26,14,Dim);
        Txt(i?TEXT("TIME SURVIVED"):TEXT("TIME"),534,351,212,26,14,Dim);
        ResultCodex.Add(Txt(TEXT("CODEX"),746,351,213,26,14,Dim));
        for(int j=0;j<3;j++)Results.Add(Txt(TEXT(""),321+j*213,380,213,50,31,j==1?Blue:j==2?Gold:White));
        Btn(TEXT("MAIN MENU"),335,i?450:456,i?TEXT("red_"):TEXT(""),true)->OnClicked.AddDynamic(this,&UWiraGamePanel::MainMenu);
        if(i)Btn(TEXT("RETRY"),655,450,TEXT("red_"),true)->OnClicked.AddDynamic(this,&UWiraGamePanel::Retry);
        else
        {
            Btn(TEXT("CONTINUE EXPLORING"),495,528,TEXT(""),true)->OnClicked.AddDynamic(this,&UWiraGamePanel::Start);
            auto* Mission=GetWorld()->GetAuthGameMode<AWiraGameMode>();
            NextButton=Btn(Mission && Mission->CampaignStage()==3?TEXT("FINAL ENCOUNTER"):TEXT("NEXT LEVEL"),655,456,TEXT("gold_"),true);
            NextButton->OnClicked.AddDynamic(this,&UWiraGamePanel::Next);
        }
    }
    Page=Layer(TEXT("WBP_Controls"));
    BuildMenuControls(Page,false);
    Page=Layer(TEXT("WBP_CampaignWon"));
    Art(TEXT("menu_panel_gold_bg"),198,91,884,538,48);
    Txt(TEXT("W I R A    /    C Y B E R   P O L I C E"),275,147,730,26,16,Blue);
    Txt(TEXT("GAME COMPLETE"),249,186,782,72,54,Gold);
    Txt(TEXT("Core Codex restored. Neo-Nusantara secured."),246,269,788,42,25,White);
    Txt(TEXT("KEDAULATAN UNDANG-UNDANG    /    RULE OF LAW"),237,332,806,32,19,Gold);
    Txt(TEXT("Wira protected the evidence and brought the suspects to justice."),228,374,824,34,18,White);
    Btn(TEXT("MAIN MENU"),335,442,TEXT("gold_"),true)->OnClicked.AddDynamic(this,&UWiraGamePanel::MainMenu);
    Btn(TEXT("QUIT"),655,442,TEXT(""),true)->OnClicked.AddDynamic(this,&UWiraGamePanel::Quit);
    Txt(TEXT("2017 Suzuki GSX-R 600 by dragos12_  /  CC BY 4.0  /  adapted for Wira"),243,556,794,24,14,Dim);
    RefreshCampaign();
}
void UWiraGamePanel::Help()
{
    bShowingControls=true;
    WiraMedia::Play(this,TEXT("sfx_ui_navigate"));
    if(bVRPanel)RefreshVRMenu();else RefreshCampaign();
}
void UWiraGamePanel::CloseHelp()
{
    bShowingControls=false;
    WiraMedia::Play(this,TEXT("sfx_ui_navigate"));
    if(bVRPanel)RefreshVRMenu();else RefreshCampaign();
}

void UWiraGamePanel::RefreshCampaign()
{
    auto* PC=Cast<AWiraPlayerController>(GetOwningPlayer());
    auto* M=GetWorld()?GetWorld()->GetAuthGameMode<AWiraGameMode>():nullptr;
    auto* P=Cast<AWiraCharacter>(GetOwningPlayerPawn());
    if(!PC || !M || !P || Layers.Num()!=7)return;
    int32 Page=PC->GetMenuScreen();
    if(LastMenuScreen!=Page){LastMenuScreen=Page;bShowingControls=false;}
    if(bShowingControls && (Page==1 || Page==2))Page=5;
    if(Page==3 && M->CampaignWon())Page=6;
    if(Page==3 && !M->IsMissionComplete())Page=4;
    if(Page==0 && M->IsPuzzleVisitActive())Page=-2;
    if(LastPage!=Page)
    {
        for(int32 I=0;I<Layers.Num();++I)
            Layers[I]->SetVisibility(I!=Page?ESlateVisibility::Collapsed:I==0?ESlateVisibility::HitTestInvisible:ESlateVisibility::SelfHitTestInvisible);
        LastPage=Page;
    }
    if(Page==2 || Page>=5 || Page<0)return;
    auto Show=[](UWidget* W,bool Visible)
    { W->SetVisibility(Visible?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed); };
    auto Update=[](UTextBlock* T,const FString& Value)
    { if(T->GetText().ToString()!=Value)T->SetText(FText::FromString(Value)); };
    const bool IsBoss=M->IsFinale() || (M->GetSetup() && M->GetSetup()->bBossMission);
    const FString Level=M->GetSetup()?M->GetSetup()->MissionTitle.ToString():TEXT("WIRA");
    const bool Training=M->CampaignStage()==0;
    const auto Ratio=[](int32 N,int32 Total){return FString::Printf(TEXT("%d/%d"),N,Total);};
    const FString Arrest=IsBoss?FString():Ratio(M->GetArrestedCount(),M->RequiredArrests());
    const FString Codex=Ratio(M->GetEvidenceCollected(),M->GetEvidenceRequired());
    if(Page==1)
    {
        Update(PausedLevel,Level);
        Update(Stats,IsBoss?FString(TEXT("VIP   /   Final encounter")):FString(TEXT("ARRESTED  "))+Arrest+(IsBoss?FString():TEXT("      CODEX  ")+Codex));
        return;
    }
    if(Page>=3)
    {
        const int I=Page==3?0:4;
        const bool CanContinue=M->CanStartFinale() || (M->IsMissionComplete() && M->CanDeploy());
        Update(Results[I],I?(M->IsFinale()?FString(TEXT("VIP ENCOUNTER   /   CASE FILES SECURED")):TEXT("WIRA'S HP REACHED 0  //  ")+Level):Level+(CanContinue?TEXT("  //  ORDER RESTORED"):TEXT("\nNext mission is currently unavailable.")));
        Update(Results[I+1],Arrest);
        const int32 Sec=M->MissionSeconds();
        Update(Results[I+2],FString::Printf(TEXT("%02d:%02d"),Sec/60,Sec%60));
        Show(ResultCodex[I/4],!IsBoss);
        Update(Results[I+3],IsBoss?FString():Codex);
        NextButton->SetIsEnabled(CanContinue);
        NextButton->SetRenderOpacity(CanContinue?1.f:.36f);
        return;
    }
    const bool Got=M->GetEvidenceCollected()>=M->GetEvidenceRequired();
    const bool Arrested=IsBoss?M->IsMissionComplete():(M->RequiredArrests()>0 && M->GetArrestedCount()>=M->RequiredArrests());
    const bool Ready=M->AwaitingDeployment();
    const int Flags=int(Got)+2*int(Arrested)+4*int(IsBoss)+8*int(Training)+16*int(Ready)+32*M->GetEvidenceCollected();
    if(Flags!=PreviousFlags)
    {
        PreviousFlags=Flags;
        Show(ObjectivesCard,!IsBoss && M->CampaignStage()>=0);
        Show(BossBar,IsBoss);Show(BossFrame,IsBoss);Show(BossStatus,IsBoss);Show(BossTask,IsBoss);
        Checks[0]->SetBrush(Brush(Arrested?TEXT("T_Icon_Objective_Diamond_Check"):TEXT("T_Icon_Objective_Diamond_Empty")));
        Checks[1]->SetBrush(Brush(Got?TEXT("T_Icon_Objective_Diamond_Check"):TEXT("T_Icon_Objective_Diamond_Empty")));
        TerminalIcon->SetBrush(Brush(Ready?TEXT("T_Icon_Terminal_Unlocked"):TEXT("T_Icon_Terminal_Locked")));
        for(int I=0;I<Pips.Num();++I)
        {
            Show(Pips[I],I<M->GetEvidenceRequired());
            Pips[I]->SetBrush(Brush(Got?TEXT("T_Icon_Codex_Pip_Complete"):I<M->GetEvidenceCollected()?TEXT("T_Icon_Codex_Pip_Filled"):TEXT("T_Icon_Codex_Pip_Empty")));
        }
    }
    UpdateVitals(P);
    Update(LevelLine,IsBoss?FString(TEXT("FINAL ENCOUNTER")):M->CampaignStage()<0?FString(TEXT("SIMULATION")):Training?FString(TEXT("TRAINING")):FString::Printf(TEXT("LEVEL  %02d"),M->CampaignStage()));
    Update(District,IsBoss?TEXT("BOSS VIP"):M->CampaignStage()<0?TEXT("PRACTICE"):Training?TEXT("NEO-NUSANTARA"):M->CampaignStage()==1?TEXT("THE SLUMS"):M->CampaignStage()==2?TEXT("INDUSTRIAL"):TEXT("CORE TOWER"));
    Update(Goals[0],FString(TEXT("Arrest Suspect: "))+Arrest);
    Update(Goals[1],FString(TEXT("Recover Codex: "))+Codex);
    Update(Goals[2],FString(Training?TEXT("Blue Portal"):TEXT("Deployment Terminal"))+(Ready?TEXT("   /   Available"):TEXT("   /   Locked")));
    Goals[2]->SetColorAndOpacity(Ink(Ready?TEXT("3DFFA2"):TEXT("FFB547")));
    Update(Goals[3],Training?FString(TEXT("CYBER POLICE   /   BASIC TRAINING")):M->SystemLine());
    Goals[3]->SetColorAndOpacity(Ink(M->SystemsOnline()==3?TEXT("3DFFA2"):TEXT("BFEFFF")));
    RefreshGuidance();
}
void UWiraGamePanel::RefreshGuidance()
{
    if(LastPage!=0 || !Direction)return;
    auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    auto* P=Cast<AWiraCharacter>(GetOwningPlayerPawn());
    if(!P || !M)return;
    const bool Training=M->CampaignStage()==0;
    const bool Got=M->GetEvidenceCollected()>=M->GetEvidenceRequired();
    auto Update=[](UTextBlock* T,const FString& Value)
    { if(T->GetText().ToString()!=Value)T->SetText(FText::FromString(Value)); };
    FString Prompt=P->GetFocusedInteractionPrompt().ToString();
    auto* Scanner=P->GetDetective();
    const bool Investigating=Scanner && Scanner->IsEnabled() && M->IsGameplayActive() && !M->IsPuzzleVisitActive();
    CaseCard->SetVisibility(Investigating?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    if(Investigating)
    {
        Update(CaseName,Scanner->CaseTitle());
        Update(CaseProgress,Scanner->CaseSummary());
        AActor* Focus=Scanner->FocusActor();
        const auto* Mark=Scanner->Marks().FindByPredicate([Focus](const FWiraScanMark& Item)
        { return Focus && Item.Target.Get()==Focus; });
        const bool Floating=!Mark || Cast<AWiraFieldNode>(Focus)!=nullptr;
        if(!Floating)
        {
            const TCHAR* Kind=Mark->Kind==EWiraScanKind::Evidence?TEXT("EVIDENCE"):
                Mark->Kind==EWiraScanKind::Technology?TEXT("TECHNOLOGY"):
                Mark->Kind==EWiraScanKind::Suspect?TEXT("SUSPECT"):
                Mark->Status==TEXT("RESTORED")?TEXT("RESTORED"):TEXT("VERIFIED");
            Update(ScanSubject,FString(Kind)+TEXT("   /   ")+Mark->Label);
            ScanSubject->SetColorAndOpacity(FSlateColor(Mark->Color));
        }
        else
        {
            Update(ScanSubject,TEXT(""));
            ScanSubject->SetColorAndOpacity(Ink(TEXT("70EEFF")));
        }
        const FString Action=Scanner->FocusAction();
        Update(ScanDetail,Floating?FString():Scanner->FocusDetail());
        Update(ScanAction,Floating?FString():Action);
        if(Cast<AWiraFieldNode>(Focus) && (Action.Contains(TEXT("[E]")) || Prompt.Contains(TEXT("[R]"))))
            Prompt.Reset();
    }
    if(P->GetCombatComponent()->Action==5)Prompt.Reset();
    const bool Cuff=Prompt.Contains(TEXT("Arrest suspect"));
    const auto CuffVisibility=Cuff?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed;
    PromptIcon->SetVisibility(CuffVisibility);
    PromptRing->SetVisibility(CuffVisibility);
    Update(Interaction,Prompt);
    const bool IsBoss=M->IsFinale() || (M->GetSetup() && M->GetSetup()->bBossMission);
    auto* Combat=P->GetCombatComponent();
    FString Danger,Status;
    const float Now=GetWorld()->GetTimeSeconds();
    FVector Eye;FRotator View;
    GetOwningPlayer()->GetPlayerViewPoint(Eye,View);
    FHitResult AimHit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(WiraVisor),true,P);
    const bool HasHit=GetWorld()->LineTraceSingleByChannel(AimHit,Eye,Eye+View.Vector()*Combat->AimRange(),ECC_Visibility,Query);
    auto ShowVisor=[](UWidget* W,bool V)
    {
        const auto Target=V?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed;
        if(W->GetVisibility()!=Target)W->SetVisibility(Target);
    };
    bool ActiveFight=IsBoss,Hot=false,Contact=false,ShowHealth=IsBoss;
    ShowVisor(LocationCard,!Investigating);
    ShowVisor(DamageArc,HitUntil>Now && !DamageBearing.IsNearlyZero());
    if(HitUntil>Now)DamageArc->SetRenderTransformAngle(FRotator::NormalizeAxis(DamageBearing.Rotation().Yaw-View.Yaw));
    if(M->IsGameplayActive() && !M->IsPuzzleVisitActive())
    {
        for(const auto& Weak:M->Suspects())
        {
            auto* Enemy=Weak.Get();
            if(!Enemy || Enemy->IsDefeated)continue;
            if(IsBoss && Enemy->EnemyKind==EWiraEnemyKind::BossVIP)
            {
                BossBar->SetPercent(Enemy->Health/FMath::Max(1.f,Enemy->GetMaxHealth()));
                Update(BossTask,Enemy->Health<=0?TEXT("VIP neutralized"):!Combat->Authorized()?TEXT("Gold stand  /  Collect Bullpup [E]"):
                    Enemy->Shielded()?TEXT("Scan relay [R]  /  Stun [1]"):TEXT("Neutralize VIP  /  Rifle [2]"));
                const int Phase=Enemy->GetBossPhase();
                const auto* StateLabel=Enemy->Shielded()?TEXT("SHIELD ACTIVE"):Phase==2?TEXT("SHIELD DISRUPTED  /  VULNERABLE"):
                    Phase==3?TEXT("SYSTEM OVERLOAD"):TEXT("ASSAULT");
                Update(BossStatus,FString::Printf(TEXT("BOSS VIP    %.0f / %.0f    PHASE %d    %s"),Enemy->Health,Enemy->GetMaxHealth(),Phase,StateLabel));
            }
            const auto State=Enemy->GetEnemyState();
            const FVector Offset=Enemy->GetActorLocation()-Eye;
            const bool Seen=Enemy->VisibleToPlayer() && FVector::DotProduct(Offset.GetSafeNormal(),View.Vector())>.50f;
            if(Seen)
            {
                Hot=!Enemy->IsDowned() && AimHit.GetActor()==Enemy;
                ActiveFight|=!Enemy->IsDowned() && (Hot || State!=EWiraEnemyState::Idle);
                Contact|=Enemy->EnemyKind==EWiraEnemyKind::Scavenger;
                if(!IsBoss && !Investigating)
                {
                    if(Enemy->Health>0 && M->CampaignStage()>=0 && (ActiveFight || Offset.Size()<650))
                    {
                        ShowHealth=true;
                        const auto* Name=Enemy->EnemyKind==EWiraEnemyKind::Scavenger?TEXT("SCAVENGER"):
                            Enemy->EnemyKind==EWiraEnemyKind::CableThief?TEXT("CABLE THIEF"):
                            Enemy->EnemyKind==EWiraEnemyKind::MatRempit?TEXT("MAT REMPIT"):TEXT("TRAINING");
                        BossBar->SetPercent(Enemy->Health/FMath::Max(1.f,Enemy->GetMaxHealth()));
                        Update(BossStatus,FString::Printf(TEXT("%s    /    %.0f of %.0f HP"),Name,Enemy->Health,Enemy->GetMaxHealth()));
                    }
                    if(Enemy->IsDowned())Status=TEXT("SUBDUED   /   ARRESTABLE");
                    else if(State==EWiraEnemyState::Stunned)Status=TEXT("STUNNED");
                    else if(State==EWiraEnemyState::Recovering)Status=TEXT("VULNERABLE");
                }
            }
            if(Enemy->GetEnemyState()!=EWiraEnemyState::Windup || !Danger.IsEmpty())continue;
            switch(Enemy->Move)
            {
            case EWiraMove::Rush: Danger=TEXT("MOTORCYCLE RUSH DETECTED   /   Sidestep");break;
            case EWiraMove::Device: Danger=TEXT("SIGNAL DISRUPTION DETECTED   /   Leave the circle");break;
            case EWiraMove::Voltage: Danger=TEXT("HIGH VOLTAGE   /   Move out of the circle");break;
            case EWiraMove::Burst: Danger=TEXT("REACTOR BURST   /   Back away from VIP");break;
            case EWiraMove::Palm: Danger=TEXT("PALM STRIKE   /   Sidestep now");break;
            default: break;
            }
        }
    }
    if(M->CampaignStage()==3 && !M->GetArrestedCount())
    {
        if(HadContact && !Contact){Signal=TEXT("TARGET LOST   /   [R] Search for traces");SignalUntil=Now+2;LostContact=true;}
        if(Contact && LostContact){Signal=TEXT("TARGET REACQUIRED");SignalUntil=Now+1.3f;LostContact=false;}
        HadContact=Contact;
        if(Status.IsEmpty() && Now<SignalUntil)Status=Signal;
        if(Investigating && Scanner->Marks().ContainsByPredicate([](const FWiraScanMark& Mark)
            {return Mark.Label==TEXT("Movement trace") || Mark.Label==TEXT("Disruptor");}))Status=TEXT("SCANNER SIGNAL AVAILABLE");
    }
    ShowVisor(BossBar,ShowHealth);ShowVisor(BossFrame,ShowHealth);ShowVisor(BossStatus,ShowHealth);
    // Leave the centre clear for the scanner's world-space RECENT and HOSTILE tags.
    if(M->CampaignStage()==3)
    {
        if(auto* SlotOnVisor=Cast<UCanvasPanelSlot>(Threat->Slot))
        {
            const FVector2D Position=Investigating?FVector2D(0,220):FVector2D(416,175);
            if(!SlotOnVisor->GetPosition().Equals(Position))SlotOnVisor->SetPosition(Position);
        }
    }
    if(Combat->Action==5)Status=TEXT("SECURING SUSPECT");
    Update(Threat,Status);
    Update(ModeText,Cuff?TEXT("ARREST   /   NON-LETHAL"):IsBoss?TEXT("COMBAT   /   VIP"):ActiveFight?TEXT("COMBAT   /   CYBER POLICE"):TEXT("EXPLORE   /   CYBER POLICE"));
    const bool Scope=Scanner && (Investigating || Scanner->EffectAlpha()>0) && M->IsGameplayActive() && !M->IsPuzzleVisitActive();
    ShowVisor(HotRing,Hot && Scope);
    ShowVisor(Reticle,!Hot && Scope);
    ShowVisor(DistanceTag,HasHit && Scope);
    ShowVisor(RangeText,HasHit && Scope);
    if(HasHit && Scope)Update(RangeText,FString::Printf(TEXT("%.1f m"),AimHit.Distance*.01));
    FString Feedback=M->GetFeedback().ToString();
    if(Investigating && !Feedback.IsEmpty())
    {
        if(Training && Feedback.StartsWith(TEXT("[R] Activate Cyber Detective Mode.")))Feedback.Reset();
        const auto Detail=ScanDetail->GetText().ToString();
        int32 BreakAt=0;
        if(!Detail.IsEmpty() && Feedback.FindChar(TEXT('\n'),BreakAt) && Feedback.Mid(BreakAt+1)==Detail)
            Feedback.LeftInline(BreakAt);
    }
    if(!Danger.IsEmpty())Feedback=Danger;
    else if(!IsBoss && !Combat->Locked() && !M->AwaitingDeployment() && !Feedback.Contains(TEXT("TERMINAL LOCKED")) && !P->GetCombatFeedback().IsEmpty())Feedback=P->GetCombatFeedback();
    if(IsBoss)Feedback=!Danger.IsEmpty()?Danger:M->GetFeedback().ToString();
    if(M->IsFinale() && M->FinaleTarget() && M->FinaleTarget()->Health<=0)Feedback=TEXT("SECURITY SYSTEMS ONLINE");
    if(Cuff && Danger.IsEmpty())Feedback.Reset();
    if(Feedback.IsEmpty() && ((Training && !Investigating) || M->AwaitingDeployment() || M->IsMissionComplete()))Feedback=M->GetMissionObjective().ToString();
    if(!Cuff && !IsBoss && Feedback.IsEmpty() && Got && !M->IsMissionComplete() && !Training)Feedback=TEXT("All evidence secured. Arrest the suspect.");
    if(Feedback.IsEmpty() && !Got && M->CampaignStage()>0 && M->SystemsOnline()>M->GetEvidenceCollected())
        Feedback=TEXT("Collect the unlocked reward beside its pad [E].");
    if(!ActiveFight && !Cuff && !IsBoss && Feedback.IsEmpty() && !Investigating && !Got && M->GetSetup())Feedback=M->GetSetup()->MissionBriefing.ToString();
    if(M->GetMissionState()==EWiraMissionState::Transitioning)Feedback.Empty();
    ShowVisor(Banner,!Feedback.IsEmpty());
    Notice->SetColorAndOpacity(Ink(!Danger.IsEmpty()?TEXT("FFD069"):M->AwaitingDeployment()?TEXT("52FCA2"):Feedback.Contains(TEXT("TERMINAL LOCKED"))?TEXT("FF7777"):TEXT("EAF4FF")));
    Update(Notice,Feedback);
    Update(Direction,(IsBoss || Cuff || (ActiveFight && !Investigating))?FString():M->Guidance());
}
