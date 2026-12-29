#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WiraHoloDisplay.generated.h"

class AWiraPuzzleStation;
class UWidgetComponent;

struct FWiraKeyFace
{
    float X,Y,W,H;
    int32 Index;
};

UCLASS()
class WIRA_API UWiraHoloDisplay : public UUserWidget
{
    GENERATED_BODY()
public:
    // The same face bounds define the visible controls and the existing visibility traces.
    static TArray<FWiraKeyFace,TInlineAllocator<10>> Layout(int Kind);
    static UWidgetComponent* Mount(AActor* Host,AWiraPuzzleStation* Panel,int32 Sign=INDEX_NONE);
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual int32 NativePaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,
        FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
private:
    TWeakObjectPtr<AWiraPuzzleStation> Source;
    int32 Record=INDEX_NONE;
};
