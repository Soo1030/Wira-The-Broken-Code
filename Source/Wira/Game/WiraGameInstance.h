#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "WiraGameInstance.generated.h"

UCLASS()
class WIRA_API UWiraGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual TSubclassOf<AGameModeBase> OverrideGameModeClass(TSubclassOf<AGameModeBase> Original,const FString& MapName,const FString& Options,const FString& Portal) const override;
};
