#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WiraEnemyHealthBar.generated.h"
class UProgressBar;
UCLASS()
class WIRA_API UWiraEnemyHealthBar : public UUserWidget
{
    GENERATED_BODY()
public:
    void SetHealthFraction(float Value);
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
private:
    UPROPERTY() TObjectPtr<UProgressBar> Bar;
};
