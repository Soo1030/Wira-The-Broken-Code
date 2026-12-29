#include "UI/WiraAssistDisplay.h"
#include "UI/WiraGlass.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Game/WiraGuidance.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SSpacer.h"

namespace
{
    struct FTraining
    {
        const TCHAR *Section,*Objective,*Action,*Success;
    };
    constexpr FTraining Course[]={
        {TEXT("INVENTORY SECURITY"),TEXT("Read all three signs in the chamber"),TEXT("Match each digit, then CONFIRM"),TEXT("AID LOCK RELEASED")},
        {TEXT("POWER DISTRIBUTION"),TEXT("Carry power from IN to OUT"),TEXT("Rotate a tile to meet its neighbour"),TEXT("CIRCUIT RESTORED")},
        {TEXT("DIGITAL FORENSICS"),TEXT("Earliest record goes at the top"),TEXT("Choose two rows to swap, then CONFIRM"),TEXT("RECORDS RECOVERED")},
        {TEXT("COOLANT MANIFOLD"),TEXT("Bring all three gauges into range"),TEXT("Adjust linked valves, then CONFIRM"),TEXT("PRESSURE STABILIZED")},
        {TEXT("SIGNAL CONTROLLER"),TEXT("Lock three independent channels"),TEXT("LMB or E on a channel during READY"),TEXT("SIGNAL SYNCHRONIZED")},
        {TEXT("FREIGHT AUTOMATION"),TEXT("Bring the CORE to the DOCK"),TEXT("Move the hook with the four arrows"),TEXT("CARGO ROUTE RESTORED")},
        {TEXT("NETWORK DEFENCE"),TEXT("Turn all nine nodes ON"),TEXT("One switch flips a cross"),TEXT("FIREWALL ONLINE")},
        {TEXT("SIGNAL RECALL"),TEXT("Watch five flashes before input"),TEXT("Play, wait, then repeat the sequence"),TEXT("SEQUENCE MATCHED")},
        {TEXT("EVIDENCE INTEGRITY"),TEXT("Select only authentic records"),TEXT("Toggle rows, then VERIFY"),TEXT("INTEGRITY VERIFIED")}
    };
    static_assert(UE_ARRAY_COUNT(Course)==int32(EWiraPuzzleKind::Integrity)+1);
    const FLinearColor Background(.004,.014,.026),Bay(.014,.05,.077),Edge(.045,.15,.21),
        Cyan(.055,.78,.98),Gold(1,.54,.085),Green(.08,1,.48),Red(1,.16,.12),White(.87,.95,1);
}
const TCHAR* UWiraAssistDisplay::SectionName(int32 K){return Course[FMath::Clamp(K,0,8)].Section;}
const TCHAR* UWiraAssistDisplay::ResultName(int32 K){return Course[FMath::Clamp(K,0,8)].Success;}
TSharedRef<SWidget> UWiraAssistDisplay::RebuildWidget(){return SNew(SSpacer);}
void UWiraAssistDisplay::Present(AWiraPuzzleStation* Source,int32 Step)
{
    Station=Source;
    Tier=Step;
    Beginning=GetWorld()->GetTimeSeconds();
    InvalidateLayoutAndVolatility();
}

