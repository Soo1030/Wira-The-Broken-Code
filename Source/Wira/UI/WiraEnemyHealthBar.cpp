#include "UI/WiraEnemyHealthBar.h"
#include "UI/WiraStyle.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ProgressBar.h"
TSharedRef<SWidget> UWiraEnemyHealthBar::RebuildWidget()
{
    if (!WidgetTree) WidgetTree=NewObject<UWidgetTree>(this,TEXT("WidgetTree"));
    auto* Root=WidgetTree->ConstructWidget<UOverlay>();WidgetTree->RootWidget=Root;
    Bar=WidgetTree->ConstructWidget<UProgressBar>();
    FProgressBarStyle Look;
    Look.SetBackgroundImage(FSlateNoResource()).SetFillImage(WiraStyle::Brush(TEXT("enemy_hp_fill")));
    Bar->SetWidgetStyle(Look);Bar->SetFillColorAndOpacity(FLinearColor::White);
    auto* S=Root->AddChildToOverlay(Bar);S->SetPadding(3);S->SetHorizontalAlignment(HAlign_Fill);S->SetVerticalAlignment(VAlign_Fill);
    auto* Frame=WidgetTree->ConstructWidget<UImage>();
    Frame->SetBrush(WiraStyle::Brush(TEXT("enemy_hp_frame"),6));
    S=Root->AddChildToOverlay(Frame);S->SetHorizontalAlignment(HAlign_Fill);S->SetVerticalAlignment(VAlign_Fill);
    return Super::RebuildWidget();
}
void UWiraEnemyHealthBar::SetHealthFraction(float Value) { if (Bar) Bar->SetPercent(FMath::Clamp(Value,0.0f,1.0f)); }
