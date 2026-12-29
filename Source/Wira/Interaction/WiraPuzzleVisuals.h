#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
namespace WiraPuzzleVisuals
{
// Called only from actor constructors. TextRender keeps a hard reference for cooking.
inline void SetupTextMaterial(UTextRenderComponent* Component)
{
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> FontMaterial(
        TEXT("/Game/Wira/Rooms06/M_WiraRoomText.M_WiraRoomText"));
    if(FontMaterial.Succeeded()) Component->SetTextMaterial(FontMaterial.Object);
}
inline FLinearColor Accent(int Stage)
{return Stage==2?FLinearColor(1.f,.47f,.08f):Stage==3?FLinearColor(.52f,.25f,1.f):FLinearColor(.02f,.8f,1.f);}
inline void Skin(UStaticMeshComponent* Mesh,UMaterialInterface* Base,FLinearColor Tint)
{
    if(!Mesh||!Base)return;
    auto* MID=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
    if(!MID)MID=Mesh->CreateDynamicMaterialInstance(0,Base);
    if(MID)MID->SetVectorParameterValue(TEXT("Tint"),Tint);
}
inline void Text(UTextRenderComponent* T,float Size)
{
    SetupTextMaterial(T);
    T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);T->SetWorldSize(Size);
    T->SetTextRenderColor(FColor(220,238,255));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);T->SetCastShadow(false);
}
inline FColor Ink(FColor Old)
{
    if(Old==FColor::Black)return FColor(222,237,253);
    if(Old.G>Old.R&&Old.G>Old.B)return FColor(62,245,174);
    if(Old.B>Old.R&&Old.B>Old.G)return FColor(75,215,255);
    if(Old.R>Old.G)return FColor(255,192,85);
    return FColor(155,177,199);
}
}