int32 UWiraAssistDisplay::NativePaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const
{
    const auto* Panel=Station.Get();
    if(!Panel)return Layer;
    const int K=int32(Panel->PuzzleKind);
    if(K<0 || K>=UE_ARRAY_COUNT(Course))return Layer;
    const auto& Lesson=Course[K];
    const auto& Live=Panel->GuideState();
    const auto& Plant=Live.Industrial;
    const bool Done=Live.Solved;
    const double Age=FMath::Max(0.,GetWorld()->GetTimeSeconds()-Beginning);
    const double T=FMath::Frac(Age/3.6);
    const int Beat=int(T*4);
    const bool Advanced=Tier==3;
    const FLinearColor Accent=Done?Green:Tier==0?Cyan:Gold;
    const auto* Brush=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    auto Box=[&](float X,float Y,float W,float H,FLinearColor Ink)
    {
        if(W<=0 || H<=0)return;
        FSlateDrawElement::MakeBox(Out,Layer,Geo.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(FVector2f(X,Y))),
            Brush,ESlateDrawEffect::None,Ink);
    };
    auto Label=[&](float X,float Y,const FString& Caption,int32 Size,FLinearColor Ink,float MaxWidth=1100.f)
    {
        auto Font=FCoreStyle::GetDefaultFontStyle("Bold",Size);
        auto Extent=Measure->Measure(Caption,Font);
        if(Extent.X>MaxWidth)
        {
            Font.Size=FMath::Max(12,FMath::FloorToInt(Size*MaxWidth/Extent.X));
            Extent=Measure->Measure(Caption,Font);
        }
        FSlateDrawElement::MakeText(Out,Layer,Geo.ToPaintGeometry(FVector2f(Extent.X+2,Extent.Y+2),
            FSlateLayoutTransform(FVector2f(X-Extent.X*.5,Y-Extent.Y*.5))),Caption,Font,ESlateDrawEffect::None,Ink);
    };
    WiraGlass::FGlass Glass{Geo,Out,Layer};
    auto Key=[&](float X,float Y,float W,float H,const FString& Word,FLinearColor Ink)
    {
        Glass.Panel(X,Y,W,H,Bay,Ink,4);
        Label(X,Y,Word,25,Ink,W-18);
    };
    Glass.Field(1200,540,Age,Accent);
    Box(0,0,1200,68,Bay);
    Box(0,0,10,540,Accent);
    Glass.Insignia(62,34,Accent);
    Label(370,33,TEXT("WIRA   /   GUIDED SIMULATION"),25,Cyan,555);
    Label(979,33,Lesson.Section,21,White,393);
    // Separate successive sets of glyphs in the temporal history of the world view.
    if(!Done && Tier>0 && Age<.18)
    {
        Box(14,73+float(Age/.18)*433,1168,6,Cyan);
        return Layer;
    }
    for(int I=0;I<27;++I)Box(27+I*43,520,34,6,T*27>I?Accent:Edge);
    if(Done)
    {
        Label(600,166,TEXT("SYSTEM RESTORED"),56,Green);
        for(int I=0;I<16;++I)Box(127+I*60,246,45,47,I<Age*14?Green:Edge);
        Label(600,359,Lesson.Success,38,White);
        Label(600,454,TEXT("RETURNING   /   [Q] SKIP"),24,Cyan);
        return Layer;
    }
    if(!Tier)
    {
        Glass.Arc(600,174,81,-148,-29,Cyan,4);
        Glass.Arc(600,174,72,T*360,T*360+104,Accent,5);
        Label(600,172,TEXT("H"),55,White);
        Key(600,300,813,100,TEXT("[H]   ACTIVATE ASSISTANCE"),Cyan);
        Label(600,425,Lesson.Objective,29,Gold);
        return Layer;
    }
    const TCHAR* Headings[]={TEXT(""),TEXT("01   GOAL"),TEXT("02   CONTROLS"),TEXT("03   GUIDANCE")};
    Key(180,122,287,65,Headings[Tier],Gold);
    Label(760,122,Tier==1?Lesson.Objective:Lesson.Action,29,White,810);
    Box(38,172,1126,2,Edge);
    Label(600,199,Advanced?TEXT("CURRENT PANEL"):TEXT("EXAMPLE"),17,Gold);
    FString Tip;
    if(Advanced)
    {
        const auto A=WiraGuidance::Read(K,Live);
        Tip=UTF8_TO_TCHAR(A.Step.c_str());
        if(Live.AnswerCorrect(K))Tip=UTF8_TO_TCHAR(A.Goal.c_str());
    }
    switch(K)
    {
    case 0:
    {
        const TCHAR* Titles[]={TEXT("STALL"),TEXT("STAFF"),TEXT("CRATES")};

        for(int I=0;I<3;++I)
        {
            const bool Saved=Advanced?((Live.Clues&(1u<<I))!=0):(Tier==2 || Beat>=I);
            const int N=Advanced && Saved?Live.Target[I]:(Live.Digits[I]+I+Beat+1)%10;
            const int Typed=Advanced?Live.Digits[I]:(N+10-(I==2 && Beat<2?1:0))%10;
            const int X=207+I*277;
            Label(X,258,Titles[I],21,White);
            Key(X,334,216,74,!Saved?TEXT("?"):FString::FromInt(Tier==1?N:Typed),
                !Saved?Edge:Tier>1 && Typed!=N?Red:Green);
            if(I==Beat)Box(X-106,381,212,8,Gold);
        }
        Key(1027,333,237,70,Tier==1?TEXT("LOG"):TEXT("CONFIRM"),Advanced?(Live.AnswerCorrect(0)?Green:Edge):Beat==3?Green:Edge);
        if(!Advanced)Tip=Tier==1?TEXT("Aim at each sign. Use LMB or E to decrypt."):
            Beat<2?TEXT("LMB or E adds 1. After 9 comes 0."):TEXT("All three match. Aim at CONFIRM with LMB or E.");
        break;
    }
    case 1:
    {
        if(Advanced)
        {
            const unsigned Powered=WiraPuzzleRules::Powered(Live.Tiles);
            Label(336,247,TEXT("IN"),30,Green);
            Label(855,377,TEXT("OUT"),30,Gold);
            for(int I=0;I<9;++I)
            {
                const int Mask=Live.Tiles[I];
                const int X=458+142*(I%3),Y=247+65*(I/3);
                const auto Ink=(Powered&(1u<<I))?Green:Cyan;
                Box(X-69,Y-30,138,60,Bay);
                if(Mask&1)Box(X-6,Y-32,12,38,Ink);
                if(Mask&2)Box(X-6,Y-6,77,12,Ink);
                if(Mask&4)Box(X-6,Y-6,12,39,Ink);
                if(Mask&8)Box(X-71,Y-6,77,12,Ink);
                if((Powered&(1u<<I)) && Beat%2)Box(X-8,Y-8,16,16,White);
            }
            break;
        }
        // Demonstrate one reciprocal junction.
        const bool Joined=T>.39;
        Label(157,313,TEXT("IN"),30,Green); Label(1043,313,TEXT("OUT"),30,Joined?Green:Edge);
        Box(211,305,312,15,Green);Box(673,305,312,15,Joined?Green:Edge);
        Key(598,313,157,155,TEXT(""),Joined?Green:Gold);
        if(Joined)Box(518,305,160,15,Green);else Box(590,245,15,136,Gold);
        Box(211+float(T)*(Joined?760:287),299,17,26,White);
        if(!Advanced)Tip=Tier==1?TEXT("Open ends must face each other."):TEXT("Aim at a tile and use LMB or E to turn it clockwise.");
        break;
    }
    case 2:
    {
        const TCHAR* Times[]={TEXT("20:10"),TEXT("20:25"),TEXT("20:40"),TEXT("21:00")};
        const int Demo[]={1,0,2,3};
        const double Blend=FMath::SmoothStep(.32,.65,T);
        for(int I=0;I<4;++I)
        {
            const int R=Advanced?Live.Records[I]:Demo[I];
            const float Pos=Advanced?I:FMath::Lerp(double(I),double(R),Blend);
            Key(241,242+Pos*47,261,42,Times[R],Advanced?(I==Live.Selected?Gold:I==R?Green:Cyan):
                I<2 && T<.55?Gold:Green);
        }
        Label(746,295,Tier==1?TEXT("EARLIEST  TO  LATEST"):TEXT("SELECT   /   SWAP"),33,Cyan);
        Key(750,364,302,56,TEXT("CONFIRM"),Beat==3?Green:Edge);
        if(!Advanced)Tip=Tier==1?TEXT("Compare the times from top to bottom."):TEXT("Select two records with LMB or E to swap.");
        break;
    }
    case 3:
    {
        WiraIndustrialRules::State Example;
        Example.Valves={{Beat<2?1:2,2,2}};
        const auto Values=Advanced?Plant.Pressures():Example.Pressures();
        const int Low[]={60,50,45};
        for(int I=0;I<3;++I)
        {
            const int X=249+I*350;
            const bool OK=Values[I]>=Low[I] && Values[I]<=Low[I]+10;
            Label(X,256,FString::Printf(TEXT("%c    %d - %d"),'A'+I,Low[I],Low[I]+10),22,White);
            Box(X-139,304,278,17,Edge);
            Box(X-139+Low[I]*2.78,295,28,36,Green);
            Box(X-145+Values[I]*2.78,284,12,57,OK?White:Red);
            Label(X,370,FString::FromInt(Values[I]),25,OK?Green:Gold);
        }
        if(!Advanced)Tip=Tier==1?TEXT("Keep all three markers in green before CONFIRM."):
            TEXT("E on A+ raises gauge A by 15 and C by 5.");
        break;
    }
    case 4:
    {
        for(int I=0;I<3;++I)
        {
            const int Y=251+I*58;
            const float Phase=Advanced?Plant.Phases[I]:FMath::Frac(float(T)+I*.23f);
            const float Window=WiraIndustrialRules::State::Window(Panel->TimingWindowHalfWidth);
            const bool Ready=WiraIndustrialRules::State::InWindow(Phase,Window);
            const bool Locked=Advanced && Plant.Locked[I];
            Label(133,Y,FString::Chr('A'+I),22,White);
            Box(202,Y-7,686,14,Edge);
            Box(202+686*(.5-Window),Y-14,1372*Window,28,Green);
            Box(195+Phase*686,Y-21,14,42,White);
            Label(1024,Y,Locked?TEXT("LOCKED"):Ready?TEXT("E  READY"):TEXT("WAIT"),22,Ready||Locked?Green:Gold);
        }
        if(!Advanced)Tip=Tier==1?TEXT("Each lock holds while the other channels move."):TEXT("Wait for green. A miss resets only that channel.");
        break;
    }
    case 5:
    {
        int Distance=0;
        const int Move=WiraGuidance::CraneStep(Live,Distance);
        const int From=Advanced?Plant.CraneCell:12+FMath::Min(Beat,3);
        const int Next=Advanced && Move>=0 && Move<4?From+(Move==0?-4:Move==1?1:Move==2?4:-1):-1;
        for(int I=0;I<16;++I)
        {
            const bool Block=WiraIndustrialRules::State::Blocked(I);
            const bool Hook=I==From;
            Key(115+(I%4)*105,242+(I/4)*46,98,43,Hook?(Advanced && Plant.Carrying?TEXT("HC"):TEXT("H")):
                Block?TEXT("X"):I==0?TEXT("DOCK"):I==15 && !(Advanced&&Plant.Carrying)?TEXT("CORE"):TEXT(""),
                Hook?Gold:Block?Red:I==Next && Beat%2?White:I==0||I==15?Green:Edge);
        }
        Label(803,273,TEXT("CORE   /   LIFT"),32,Beat<3?Cyan:Green);
        Label(803,352,TEXT("DOCK   /   DROP"),32,White);
        if(!Advanced)Tip=Tier==1?TEXT("H marks the hook. Avoid blocked cells."):TEXT("LMB or E on a direction or use LIFT / DROP at the target.");
        break;
    }
    case 6:
    {
        const unsigned Layout=Advanced?Live.Codex.Firewall:511u^WiraCodexRules::ToggleMask(4);
        const unsigned Moves=WiraGuidance::FirewallMoves(Layout);
        int Pick=0;while(Pick<9 && !(Moves&(1u<<Pick)))++Pick;
        const unsigned Preview=Beat<2?Layout:Layout^WiraCodexRules::ToggleMask(Pick);
        for(int I=0;I<9;++I)
            Key(175+I%3*85,251+I/3*59,73,51,FString::FromInt(I+1),I==Pick && Beat==1?Gold:
                Preview&(1u<<I)?Green:Edge);
        Label(791,310,Beat<2?TEXT("BEFORE"):TEXT("AFTER ONE PRESS"),32,White);
        if(!Advanced)Tip=Tier==1?TEXT("Green means ON. Light all nine."):TEXT("LMB or E flips a node and its direct neighbours.");
        break;
    }
    case 7:
    {
        const int Demo[]={1,0,3,2,1};
        const int Pulse=FMath::Min(4,int(T*5));
        for(int I=0;I<5;++I)
        {
            const bool Reveal=Advanced?Live.Codex.HasSeen && I<=Live.Codex.Matched:I==Pulse;
            Key(210+I*195,307,145,116,Reveal?FString::Chr('A'+(Advanced?WiraCodexRules::Sequence()[I]:Demo[I])):TEXT("-"),
                I==Pulse?Gold:Edge);
        }
        if(!Advanced)Tip=Tier==1?TEXT("Start PLAY SIGNAL and watch all five flashes."):TEXT("Wait for YOUR TURN. Enter each letter with LMB or E.");
        break;
    }
    case 8:
    {
        const int Row=Advanced?FMath::Min(5,int(T*6)):Beat;
        const auto& R=WiraCodexRules::Records()[Row];
        const bool Included=(Live.Codex.SelectedRecords&(1u<<Row))!=0;
        const bool Valid=(WiraCodexRules::ValidRecords()&(1u<<Row))!=0;
        Label(600,253,FString::Printf(TEXT("RECORD   %c   %s"),'A'+Row,
            Advanced?(Included?TEXT("SELECTED"):TEXT("SKIPPED")):TEXT("")),24,
            Advanced?(Included==Valid?Green:Red):White);
        Key(255,330,280,77,R.Signed?TEXT("SIGNED"):TEXT("UNSIGNED"),R.Signed?Green:Red);
        Key(600,330,280,77,FString::Printf(TEXT("%d   /   %d"),R.Expected,R.Actual),R.Expected==R.Actual?Green:Red);
        Key(945,330,280,77,R.Untampered?TEXT("CLEAN"):TEXT("ALTERED"),R.Untampered?Green:Red);
        if(!Advanced)Tip=Tier==1?TEXT("Keep a row only if all three checks pass."):TEXT("LMB or E toggles a row. Finish with VERIFY.");
        break;
    }
    }
    Box(38,413,1126,2,Edge);
    Label(600,464,Tip,30,White,1100);
    if(Age<.32)Box(15,70,1160*Age/.32,5,Cyan);
    return Layer;
}
