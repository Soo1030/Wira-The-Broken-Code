#include "UI/WiraHoloDisplay.h"
#include "UI/WiraGlass.h"
#include "UI/WiraAssistDisplay.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Engine/World.h"
#include "Components/WidgetComponent.h"
#include "Materials/MaterialInterface.h"
#include "Widgets/Layout/SSpacer.h"

TArray<FWiraKeyFace,TInlineAllocator<10>> UWiraHoloDisplay::Layout(int K)
{
    TArray<FWiraKeyFace,TInlineAllocator<10>> Keys;
    auto Key=[&](int I,float X,float Y,float W,float H){Keys.Add(FWiraKeyFace{X,Y,W,H,I});};
    if(K==0)
    {
        for(int I=0;I<3;++I)Key(I,219+281*I,448,252,268);
        Key(9,500,712,600,100);
    }
    else if(K==1 || K==6)
    {
        for(int I=0;I<9;++I)Key(I,299+201*(I%3),374+146*(I/3),160,123);
    }
    else if(K==2)
    {
        for(int I=0;I<4;++I)Key(I,521,345+94*I,746,78);
        Key(9,500,730,505,82);
    }
    else if(K==3)
    {
        for(int I=0;I<6;++I)Key(I,215+285*(I/2)+(I%2?63:-63),610,113,92);
        Key(9,500,733,500,82);
    }
    else if(K==4)
    {
        for(int I=0;I<3;++I)Key(I,780,371+151*I,234,111);
    }
    else if(K==5)
    {
        Key(0,708,367,125,101);Key(1,843,487,115,101);
        Key(2,708,601,125,101);Key(3,573,487,115,101);
        Key(4,629,724,225,91);Key(5,836,724,155,91);
    }
    else if(K==7)
    {
        for(int I=0;I<4;++I)Key(I,203+198*I,476,176,210);
        Key(4,500,699,561,99);
    }
    else if(K==8)
    {
        for(int I=0;I<6;++I)Key(I,500,338+64*I,816,55);
        Key(9,500,738,501,75);
    }
    return Keys;
}
UWidgetComponent* UWiraHoloDisplay::Mount(AActor* Host,AWiraPuzzleStation* Panel,int32 Sign)
{
    if(!Host || !Panel || !Host->GetWorld()->IsGameWorld())return nullptr;
    auto* Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Campaign/Foundry/M_AssistGlass.M_AssistGlass"));
    if(!Glass)return nullptr;
    auto* Display=CreateWidget<UWiraHoloDisplay>(Host->GetWorld(),StaticClass());
    if(!Display)return nullptr;
    Display->Source=Panel;
    Display->Record=Sign;
    auto* Surface=NewObject<UWidgetComponent>(Host);
    Host->AddInstanceComponent(Surface);
    Surface->SetupAttachment(Host->GetRootComponent());
    const bool Clue=Sign!=INDEX_NONE;
    Surface->SetRelativeLocation(FVector(Clue?1.8:7.15,0,0));
    Surface->SetRelativeScale3D(FVector(Clue?.14:.22));
    Surface->SetWidgetSpace(EWidgetSpace::World);
    Surface->SetDrawSize(Clue?FVector2D(1000,286):FVector2D(1000,1000));
    Surface->SetWindowFocusable(false);
    Surface->SetGenerateOverlapEvents(false);
    Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Surface->SetCanEverAffectNavigation(false);
    Surface->SetCastShadow(false);
    Surface->SetRedrawTime(Panel->PuzzleKind==EWiraPuzzleKind::Timing?0.f:Clue?.066f:.05f);
    Surface->SetTickWhenOffscreen(false);
    Surface->SetBlendMode(EWidgetBlendMode::Opaque);
    Surface->SetMaterial(0,Glass);
    Surface->SetWidget(Display);
    Surface->RegisterComponent();
    return Surface;
}
TSharedRef<SWidget> UWiraHoloDisplay::RebuildWidget(){return SNew(SSpacer);}
int32 UWiraHoloDisplay::NativePaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const
{
    using namespace WiraGlass;
    auto* P=Source.Get();
    if(!P)return Layer;
    FGlass G{Geo,Out,Layer};
    const auto& S=P->GuideState();
    const int K=int(P->PuzzleKind);
    const float Time=GetWorld()->GetTimeSeconds();
    const float Phase=FMath::Frac(Time*.61f);
    const float Age=Time-P->StrokeTime;
    const bool Done=S.Solved;
    const auto Tone=Done?Mint:Ice;
    const TCHAR* Names[]={TEXT("STALL"),TEXT("STAFF"),TEXT("CRATES")};
    const int Count=int(bool(S.Clues&1))+int(bool(S.Clues&2))+int(bool(S.Clues&4));
    if(Record>=0)
    {
        if(Record>=3)return Layer;
        const bool Read=(S.Clues&(1u<<Record))!=0;
        const bool Hot=P->FocusedSign==Record;
        const bool Scan=Read && P->Stroke==10+Record && Age<.44f;
        const auto C=Read?Mint:Hot?Paper:Ice;
        G.Field(1000,286,Time,C);
        G.Panel(138,143,195,200,Ink,C,Hot?7:3);
        G.Arc(138,143,77,10,342,C,4);
        G.Arc(138,143,87,360*Phase,360*Phase+75,C,6);
        if(!Read || Scan)
        {
            G.Arc(138,135,25,180,360,Gold,7);
            G.Fill(103,133,70,50,Gold);G.Fill(134,145,8,22,Ink);
        }
        else G.Type(138,142,FString::FromInt(S.Target[Record]),70,Mint,115);
        G.Insignia(297,54,C);
        G.Type(500,54,FString::Printf(TEXT("WIRA   /   FILE  0%d"),Record+1),24,C,310);
        G.Type(510,128,Names[Record],55,Paper,420);
        G.Type(495,207,Scan?TEXT("DECODING..."):Read?TEXT("VERIFIED"):TEXT("ENCRYPTED"),28,Read?Mint:Gold,380);
        G.Fill(735,36,3,207,Rim);
        for(int I=0;I<12;++I)G.Fill(774+I*15,58,4+(I%3)*2,40,Read || Phase*12>I?C:Rim);
        G.Type(863,144,Read?TEXT("READ"):TEXT("UNREAD"),26,Read?Mint:Paper,183);
        G.Type(863,200,Hot?TEXT("LMB / E"):Read?TEXT("REVIEW"):TEXT("AIM TO READ"),22,C,210);
        if(Scan)G.Fill(32+930*Age/.44f,26,8,235,Paper);
        return Layer;
    }
    G.Field(1000,1000,Time,Tone);
    G.Insignia(80,66,Tone);
    G.Type(291,66,TEXT("WIRA   /   CYBER POLICE"),22,Tone,347);
    for(int I=0;I<10;++I)G.Track(691+I*17,76,701+I*17,52,Phase*10>I?Tone:Rim,6);
    G.Type(911,65,FString::Printf(TEXT("0%d"),K+1),32,Tone,74);
    G.Fill(55,103,890,3,Rim);
    G.Type(500,161,UWiraAssistDisplay::SectionName(K),43,Paper,886);
    if(Done)
    {
        const float T=FMath::Clamp(Age*1.7f,0.f,1.f);
        G.Arc(500,426,132,-90,270,Rim,9);
        G.Arc(500,426,132,-90,-90+360*T,Mint,12);
        for(int I=0;I<40;++I)G.Line({G.Radial(500,426,150,I*9),G.Radial(500,426,166,I*9)},I<40*T?Mint:Rim,6);
        G.Line({{431,422},{482,475},{579,374}},Mint,20);
        G.Type(500,627,UWiraAssistDisplay::ResultName(K),40,Mint,881);
        G.Type(500,696,P->IsTrainingExercise()?TEXT("TRAINING LINK ONLINE"):TEXT("REPAIR VERIFIED   /   CODEX READY"),28,Paper,833);
        for(int I=0;I<20;++I)G.Fill(104+I*40,848,31,20,I<20*T?Mint:Rim);
        return Layer;
    }
    const auto Keys=Layout(K);
    auto Face=[&](int I,bool Active=false,bool Disabled=false)
    {
        const auto& B=Keys[Keys.IndexOfByPredicate([I](const FWiraKeyFace& A){return A.Index==I;})];
        bool Hot=P->FocusedKey()==I;
        bool Pulse=P->Stroke==I && Age<.2f;
        FLinearColor Color=Disabled?Grey:Pulse?(P->bStrokeRejected?Alert:Mint):Hot?Paper:Active?Mint:Ice;
        G.Panel(B.X,B.Y,B.W,B.H,Disabled?Ink:Pulse?Color*.17f:Hot?FLinearColor(.012,.174,.263):Active?FLinearColor(.008,.105,.089):Pool,Color,Hot?7:3);
        G.Fill(B.X-B.W*.28f,B.Y-B.H*.5f,B.W*.56f,Hot?10:5,Color);
        if(Hot)G.Fill(B.X-B.W*.42f+B.W*.6f*Phase,B.Y+B.H*.5f-9,B.W*.22f,8,Color);
        if(Pulse)G.Fill(B.X-B.W*.46f,B.Y+B.H*.5f-14,B.W*.92f*(1-Age/.2f),8,Color);
        return Color;
    };
    auto Caption=[&](const FString& Text){G.Type(500,224,Text,26,Soft,911);};
    auto Action=[&](const FString& Text,bool Disabled=false)
    {
        const auto& B=Keys.Last();
        G.Type(B.X,B.Y,Text,32,Face(9,false,Disabled),B.W-38);
    };
    switch(K)
    {
    case 0:
        Caption(FString::Printf(TEXT("MARKET LOCK    /    %d OF 3 RECORDS SAVED"),Count));
        for(int I=0;I<3;++I)
        {
            auto C=Face(I);
            const float X=Keys[I].X;
            bool Saved=(S.Clues&(1u<<I))!=0;
            G.Type(X,357,Names[I],27,Paper,238);
            G.Arc(X,444,67,-217,37,Rim,5);
            G.Arc(X,444,67,-217,-217+25.4f*(S.Digits[I]+1),C,7);
            G.Type(X,448,FString::FromInt(S.Digits[I]),74,Paper,127);
            G.Type(X,536,TEXT("+ 1"),26,C,160);
            G.Type(X,619,Saved?FString::Printf(TEXT("FILE   %d"),S.Target[I]):TEXT("UNREAD"),29,Saved?Mint:Gold,236);
        }
        Action(Count<3?TEXT("LOCKED   /   READ FILES"):TEXT("CONFIRM CODE"),Count!=3);
        break;

    case 1:
    case 6:
    {
        const bool Circuit=K==1;
        const unsigned Mask=Circuit?WiraPuzzleRules::Powered(S.Tiles):S.Codex.Firewall;
        int Live=0;
        for(int I=0;I<9;++I)Live+=int((Mask>>I)&1);
        Caption(Circuit?TEXT("IN   /   Rotate matching paths to OUT"):
            FString::Printf(TEXT("%d / 9 ONLINE     +     Toggle a cross"),Live));
        const int DX[]={0,1,0,-1},DY[]={-1,0,1,0};
        for(int I=0;I<9;++I)
        {
            const auto& B=Keys[I];
            const bool On=(Mask&(1<<I))!=0;
            for(int D=1;D<=2;++D)
            {
                if((D==1 && I%3==2) || (D==2 && I>=6))continue;
                int J=I+(D==1?1:3);
                if(Circuit && (!(S.Tiles[I]&(1<<D)) || !(S.Tiles[J]&(1<<((D+2)%4)))))continue;
                // End the wire at the bezel. Slate batches lines separately from panel fills.
                const float EdgeX=DX[D]*B.W*.5f, EdgeY=DY[D]*B.H*.5f;
                G.Track(B.X+EdgeX,B.Y+EdgeY,Keys[J].X-EdgeX,Keys[J].Y-EdgeY,On && (Mask&(1<<J))?Mint:Rim,8);
            }
        }
        for(int I=0;I<9;++I)
        {
            const auto& B=Keys[I];
            const bool On=(Mask&(1<<I))!=0;
            const float X=B.X,Y=B.Y;
            const bool Block=Circuit && S.Tiles[I]==0;
            Face(I,On,Block);
            if(Block){G.Type(X,Y,TEXT("FIXED"),21,Grey,128);continue;}
            if(Circuit)
            {
                const auto C=On?Mint:Gold;
                for(int D=0;D<4;++D)if(S.Tiles[I]&(1<<D))
                {
                    const float X2=X+DX[D]*78,Y2=Y+DY[D]*60;
                    G.Track(X,Y,X2,Y2,C,13);
                    if(On)
                    {
                        float A=FMath::Frac(Time*1.7f+I*.185f);
                        G.Fill(FMath::Lerp(X,X2,A)-7,FMath::Lerp(Y,Y2,A)-7,14,14,Paper);
                    }
                }
                G.Arc(X,Y,19,0,360,C,9);
                G.Type(X+46,Y-33,FString::FromInt(I+1),15,Paper,36);
            }
            else
            {
                const bool Link=P->FocusedKey()>=0 && (WiraCodexRules::ToggleMask(P->FocusedKey())&(1<<I));
                G.Arc(X,Y,47,Link?0:30,Link?360:320,Link?Paper:On?Mint:Grey,Link?6:4);
                G.Type(X,Y-19,FString::FromInt(I+1),21,Paper,82);
                G.Type(X,Y+16,On?TEXT("ON"):TEXT("OFF"),20,On?Mint:Gold,83);
            }
        }
        if(Circuit)
        {
            G.Track(126,374,218,374,Ice,10);
            G.Track(782,666,874,666,Mask&256?Mint:Gold,10);
            G.Type(126,327,TEXT("IN"),30,Ice,120);
            G.Type(879,620,TEXT("OUT"),27,Gold,132);
            G.Type(500,775,TEXT("GREEN   POWERED       /       AMBER   OPEN"),21,Soft,777);
        }
        break;
    }
    case 2:
    {
        Caption(S.Selected<0?TEXT("Order the shipment log   /   Earliest first"):TEXT("Select a second record to swap"));
        const TCHAR* Times[]={TEXT("20:10"),TEXT("20:25"),TEXT("20:40"),TEXT("21:00")};
        const TCHAR* Events[]={TEXT("Aid arrives"),TEXT("Reroute approved"),TEXT("Private delivery"),TEXT("Records erased")};
        G.Track(99,345,99,628,Rim,5);
        for(int I=0;I<4;++I)
        {
            const float Y=Keys[I].Y;
            const bool Chosen=S.Selected==I;
            int R=S.Records[I];
            auto C=Face(I,Chosen);
            G.Arc(99,Y,20,0,360,Chosen?Gold:C,5);
            G.Type(99,Y,FString::FromInt(I+1),18,Paper,33);
            G.Type(244,Y,Times[R],31,Chosen?Mint:Ice,146);
            G.Fill(342,Y-24,3,48,Rim);
            G.Type(547,Y,Events[R],27,Paper,385);
            G.Type(810,Y,Chosen?TEXT("HELD"):TEXT("SWAP"),21,Chosen?Gold:C,133);
        }
        Action(TEXT("VERIFY ORDER"));
        break;
    }
    case 3:
    {
        const auto& A=S.Industrial;
        Caption(TEXT("Balance all three gauges    /    Linked valves"));
        const int L[]={60,50,45},H[]={70,60,55};
        auto Old=A;
        if(Age<.24f && P->Stroke>=0 && P->Stroke<6 && A.LastAction==WiraIndustrialRules::Action::Changed)
            Old.Valves[P->Stroke/2]+=P->Stroke%2?-1:1;
        for(int I=0;I<3;++I)
        {
            const int V=A.Pressures()[I];
            const bool OK=V>=L[I] && V<=H[I];
            const float X=215+285*I,Y=420;
            G.Arc(X,Y,105,135,405,Rim,16);
            G.Arc(X,Y,105,135+2.7f*L[I],135+2.7f*H[I],Mint,18);
            for(int J=0;J<=10;++J)G.Line({G.Radial(X,Y,117,135+J*27),G.Radial(X,Y,125,135+J*27)},Soft,3);
            float Needle=135+2.7f*FMath::Lerp(float(Old.Pressures()[I]),float(V),FMath::Clamp(Age/.24f,0.f,1.f));
            G.Line({G.Radial(X,Y,75,Needle),G.Radial(X,Y,121,Needle)},Paper,8);
            G.Type(X,Y-20,FString::FromInt(V),46,OK?Mint:Paper,127);
            G.Type(X,Y+39,FString::Printf(TEXT("%d - %d"),L[I],H[I]),22,OK?Mint:Gold,144);
            G.Type(X,526,FString::Printf(TEXT("%c   %d/4    %s"),'A'+I,A.Valves[I],OK?TEXT("OK"):V<L[I]?TEXT("LOW"):TEXT("HIGH")),22,OK?Mint:Gold,250);
            for(int J=0;J<2;++J)
            {
                int N=I*2+J;
                auto C=Face(N,false,A.Valves[I]==(J?4:0));
                G.Type(Keys[N].X,606,J?TEXT("+"):TEXT("-"),46,C,93);
            }
        }
        Action(TEXT("CONFIRM PRESSURE"));
        break;
    }
    case 4:
    {
        const auto& A=S.Industrial;
        const float Half=WiraIndustrialRules::State::Window(P->TimingWindowHalfWidth);
        Caption(TEXT("Lock each signal inside the marked window"));
        for(int I=0;I<3;++I)
        {
            const float Y=Keys[I].Y;
            const bool Lock=A.Locked[I],Ready=WiraIndustrialRules::State::InWindow(A.Phases[I],Half);
            const auto C=Lock?Mint:Ready?Ice:Gold;
            G.Type(110,Y,FString::Chr('A'+I),35,Paper,66);
            G.Fill(164,Y-45,449,90,Ink);G.Fill(388-Half*449,Y-45,898*Half,90,FLinearColor(.012,.166,.114));
            for(int J:{-1,1})G.Fill(388+J*Half*449,Y-51,4,102,Mint);
            TArray<FVector2f> Wave;
            for(int J=0;J<=72;++J)Wave.Emplace(164+449*J/72.f,Y+FMath::Sin((J/72.f-A.Phases[I])*(I+2)*6.283f)*23);
            G.Line(MoveTemp(Wave),Lock?Mint:Soft,4);
            const float SignalX=164+449*A.Phases[I];
            G.Fill(SignalX-5,Y-52,10,104,C);G.Fill(SignalX-14,Y-57,28,10,Paper);
            Face(I,Lock,Lock);
            G.Type(780,Y,Lock?TEXT("LOCKED"):Ready?TEXT("READY"):TEXT("WAIT"),29,C,215);
        }
        break;
    }
    case 5:
    {
        const auto& A=S.Industrial;
        Caption(A.Carrying?TEXT("CORE ATTACHED    /    Return to DOCK"):TEXT("Move hook to CORE   /   LIFT then DROP"));
        for(int I=0;I<16;++I)
        {
            const float X=158+I%4*94,Y=365+I/4*95;
            const bool Hook=A.CraneCell==I,Block=WiraIndustrialRules::State::Blocked(I);
            G.Fill(X-43,Y-43,86,86,Hook?Rim:Block?Ink:Pool);
            if(Block)
            {
                G.Track(X-26,Y-26,X+26,Y+26,Grey,9);G.Track(X+26,Y-26,X-26,Y+26,Grey,9);
            }
            if(Hook)
            {
                G.Arc(X,Y,36,0,360,A.Carrying?Mint:Ice,6);
                G.Type(X,Y-(I==15||I==0?11:0),A.Carrying?TEXT("HC"):TEXT("H"),23,Paper,71);
            }
            if(!I || (I==15 && !A.Carrying))
                G.Type(X,Y+(Hook?18:0),I?TEXT("CORE"):TEXT("DOCK"),Hook?14:20,I?Gold:Mint,77);
        }
        G.Type(296,735,TEXT("H   HOOK     HC   LOADED     X   BLOCKED"),21,Soft,412);
        for(int I=0;I<4;++I)
        {
            const auto& B=Keys[I];auto C=Face(I);
            float D=-90+I*90;
            auto Nose=G.Radial(B.X,B.Y,28,D);
            G.Line({G.Radial(B.X,B.Y,28,D+180),Nose},C,7);
            G.Line({G.Radial(Nose.X,Nose.Y,32,D+136),Nose,G.Radial(Nose.X,Nose.Y,32,D-136)},C,7);
        }
        G.Type(629,724,A.Carrying?TEXT("DROP"):TEXT("LIFT"),30,Face(4,A.Carrying),194);
        Face(5);G.Type(836,724,TEXT("RESET"),23,Gold,127);
        break;
    }
    case 7:
    {
        const auto& M=S.Codex;
        Caption(M.Playing?TEXT("PLAYBACK   /   Watch the flashes"):M.HasSeen?TEXT("YOUR TURN   /   Repeat all five"):TEXT("Play the five signals first"));
        const int Lit=M.LitSignal(P->MemorySignalSeconds);
        for(int I=0;I<5;++I)
        {
            const int PlaybackIndex=int(M.PlaybackSeconds/WiraCodexRules::State::Interval(P->MemorySignalSeconds));
            G.Fill(192+I*127,289,108,19,M.Playing && PlaybackIndex==I?Gold:M.Matched>I?Mint:Rim);
        }
        for(int I=0;I<4;++I)
        {
            float X=Keys[I].X;const bool Flash=Lit==I;
            Face(I,Flash,!Flash&&(M.Playing || !M.HasSeen));
            if(Flash)G.Fill(X-67,396,134,160,Ice);
            G.Type(X,469,FString::Chr('A'+I),63,Flash?Night:Paper,132);
            if(Flash)G.Type(X,529,TEXT("SIGNAL"),18,Night,120);
        }
        G.Type(500,699,M.Playing?TEXT("RESTART SIGNAL"):M.HasSeen?TEXT("REPLAY"):TEXT("PLAY SIGNAL"),30,Face(4),489);
        break;
    }
    case 8:
    {
        Caption(TEXT("Keep signed, matching and clean records"));
        for(int I=0;I<6;++I)
        {
            const auto& R=WiraCodexRules::Records()[I];
            const bool On=(S.Codex.SelectedRecords&(1u<<I))!=0;
            const float Y=Keys[I].Y;
            Face(I,On);
            G.Type(144,Y,FString::Chr('A'+I),23,Ice,44);
            G.Type(289,Y,R.Signed?TEXT("SIGNED"):TEXT("UNSIGNED"),22,Paper,210);
            G.Type(490,Y,FString::Printf(TEXT("%02d / %02d"),R.Expected,R.Actual),24,Paper,167);
            G.Type(669,Y,R.Untampered?TEXT("CLEAN"):TEXT("ALTERED"),22,Paper,159);
            G.Type(818,Y,On?TEXT("KEEP"):TEXT("+"),22,On?Mint:Soft,132);
        }
        Action(TEXT("VERIFY RECORDS"));
        break;
    }

    }
    G.Fill(56,817,888,2,Rim);
    const bool Event=Age<1.8f;
    G.Type(500,876,Event?P->GetRoomNotice().ToString():P->ControlVerb(),27,Event?(P->bStrokeRejected?Alert:Mint):Paper,880);
    G.Type(500,947,TEXT("LMB  /  E     OPERATE             H     ASSIST"),22,Soft,845);
    return Layer;
}
