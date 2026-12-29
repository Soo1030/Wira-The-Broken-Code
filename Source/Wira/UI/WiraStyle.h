#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "Brushes/SlateNoResource.h"
namespace WiraStyle
{
inline FSlateColor Ink(const TCHAR* Hex){return FSlateColor(FLinearColor::FromSRGBColor(FColor::FromHex(Hex)));}
inline FSlateBrush Brush(const FString& Name,float Margin=0)
{
    FSlateBrush B;
    const FString Folder=Name.StartsWith(TEXT("T_Icon_")) || Name.StartsWith(TEXT("T_HP_")) ||
        Name.StartsWith(TEXT("T_Reticle_")) || Name.StartsWith(TEXT("T_Weapon_")) ||
        Name.StartsWith(TEXT("T_Visor_")) || Name.StartsWith(TEXT("T_Panel_")) ||
        Name.StartsWith(TEXT("T_Toast_")) || Name==TEXT("T_KeyCap_Frame") || Name==TEXT("T_HitDirection_Arc") ? TEXT("Hud42/") : TEXT("UI/");
    auto* Texture=LoadObject<UTexture2D>(nullptr,*(TEXT("/Game/Wira/Campaign/")+Folder+Name+TEXT(".")+Name));
    if(Texture)
    {
        B.SetResourceObject(Texture);
        // Async Editor texture compilation can report the placeholder size on the first frame.
        FVector2D Size(Texture->GetSizeX(),Texture->GetSizeY());
        if(Name.StartsWith(TEXT("btn_")))Size={360,68};
        else if(Name.StartsWith(TEXT("menu_panel")))Size={460,560};
        else if(Name==TEXT("hud_panel_bg"))Size={520,260};
        else if(Name==TEXT("objective_panel_bg"))Size={340,180};
        else if(Name==TEXT("hud_hp_frame"))Size={300,32};
        else if(Name==TEXT("enemy_hp_frame"))Size={220,20};
        else if(Name==TEXT("boss_hp_frame"))Size={640,36};
        B.ImageSize=Size;
        B.DrawAs=Margin>0?ESlateBrushDrawType::Box:ESlateBrushDrawType::Image;
        B.Margin=FMargin(Margin/FMath::Max(1.,Size.X),Margin/FMath::Max(1.,Size.Y));
    }
    return B;
}
}
