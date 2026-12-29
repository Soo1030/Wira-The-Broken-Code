#include "UI/WiraHUD.h"
#include "Characters/WiraVRCharacter.h"
#include "UI/WiraPlayerController.h"
#include "Characters/WiraCharacter.h"
#include "Game/WiraGameMode.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void AWiraHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas || !GEngine)return;
    auto* PC=Cast<AWiraPlayerController>(GetOwningPlayerController());
    if(!PC)
    {
        Canvas->DrawText(GEngine->GetSmallFont(),TEXT("Set GameMode > Player Controller Class to WiraPlayerController for the v3 menu/HUD."),20,20);
        return;
    }
    if(PC->IsMenuOpen())return;
    auto* Officer=Cast<AWiraCharacter>(PC->GetPawn());
    auto* Scanner=Officer?Officer->GetDetective():nullptr;
    if(!Scanner || Cast<AWiraVRCharacter>(Officer))return;
    const auto* Mission=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(!Mission || !Mission->IsGameplayActive() || Mission->IsPuzzleVisitActive())return;

    if(!Scanner->IsEnabled())
    {
        if(Mission->IsFrontEndMenu() || !Officer->IsLocallyControlled() || Officer->GetHealth()<=0)return;
        const float S=FMath::Max(1.f,FMath::RoundToFloat(Canvas->ClipY/720.f));
        const float X=Canvas->ClipX*.5f,Y=Canvas->ClipY*.5f,A=1-Scanner->EffectAlpha();
        for(int I=0;I<2;++I)
        {
            const float W=(I?1:2)*S,L=(I?6:7)*S;
            const auto Ink=I?FLinearColor(.8,.97,1,A):FLinearColor(0,.014,.035,.85*A);
            DrawRect(Ink,X-W,Y-L,W*2,L*2);
            DrawRect(Ink,X-L,Y-W,L*2,W*2);
        }
        return;
    }
    // Match BuildCampaign's ScaleToFit canvas. Only project targets already approved by the scanner.
    const double Scale=FMath::Min(Canvas->ClipX/1280.,Canvas->ClipY/720.);
    if(Scale<=0.)return;
    const FVector2D Margin((Canvas->ClipX-1280*Scale)*.5,(Canvas->ClipY-720*Scale)*.5);
    auto Screen=[&](const FVector& Projection){return (FVector2D(Projection)-Margin)/Scale;};
    auto Rect=[&](double X,double Y,double W,double H,FLinearColor Ink)
    { DrawRect(Ink,Margin.X+X*Scale,Margin.Y+Y*Scale,W*Scale,H*Scale); };
    const FLinearColor Back(.003f,.013f,.033f,.94f);
    auto* Font=GEngine->GetMediumFont();
    const float Pulse=Scanner->Pulse();
    if(Pulse>0)
        for(int I=0;I<48;++I)
        {
            const FVector2D Center(Canvas->ClipX*.5,Canvas->ClipY*.5);
            const auto Point=[&](int J){const float A=J*PI/24;
                return Center+FVector2D(FMath::Cos(A),FMath::Sin(A))*(Scale*(28+185*(1-Pulse)));};
            const auto A=Point(I),B=Point(I+1);
            DrawLine(A.X,A.Y,B.X,B.Y,FLinearColor(.1,.8,1,.42*Pulse),1.5*Scale);
        }
    const int Sector=Scanner->SignalSector();
    if(Sector>=0 && !Scanner->FocusActor())
    {
        const float A=Sector*PI/4;
        const FVector2D C=Margin+FVector2D(640+282*FMath::Sin(A),360-93*FMath::Cos(A))*Scale;
        const FLinearColor Gold(.12,.86,1,.95);
        DrawRect(FLinearColor(.004,.018,.037,.76),C.X-29*Scale,C.Y-15*Scale,58*Scale,45*Scale);
        for(int Bar=-2;Bar<=2;++Bar)
        {
            const double H=(10-3*FMath::Abs(Bar))*Scale;
            DrawRect(Gold,C.X+Bar*6*Scale,C.Y-H,3*Scale,H*2);
        }
        DrawText(TEXT("SIGNAL"),Gold,C.X-21*Scale,C.Y+11*Scale,Font,.86*Scale);
    }
    if(Scanner->Marks().IsEmpty())return;
    float SampleW=0,SampleH=0;
    GetTextSize(TEXT("Ag"),SampleW,SampleH,Font);
    if(SampleH<=0)return;
    // Case, objectives, vitals, prompt, feedback, reticle. Claim focused label space first.
    TArray<FBox2D,TInlineAllocator<12>> Busy;
    Busy.Emplace(FVector2D(15,15),FVector2D(481,243));
    Busy.Emplace(FVector2D(910,15),FVector2D(1265,242));
    Busy.Emplace(FVector2D(15,502),FVector2D(402,704));
    Busy.Emplace(FVector2D(393,455),FVector2D(907,531));
    Busy.Emplace(FVector2D(393,557),FVector2D(907,704));
    Busy.Emplace(FVector2D(620,340),FVector2D(660,380));
    // UMG DistanceTag is drawn at (738,346) with a 92x24 logical footprint.
    Busy.Emplace(FVector2D(732,340),FVector2D(836,376));
    if(Officer->GetFocusedInteractionPrompt().ToString().Contains(TEXT("Arrest suspect")))
        Busy.Emplace(FVector2D(584,357),FVector2D(696,467));

    int32 Count=0;
    for(bool Priority:{true,false})
    for(const FWiraScanMark& Mark:Scanner->Marks())
    {
        if(!Mark.Target.IsValid() || (Scanner->FocusActor()==Mark.Target.Get())!=Priority)continue;
        const FVector Point=Project(Mark.Center);
        const FVector2D C=Screen(Point);
        if(Point.Z<=0 || C.X<0 || C.X>1280 || C.Y<0 || C.Y>720)continue;
        if(++Count>5)return;
        // Project the volume, not the actor pivot. Bound the overlay when standing very close.
        FBox2D Bounds(ForceInit);
        Bounds+=C;
        for(int Corner=0;Corner<8;++Corner)
        {
            const FVector Sign(Corner&1?1:-1,Corner&2?1:-1,Corner&4?1:-1);
            const FVector P=Project(Mark.Center+Mark.Extent*Sign);
            if(P.Z>0)Bounds+=Screen(P);
        }
        const auto* Node=Cast<AWiraFieldNode>(Mark.Target.Get());
        const float Tail=Node?Scanner->FadeFor(Node):0;
        if(!Priority && Tail<=0)
        {
            // A single hollow diamond for a secondary signal. Never put a file name on it.
            if(C.X<38 || C.X>1242 || C.Y<42 || C.Y>670 ||
                Busy.ContainsByPredicate([&](const FBox2D& B){return B.IsInside(C);}))continue;
            if(Node && Node->IsLogged())continue;
            const auto Dot=Node?FLinearColor(.12,.86,1,.77):Mark.Color;
            const FVector2D P=Margin+C*Scale;
            for(float X:{-1.f,1.f})for(float Y:{-1.f,1.f})
                DrawLine(P.X+X*6*Scale,P.Y,P.X,P.Y+Y*6*Scale,Dot,1.8*Scale);
            continue;
        }
        if(Node)
        {
            const float Age=Scanner->FocusAge();
            const float T=Priority?FMath::SmoothStep(0.f,.19f,Age+.035f):Tail;
            const double Pop=Priority?.86+.14*T:1.;
            const bool Logged=Node->IsLogged(),Restored=Node->IsResolved() && Node->Gateway;
            const float Since=Logged?Scanner->GetWorldTime()-Node->VerifiedAt:1000;
            const float Fraction=Scanner->AnalysisProgress();
            const bool Confirm=Logged && Since<2.5f && !Restored;
            const bool Manual=Node->RequiresInspection() && Node->IsScanned() && !Logged;
            const auto Ink=Logged?FLinearColor(.14,1,.61):Manual?FLinearColor(1,.71,.22):FLinearColor(.12,.88,1);
            auto FadeInk=[&](FLinearColor V){V.A*=T;return V;};
            auto StrokeLine=[&](FVector2D A,FVector2D B,float Weight,FLinearColor V)
            {
                A=Margin+A*Scale; B=Margin+B*Scale;
                DrawLine(A.X,A.Y,B.X,B.Y,FadeInk(V),Weight*Scale);
            };
            const double Beat=FMath::Sin(Scanner->GetWorldTime()*3.8f);
            const double W=FMath::Clamp(Bounds.GetExtent().X+9.,38.,154.)+3*Beat+12*(1-T);
            const double H=FMath::Clamp(Bounds.GetExtent().Y+9.,28.,109.)+3*Beat+12*(1-T);
            for(double X:{-1.,1.})for(double Y:{-1.,1.})
            {
                const FVector2D Corner=C+FVector2D(X*W,Y*H);
                for(auto Leg:{FVector2D(-X*17,0),FVector2D(0,-Y*13)})
                {
                    StrokeLine(Corner,Corner+Leg,4,Back);
                    StrokeLine(Corner,Corner+Leg,2,Ink);
                }
            }
            if(Fraction>0)
                for(double D:{-1.,1.})
                {
                    const auto Tick=C+FVector2D(W*D,H*(2*Fraction-1));
                    StrokeLine(Tick,Tick-FVector2D(18*D,0),3,Ink);
                }
            const bool L=C.X>=620;
            const double Width=318*Pop, Height=142*Pop;
            const double X=L?FMath::Clamp(C.X-W-Width-62.,30.,238.):FMath::Clamp(C.X+W+62.,727.,1248.-Width);
            const double Y=FMath::Clamp(C.Y-88.-16*T,250.,Restored?318.:335.);
            Busy.Emplace(FVector2D(X,Y),FVector2D(X+Width,Y+Height));
            const auto Start=C+FVector2D((L?-1:1)*W,-H*.65);
            const FVector2D End(L?X+Width:X,Y+30*Pop);
            const FVector2D Elbow(End.X+(L?22:-22),End.Y);
            StrokeLine(Start,Elbow,1.5,Ink);StrokeLine(Elbow,End,1.5,Ink);
            Rect(Start.X-3,Start.Y-3,6,6,FadeInk(Ink));
            auto Block=[&](double U,double V,double DX,double DY,FLinearColor Color)
            {Rect(X+U*Pop,Y+V*Pop,DX*Pop,DY*Pop,FadeInk(Color));};
            Block(0,0,318,142,FLinearColor(.003,.017,.039,.79));
            Block(0,0,3,142,Ink);Block(0,0,87,2,Ink);Block(262,140,56,2,Ink);
            for(int K=0;K<5;++K)Block(218+K*6,12,3,8,K<2+Beat?Ink:FLinearColor(.1,.28,.36));
            auto Print=[&](const FString& Line,double V,double Size,FLinearColor Color,double U=15.,double Span=288.)
            {
                if(Line.IsEmpty())return;
                float TW=0,TH=0;
                GetTextSize(Line,TW,TH,Font);
                const double Factor=FMath::Min(Size/SampleH,Span/FMath::Max(1.f,TW))*Pop;
                DrawText(Line,FadeInk(Color),Margin.X+(X+U*Pop)*Scale,Margin.Y+(Y+V*Pop)*Scale,Font,Factor*Scale);
            };
            Print(TEXT("WIRA  //  CYBER INTELLIGENCE"),8,15,Ink,15,195);
            const float Meters=FVector::Dist(Officer->GetActorLocation(),Mark.Center)*.01;
            Print(FString::Printf(TEXT("%.1f m"),Meters),8,15,FLinearColor::White,259,47);
            const FString Name=Node->Label().ToUpper();
            Print(Logged || Manual || !Priority?Name:Name.Left(1+int32(Age*28)),29,25,FLinearColor::White);
            Print(Node->File.Fault.ToUpper(),58,17,FLinearColor(.74,.88,1));
            const auto Destination=Node->Destination();
            if(Restored)
            {
                Print(TEXT("SYSTEM RESTORED"),84,19,Ink);
                Print(Node->File.Completion,111,16,FLinearColor::White);
            }
            else if(Logged)
            {
                Print(Confirm && !Destination.IsEmpty()?TEXT("VERIFIED  /  GATEWAY ACTIVATED"):TEXT("EVIDENCE VERIFIED"),84,18,Ink);
                Print(Destination.IsEmpty()?Node->File.Report:TEXT("REPAIR  /  ")+Destination,111,17,FLinearColor::White);
                if(Confirm)Block(15,105,288*FMath::Clamp(Since*2.4f,0.f,1.f),2,Ink);
            }
            else if(Manual)
            {
                Print(TEXT("ANALYSED  /  [E] INSPECT"),85,18,Ink);
                Print(TEXT("Check seal at the next reader."),110,16,FLinearColor::White);
            }
            else
            {
                Print(FString::Printf(TEXT("HOLD FOCUS   /   ANALYSING  %d%%"),int(Fraction*100)),86,17,Ink);
                Block(15,116,288,5,FLinearColor(.08,.18,.26));Block(15,116,288*Fraction,5,Ink);
                for(int I=1;I<16;++I)Block(15+I*18,116,2,5,Back);
            }
            continue;
        }
        const double W=FMath::Clamp(Bounds.GetExtent().X+7.,21.,216.);
        const double H=FMath::Clamp(Bounds.GetExtent().Y+7.,21.,177.);
        const double Left=C.X-W, Right=C.X+W, Top=C.Y-H, Bottom=C.Y+H;
        const double Arm=FMath::Min(Priority?21.:13.,.55*FMath::Min(W,H));
        const double Stroke=Priority?2.8:1.9;
        const auto Tint=Mark.Color;
        for(double DX:{-1.,1.})
        for(double DY:{-1.,1.})
        {
            const double X=C.X+DX*W,Y=C.Y+DY*H;
            const double X0=X-(DX>0?Arm:0.),Y0=Y-(DY>0?Arm:0.);
            const double VX=X-(DX>0?Stroke:0.),HY=Y-(DY>0?Stroke:0.);
            Rect(X0-1,HY-1,Arm+2,Stroke+2,Back);
            Rect(VX-1,Y0-1,Stroke+2,Arm+2,Back);
            Rect(X0,HY,Arm,Stroke,Tint);
            Rect(VX,Y0,Stroke,Arm,Tint);
        }
        const float Progress=Priority?FMath::Clamp(Scanner->AnalysisProgress(),0.f,1.f):0.f;
        if(Progress>0)
        {
            // Twin travelling ticks leave the centre of the target and the crosshair clear.
            const double Y=Top+2*H*Progress;
            Rect(Left-3,Y-1,Arm,2,Tint);
            Rect(Right+3-Arm,Y-1,Arm,2,Tint);
        }
        const FString Tag=Progress>0?FString::Printf(TEXT("ANALYSING  %d%%"),FMath::FloorToInt(100*Progress)):
            Priority && !Mark.Status.IsEmpty()?Mark.Status:Mark.Label;
        if(Tag.IsEmpty())continue;
        float Tw=0,Th=0;
        GetTextSize(Tag,Tw,Th,Font);
        const double LetterScale=FMath::Min((Priority?18.:16.)/SampleH,198./FMath::Max(1.f,Tw));
        const double TagWidth=Tw*LetterScale+38;
        const double TagHeight=Progress>0?32.:26.;
        const double Above=Top-TagHeight-9;
        const double AlignedX=FMath::Clamp(C.X-.5*TagWidth,8.,1272.-TagWidth);
        const FVector2D Places[]={ {AlignedX,Above},{AlignedX,Bottom+9},
            {Right+9,C.Y-.5*TagHeight},{Left-TagWidth-9,C.Y-.5*TagHeight} };
        for(const auto& At:Places)
        {
            const double X=At.X,Y=At.Y;
            if(X<8 || Y<8 || X+TagWidth>1272 || Y+TagHeight>712)continue;
            const FBox2D Box(At-4.,At+FVector2D(TagWidth+4,TagHeight+4));
            if(Busy.ContainsByPredicate([&](const FBox2D& R){return R.Intersect(Box);}))continue;
            Busy.Add(Box);
            Rect(X,Y,TagWidth,TagHeight,Back);
            Rect(X,Y,2,TagHeight,Tint);
            if(Progress>0)
            {
                Rect(X+6,Y+25,TagWidth-12,3,FLinearColor(.05f,.12f,.19f));
                Rect(X+6,Y+25,(TagWidth-12)*Progress,3,Tint);
            }
            // Document, chip, warning triangle and check remain distinct without colour.
            auto Icon=[&](double AX,double AY,double BX,double BY)
            {
                DrawLine(Margin.X+(X+16+AX)*Scale,Margin.Y+(Y+13+AY)*Scale,
                    Margin.X+(X+16+BX)*Scale,Margin.Y+(Y+13+BY)*Scale,Tint,1.7*Scale);
            };
            switch(Mark.Kind)
            {
                case EWiraScanKind::Evidence:
                    Icon(-5,-6,5,-6);Icon(-5,-6,-5,6);Icon(-5,6,5,6);Icon(5,-6,5,6);
                    Icon(-2,-2,2,-2);Icon(-2,2,1,2);break;
                case EWiraScanKind::Technology:
                    Icon(-4,-4,4,-4);Icon(-4,-4,-4,4);Icon(-4,4,4,4);Icon(4,-4,4,4);
                    Icon(0,-7,0,-4);Icon(0,4,0,7);Icon(-7,0,-4,0);Icon(4,0,7,0);break;
                case EWiraScanKind::Suspect:
                    Icon(-7,6,0,-6);Icon(0,-6,7,6);Icon(7,6,-7,6);Icon(0,-1,0,3);break;
                case EWiraScanKind::Verified:
                    Icon(-6,0,-2,4);Icon(-2,4,6,-5);break;
            }
            DrawText(Tag,FLinearColor::White,Margin.X+(X+29)*Scale,
                Margin.Y+(Y+13-Th*LetterScale*.5)*Scale,Font,LetterScale*Scale);
            break;
        }
    }
}
