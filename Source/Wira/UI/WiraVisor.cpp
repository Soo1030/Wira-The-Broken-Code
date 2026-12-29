#include "UI/WiraGamePanel.h"
#include "UI/WiraStyle.h"
#include "Combat/WiraCombatComponent.h"
#include "Characters/WiraCharacter.h"
#include "Game/WiraGameMode.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"

using namespace WiraStyle;
namespace
{
void Reveal(UWidget* W,bool Visible)
{
    const auto V=Visible?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed;
    if(W->GetVisibility()!=V)W->SetVisibility(V);
}
}
void UWiraGamePanel::BuildVisor(UCanvasPanel* Page)
{
    // 2/3 scale of the 1920 design. The surrounding ScaleBox handles DPI.
    const TCHAR *Cyan=TEXT("36E2FF"),*Ice=TEXT("BFEFFF"),*White=TEXT("F2FCFF"),*Dim=TEXT("8FB3C8");
    auto Place=[&](UWidget* W,float X,float Y,float Width,float Height)
    {
        auto* Cell=Page->AddChildToCanvas(W);
        Cell->SetPosition({X,Y});Cell->SetSize({Width,Height});
    };
    auto Group=[&](float X,float Y,float Width,float Height)
    {
        auto* GroupPanel=WidgetTree->ConstructWidget<UCanvasPanel>();
        Place(GroupPanel,X,Y,Width,Height);return GroupPanel;
    };
    auto Art=[&](const TCHAR* Name,float X,float Y,float W,float H,float Edge=0.f)
    {
        auto* Image=WidgetTree->ConstructWidget<UImage>();
        auto B=Brush(Name,Edge);
        if(Edge>0){B.ImageSize=FVector2D(128,128);B.Margin=FMargin(.125f);}
        Image->SetBrush(B);Place(Image,X,Y,W,H);return Image;
    };
    auto Txt=[&](const TCHAR* Text,float X,float Y,float Width,float Height,int Pt,const TCHAR* Color,bool Center=false)
    {
        auto* T=WidgetTree->ConstructWidget<UTextBlock>();
        T->SetText(FText::FromString(Text));T->SetColorAndOpacity(Ink(Color));
        auto Font=T->GetFont();Font.Size=Pt;Font.TypefaceFontName=TEXT("Bold");
        T->SetFont(Font);T->SetAutoWrapText(true);
        if(Center)T->SetJustification(ETextJustify::Center);
        T->SetShadowOffset({1,1});T->SetShadowColorAndOpacity(FLinearColor(0,0,0,.84f));
        Place(T,X,Y,Width,Height);return T;
    };
    auto Panel=[&](int X,int Y,int W,int H){Art(TEXT("T_Panel_Frame_Corner"),X,Y,W,H,32);};
    auto* Main=Page;
    if(!bVRPanel)ScanFrame=Art(TEXT("T_Visor_Frame_Full"),0,0,1280,720);
    LocationCard=Group(36,28,264,98);
    Page=LocationCard;
    Panel(0,0,264,98);
    LevelLine=Txt(TEXT(""),17,11,234,19,10,Cyan);
    District=Txt(TEXT(""),17,32,236,35,18,White);
    ModeText=Txt(TEXT(""),17,69,236,20,10,Ice);
    Page=Main;
    ObjectivesCard=Group(949,28,295,166);
    Page=ObjectivesCard;
    Panel(0,0,295,166);
    Txt(TEXT("M I S S I O N   /   PRIMARY"),18,12,254,20,10,Cyan);
    ArrestIcon=Art(TEXT("T_Icon_Arrest_Badge"),16,36,23,23);
    CodexIcon=Art(TEXT("T_Icon_Codex_Pip_Empty"),16,64,23,23);
    Goals.Add(Txt(TEXT(""),46,37,208,24,12,White));
    Goals.Add(Txt(TEXT(""),46,65,166,24,12,White));
    for(int I=0;I<3;++I)Pips.Add(Art(TEXT("T_Icon_Codex_Pip_Empty"),209+I*18,66,16,18));
    for(int I=0;I<2;++I)Checks.Add(Art(TEXT("T_Icon_Objective_Diamond_Empty"),259,38+I*28,18,18));
    TerminalIcon=Art(TEXT("T_Icon_Terminal_Locked"),16,95,22,22);
    Goals.Add(Txt(TEXT(""),46,97,242,26,11,Ice));
    Goals.Add(Txt(TEXT(""),17,128,266,31,10,Dim));
    Page=Main;
    Panel(36,560,298,128);
    Txt(TEXT("V I T A L S    /    HP"),54,575,190,19,10,Cyan);
    HealthNumber=Txt(TEXT(""),53,593,159,45,26,White);
    Vitals=Txt(TEXT(""),196,608,127,24,11,Cyan,true);
    for(int I=0;I<20;++I)
    {
        Art(TEXT("T_HP_Segment_Block_Empty"),54+I*13,643,12,25);
        Segments.Add(Art(TEXT("T_HP_Segment_Block"),54+I*13,643,12,25));
    }
    VoltageText=Txt(TEXT(""),46,522,290,24,12,TEXT("FFB547"));
    for(int I=0;I<3;++I)VoltageBars.Add(Art(TEXT("T_HP_Segment_Block"),49+I*90,546,84,9));
    Panel(990,571,254,117);
    Txt(TEXT("E Q U I P P E D"),1009,586,183,22,10,Cyan);
    Loadout=Txt(TEXT(""),1009,609,135,33,15,White);
    LoadoutType=Txt(TEXT(""),1009,651,220,24,10,Ice);
    WeaponImage=Art(TEXT("T_Weapon_StunGun_Wireframe"),1140,597,91,47);
    // Vector line work for the two loadouts absent from the handoff.
    auto Stroke=[&](float X,float Y,float A,float B)
    {
        auto* Line=WidgetTree->ConstructWidget<UImage>();
        Line->SetColorAndOpacity(Ink(TEXT("6FEBFF")).GetSpecifiedColor());
        const float L=FVector2D(A-X,B-Y).Size();
        Place(Line,X,Y,L,1.65f);Line->SetRenderTransformPivot({0,.5});
        Line->SetRenderTransformAngle(FMath::RadiansToDegrees(FMath::Atan2(B-Y,A-X)));
    };
    FistArt=Group(1156,592,62,57);Page=FistArt;
    for(int I=0;I<4;++I)
    {
        const float X=9+I*10,Y=I==0?10:I==3?12:6;
        Stroke(X,Y,X+9,Y);Stroke(X,Y,X,26);Stroke(X+9,Y,X+9,26);Stroke(X,26,X+9,26);
    }
    Stroke(9,17,2,22);Stroke(2,22,7,38);Stroke(7,38,16,49);Stroke(16,49,40,49);
    Stroke(40,49,48,34);Stroke(48,34,48,26);Stroke(7,38,14,29);Stroke(14,29,31,29);Stroke(31,29,24,37);
    Page=Main;RifleArt=Group(1140,598,92,54);Page=RifleArt;
    const FVector2D Outline[]={{2,15},{24,17},{27,12},{70,12},{70,17},{88,17},{88,22},{66,22},{66,26},{47,26},{50,39},{40,39},{36,26},{29,26},{25,37},{17,37},{21,24},{2,31},{2,15}};
    for(int I=1;I<UE_ARRAY_COUNT(Outline);++I)Stroke(Outline[I-1].X,Outline[I-1].Y,Outline[I].X,Outline[I].Y);
    Stroke(34,11,34,6);Stroke(34,6,52,6);Stroke(52,6,52,11);Stroke(29,19,60,19);
    Page=Main;
    Reticle=Art(TEXT("T_Reticle_Ring_Idle"),530,250,220,220);
    HotRing=Art(TEXT("T_Reticle_Ring_Combat"),546,266,188,188);
    DistanceTag=Art(TEXT("T_Reticle_DistanceTag"),738,346,92,24);
    RangeText=Txt(TEXT(""),740,349,89,21,10,Ice,true);
    DamageArc=Art(TEXT("T_HitDirection_Arc"),512,190,256,64);
    DamageArc->SetRenderTransformPivot({.5,340./128.});
    PromptIcon=Art(TEXT("icon_handcuff"),611,410,58,58);
    PromptRing=Art(TEXT("icon_handcuff_ring"),604,403,72,72);
    Interaction=Txt(TEXT(""),381,537,518,76,15,White,true);
    Direction=Txt(TEXT(""),352,641,576,53,13,Cyan,true);
    Threat=Txt(TEXT(""),416,175,448,50,13,Ice,true);
    Banner=Art(TEXT("T_Toast_Banner_Frame"),366,28,548,91);
    Notice=Txt(TEXT(""),382,38,516,85,13,White,true);
    BossFrame=Art(TEXT("boss_hp_frame"),388,142,504,25,10);
    BossBar=WidgetTree->ConstructWidget<UProgressBar>();Place(BossBar,393,147,494,15);
    FProgressBarStyle S;S.SetBackgroundImage(FSlateNoResource());S.SetFillImage(Brush(TEXT("boss_hp_fill")));
    BossBar->SetWidgetStyle(S);BossBar->SetFillColorAndOpacity(FLinearColor::White);
    BossStatus=Txt(TEXT(""),352,124,576,23,12,White,true);
    BossTask=Txt(TEXT(""),953,51,289,55,13,Cyan,true);
    for(UWidget* W:TArray<UWidget*>{HotRing,DamageArc,DistanceTag,RangeText,FistArt,RifleArt,BossFrame,BossBar,BossStatus,BossTask,Banner})Reveal(W,false);
}
void UWiraGamePanel::DetachCombat()
{
    if(auto* C=Observed.Get())
    {
        C->OnImpact.RemoveDynamic(this,&UWiraGamePanel::Impact);
        C->OnVoltage.RemoveDynamic(this,&UWiraGamePanel::Voltage);
    }
    Observed.Reset();
}
void UWiraGamePanel::NativeDestruct(){DetachCombat();Super::NativeDestruct();}
void UWiraGamePanel::Impact(float Damage,FVector Incoming)
{
    DamageBearing=Incoming;
    HitUntil=GetWorld()->GetTimeSeconds()+.85f;
    RefreshGuidance();
}
void UWiraGamePanel::Voltage(int32 Stacks,float Seconds)
{
    const bool Show=Stacks>0 || Seconds>0;
    Reveal(VoltageText,Show);
    if(Show)VoltageText->SetText(FText::FromString(Stacks>=3?TEXT("3/3   SYSTEM OVERLOAD"):Stacks==2?TEXT("2/3   OVERLOAD IMMINENT"):TEXT("1/3   ELECTRICAL INTERFERENCE")));
    for(int I=0;I<VoltageBars.Num();++I)
    {
        Reveal(VoltageBars[I],Show);
        VoltageBars[I]->SetColorAndOpacity(I<Stacks?Ink(Stacks==3?TEXT("FF4D5E"):TEXT("FFB547")).GetSpecifiedColor():FLinearColor(.15,.26,.4,.8));
    }
    if(PreviousHP>=0)RefreshCampaign();
}
void UWiraGamePanel::UpdateVitals(AWiraCharacter* P)
{
    auto* C=P->GetCombatComponent();
    if(Observed.Get()!=C)
    {
        DetachCombat();Observed=C;
        C->OnVoltage.AddUniqueDynamic(this,&UWiraGamePanel::Voltage);
        C->OnImpact.AddUniqueDynamic(this,&UWiraGamePanel::Impact);
        PreviousHP=PreviousWeapon=-1;
        Voltage(C->Stacks,C->ShockLeft);
    }
    const int HP=FMath::CeilToInt(P->GetHealth());
    const bool Critical=P->GetHealth()<=P->GetMaxHealth()*.3f;
    const auto Tone=Ink(Critical?TEXT("FF4D5E"):TEXT("36E2FF"));
    if(HP!=PreviousHP)
    {
        PreviousHP=HP;
        HealthNumber->SetText(FText::AsNumber(HP));
        HealthNumber->SetColorAndOpacity(Tone);
        for(int I=0;I<Segments.Num();++I)
        {
            const float Fill=FMath::Clamp(Segments.Num()*P->GetHealth()/FMath::Max(1.f,P->GetMaxHealth())-I,0.f,1.f);
            Segments[I]->SetRenderTransformPivot({0,.5});Segments[I]->SetRenderScale({Fill,1});
            Segments[I]->SetColorAndOpacity(Tone.GetSpecifiedColor());
        }
    }
    Vitals->SetText(FText::FromString(C->Locked()?TEXT("STUNNED"):Critical?TEXT("CRITICAL"):TEXT("STABLE")));
    Vitals->SetColorAndOpacity(C->Locked()?Ink(TEXT("FFB547")):Tone);
    const auto Equipped=C->GetCurrentWeapon();
    const bool Fists=Equipped==EWiraWeaponType::Unarmed;
    const bool Rifle=Equipped==EWiraWeaponType::PulseRifle && C->Authorized();
    const int Code=Rifle?2:Fists?0:1;
    if(PreviousWeapon==Code)return;
    PreviousWeapon=Code;
    Reveal(WeaponImage,Code==1);Reveal(FistArt,Fists);Reveal(RifleArt,Rifle);
    Loadout->SetText(FText::FromString(Fists?TEXT("UNARMED"):Rifle?TEXT("BULLPUP"):TEXT("STUN GUN")));
    LoadoutType->SetText(FText::FromString(Fists?TEXT("LEFT  /  RIGHT  /  FRONT KICK"):Rifle?TEXT("LETHAL   /   VIP AUTHORIZED"):TEXT("NON-LETHAL   /   ELECTRIC")));
}
