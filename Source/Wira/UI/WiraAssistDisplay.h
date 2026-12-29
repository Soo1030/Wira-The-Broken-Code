#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WiraAssistDisplay.generated.h"

class AWiraPuzzleStation;

UCLASS()
class WIRA_API UWiraAssistDisplay : public UUserWidget
{
    GENERATED_BODY()
public:
    void Present(AWiraPuzzleStation* Source,int32 Step);
    static const TCHAR* ResultName(int32 Kind);
    static const TCHAR* SectionName(int32 Kind);
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual int32 NativePaint(const FPaintArgs& Args,const FGeometry& Geo,const FSlateRect& Clip,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool ParentEnabled) const override;
private:
    TWeakObjectPtr<AWiraPuzzleStation> Station;
    int32 Tier=0;
    double Beginning=0;
};
