#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Game/WiraGameplayTypes.h"
#include "WiraPlayerController.generated.h"
class UWiraGamePanel;
UCLASS()
class WIRA_API AWiraPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    AWiraPlayerController();
    UFUNCTION(BlueprintCallable) void TogglePauseMenu();
    UFUNCTION(BlueprintCallable) void ShowMainMenu();
    UFUNCTION(BlueprintCallable) void ResumeOrStart();
    UFUNCTION(BlueprintCallable) void Retry();
    UFUNCTION(BlueprintCallable) void ContinueMission();
    UFUNCTION(BlueprintCallable) void ToggleTurning();
    UFUNCTION(BlueprintCallable) void QuitGame();
    UFUNCTION(BlueprintPure) bool IsMenuOpen() const { return MenuScreen!=0; }
    UFUNCTION(BlueprintPure) int32 GetMenuScreen() const { return MenuScreen; }
protected:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DT) override;
private:
    void SetMenuScreen(int32 Screen);
    void RestoreGameplayInput();
    double NextGuidanceRefresh=0;
    int32 MenuScreen=0;
    EWiraMissionState LastState=EWiraMissionState::Preparing;
    UPROPERTY() TObjectPtr<UWiraGamePanel> DesktopPanel;
};
