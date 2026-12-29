#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "WiraHUD.generated.h"

/** Native canvas HUD for the playable blockout; this is not a UMG widget asset. */
UCLASS()
class WIRA_API AWiraHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
};
