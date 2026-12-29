#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Game/WiraGuidance.h"
#include "WiraRoomHUD.generated.h"
class AWiraPuzzleGateway;
class UTextBlock;

UCLASS()
class WIRA_API UWiraRoomHUD : public UUserWidget
{
    GENERATED_BODY()
public:
    void SetGateway(AWiraPuzzleGateway* Value);
    void RequestHint() { bHelp=true; }
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeTick(const FGeometry& Geometry,float Delta) override;
private:
    UPROPERTY() TWeakObjectPtr<AWiraPuzzleGateway> Gateway;
    UPROPERTY() TObjectPtr<UTextBlock> Title;
    UPROPERTY() TObjectPtr<UTextBlock> Status;
    UPROPERTY() TObjectPtr<UTextBlock> GoalLine;
    UPROPERTY() TObjectPtr<UTextBlock> MechanicLine;
    UPROPERTY() TObjectPtr<UTextBlock> HintLine;
    WiraGuidance::Clock GuideClock;
    WiraGuidance::Advice Guide;
    uint32 SeenRevision=0;
    float DirectionDelay=0.f;
    float FeedbackLeft=0.f;
    int32 LastTier=-1;
    bool bHelp=false;
    bool bStarted=false;
};
