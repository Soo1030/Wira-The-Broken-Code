#include "UI/WiraPlayerController.h"
#include "Game/WiraMedia.h"
#include "UI/WiraGamePanel.h"
#include "Characters/WiraVRCharacter.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Components/InputComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "InputCoreTypes.h"
AWiraPlayerController::AWiraPlayerController()
{ PrimaryActorTick.bCanEverTick=true; PrimaryActorTick.bTickEvenWhenPaused=true; bShouldPerformFullTickWhenPaused=true; }
void AWiraPlayerController::BeginPlay()
{
    Super::BeginPlay();
    // The viewport outlives OpenLevel. START and Retry replace the controller
    // while its old menu is still using CaptureDuringMouseDown.
    if(!IsMenuOpen() && !Cast<AWiraVRCharacter>(GetPawn()))RestoreGameplayInput();
    if(auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>())
        M->OnHUDChanged.AddWeakLambda(this,[this](){ if(DesktopPanel)DesktopPanel->RefreshCampaign(); });
}
void AWiraPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::P,IE_Pressed,this,&AWiraPlayerController::TogglePauseMenu).bExecuteWhenPaused=true;
    InputComponent->BindAction(TEXT("WiraVRMenu"),IE_Pressed,this,&AWiraPlayerController::TogglePauseMenu).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::F5,IE_Pressed,this,&AWiraPlayerController::Retry).bExecuteWhenPaused=true;
}
void AWiraPlayerController::PlayerTick(float DT)
{
    Super::PlayerTick(DT);
    if (!GetPawn()) return;
    const bool VR=Cast<AWiraVRCharacter>(GetPawn())!=nullptr;
    if (!VR && !DesktopPanel)
    { DesktopPanel=CreateWidget<UWiraGamePanel>(this,UWiraGamePanel::StaticClass()); if(DesktopPanel) DesktopPanel->AddToViewport(); }
    if(DesktopPanel && GetWorld()->GetTimeSeconds()>=NextGuidanceRefresh)
    {
        NextGuidanceRefresh=GetWorld()->GetTimeSeconds()+.15f;
        DesktopPanel->RefreshGuidance();
    }
    if (VR && DesktopPanel) { DesktopPanel->RemoveFromParent(); DesktopPanel=nullptr; }
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    if (M && M->GetMissionState()!=LastState)
    {
        LastState=M->GetMissionState();
        if ((LastState==EWiraMissionState::Complete && M->CampaignStage()!=0) || LastState==EWiraMissionState::Failed) SetMenuScreen(3);
    }
}
void AWiraPlayerController::SetMenuScreen(int32 Screen)
{
    if(Screen==1 || (Screen==0 && MenuScreen==1))WiraMedia::Play(this,Screen==1?TEXT("sfx_ui_pause_open"):TEXT("sfx_ui_pause_close"));
    if(auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>())M->SetMenuAudio(Screen);
    MenuScreen=Screen;
    if(DesktopPanel)DesktopPanel->RefreshCampaign();
    UGameplayStatics::SetGamePaused(this,Screen!=0);
    const bool VR=Cast<AWiraVRCharacter>(GetPawn())!=nullptr;
    bShowMouseCursor=Screen!=0 && !VR;
    if (Screen!=0 && !VR) { FInputModeGameAndUI Mode; Mode.SetHideCursorDuringCapture(false); SetInputMode(Mode); }
    else if(VR)SetInputMode(FInputModeGameOnly());
    else RestoreGameplayInput();
}
void AWiraPlayerController::RestoreGameplayInput()
{
    if(!IsLocalPlayerController())return;
    bShowMouseCursor=false;
    FInputModeGameOnly Mode;
    Mode.SetConsumeCaptureMouseDown(false);
    SetInputMode(Mode);
}
void AWiraPlayerController::TogglePauseMenu()
{
    if(auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();M && M->GetMissionState()==EWiraMissionState::Transitioning)return;
    if(MenuScreen==1)ResumeOrStart(); else if(!IsMenuOpen())SetMenuScreen(1);
}
void AWiraPlayerController::ShowMainMenu() { SetMenuScreen(2); }
void AWiraPlayerController::ResumeOrStart()
{
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()); if(!M) return;
    if (MenuScreen==2) { M->StartFromMenu(); return; }
    if(MenuScreen==3)M->ContinueExploring();
    if (M->GetMissionState()!=EWiraMissionState::Failed) SetMenuScreen(0);
}
void AWiraPlayerController::Retry()
{
    if(auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>())
    {
        M->RetryMission();
        if(M->IsFinale() && M->GetMissionState()==EWiraMissionState::Transitioning)SetMenuScreen(0);
    }
}
void AWiraPlayerController::ContinueMission()
{
    auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(M && MenuScreen==3 && M->TravelToNextLevel())SetMenuScreen(0);
}
void AWiraPlayerController::ToggleTurning()
{ if(auto* S=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>()) S->SetSmoothTurn(!S->UsesSmoothTurn()); }
void AWiraPlayerController::QuitGame()
{
    UE_LOG(LogTemp,Display,TEXT("WIRA_MENU_QUIT screen=%d"),MenuScreen);
    UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
}
