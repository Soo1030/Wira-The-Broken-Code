#pragma once
#include "CoreMinimal.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

// Shared instrument markings. Everything is painted into one unlit surface per device.
namespace WiraGlass
{
inline const FLinearColor Night(.002,.009,.026), Ink(.005,.026,.052), Pool(.008,.066,.109),
    Grid(.010,.052,.085), Rim(.025,.23,.32), Ice(.025,.83,1), Paper(.85,.97,1),
    Soft(.37,.72,.86), Grey(.245,.355,.425), Mint(.06,1,.51), Gold(1,.59,.088), Alert(1,.115,.072);
struct FGlass
{
    using V=FVector2f;
    using C=FLinearColor;
    const FGeometry& Geo;
    FSlateWindowElementList& Out;
    int32 Depth;
    const FSlateBrush* Brush=FCoreStyle::Get().GetBrush("WhiteBrush");
    TSharedRef<FSlateFontMeasure> Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    void Fill(float X,float Y,float W,float H,C Tint) const
    {
        if(W<=0 || H<=0)return;
        FSlateDrawElement::MakeBox(Out,Depth,Geo.ToPaintGeometry(V(W,H),FSlateLayoutTransform(V(X,Y))),Brush,ESlateDrawEffect::None,Tint);
    }
    void Line(TArray<V> Points,C Tint,float Size=3.f) const
    {
        FSlateDrawElement::MakeLines(Out,Depth,Geo.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,Tint,true,Size);
    }
    void Track(float X,float Y,float X2,float Y2,C Tint,float Size=3.f) const
    {Line({V(X,Y),V(X2,Y2)},Tint,Size);}
    V Radial(float X,float Y,float Radius,float Degrees) const
    {
        float A=FMath::DegreesToRadians(Degrees);
        return {X+Radius*FMath::Cos(A),Y+Radius*FMath::Sin(A)};
    }
    void Arc(float X,float Y,float Radius,float From,float To,C Tint,float Size=3.f) const
    {
        if(FMath::Abs(To-From)<.5f)return;
        TArray<V> P;
        int Count=FMath::Max(3,FMath::CeilToInt(FMath::Abs(To-From)/6.f));
        P.Reserve(Count+1);
        for(int I=0;I<=Count;++I)P.Add(Radial(X,Y,Radius,FMath::Lerp(From,To,float(I)/Count)));
        Line(MoveTemp(P),Tint,Size);
    }
    void Type(float X,float Y,const FString& Caption,int32 Size,C Tint,float Limit,bool Bold=true) const
    {
        if(Caption.IsEmpty())return;
        auto Font=FCoreStyle::GetDefaultFontStyle(Bold?"Bold":"Regular",Size);
        auto Extent=Measure->Measure(Caption,Font);
        if(Extent.X>Limit)
        {
            Font.Size=FMath::Max(10,FMath::FloorToInt(Size*Limit/Extent.X));
            Extent=Measure->Measure(Caption,Font);
        }
        FSlateDrawElement::MakeText(Out,Depth,Geo.ToPaintGeometry(V(Extent.X+2,Extent.Y+2),
            FSlateLayoutTransform(V(X-Extent.X*.5f,Y-Extent.Y*.5f))),Caption,Font,ESlateDrawEffect::None,Tint);
    }
    void Panel(float X,float Y,float W,float H,C Face,C Edge,float Weight=3.f) const
    {
        float L=X-W/2,R=X+W/2,T=Y-H/2,B=Y+H/2,D=FMath::Min(18.f,H*.2f);
        Fill(L+D,T,W-2*D,H,Face);Fill(L,T+D,D,H-D,Face);Fill(R-D,T,D,H-D,Face);
        for(int I=0;I<6;++I)
        {
            Fill(L+D*(5-I)/6,T+D*I/6,D*(1+I)/6,D/6,Face);
            Fill(R-D,B-D*(I+1)/6,D*(1+I)/6,D/6,Face);
        }
        Line({V(L,T+D),V(L+D,T),V(R,T),V(R,B-D),V(R-D,B),V(L,B),V(L,T+D)},Edge,Weight);
    }
    void Field(float W,float H,float T,C Accent) const
    {
        Fill(0,0,W,H,Night);
        for(int I=0;I<8;++I)Fill(0,I*H/8,W,H/8,C(.002,.012+.003*(7-I),.026+.004*(7-I)));
        for(float X=20;X<W;X+=48)Fill(X,0,1.6,H,Grid);
        for(float Y=20;Y<H;Y+=48)Fill(0,Y,W,1.6,Grid);
        Fill(10,10+(H-24)*FMath::Frac(T*.21f),W-20,3,Accent*.16f);
        for(int I=0;I<4;++I)
        {
            float X=I%2?W-10:10,Y=I>1?H-10:10,S=I%2?-1:1,U=I>1?-1:1;
            Line({V(X+S*90,Y),V(X+S*22,Y),V(X,Y+U*22),V(X,Y+U*66)},Accent,5);
        }
    }
    void Insignia(float X,float Y,C Tint) const
    {
        Line({V(X,Y-22),V(X+23,Y-15),V(X+19,Y+8),V(X,Y+25),V(X-19,Y+8),V(X-23,Y-15),V(X,Y-22)},Tint,3);
        Line({V(X-13,Y-8),V(X-7,Y+7),V(X,Y-2),V(X+7,Y+7),V(X+13,Y-8)},Tint,4);
    }
};
}
