#include "Game/WiraGameMode.h"
#include "Characters/WiraVRCharacter.h"
#include "Interaction/WiraFieldNode.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Game/WiraMedia.h"
#include "Game/WiraMissionSetup.h"
#include "Game/WiraProgressSubsystem.h"
#include "AI/WiraEnemyCharacter.h"
#include "Characters/WiraCharacter.h"
#include "UI/WiraHUD.h"
#include "UI/WiraPlayerController.h"
#include "Interaction/WiraInteractables.h"
#include "Interaction/WiraLevelPortal.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Interaction/WiraPuzzleGateway.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "TimerManager.h"
namespace
{
    void SpawnBlock(UWorld* World,UStaticMesh* Cube,const FVector& Location,const FVector& Scale)
    {
        if (AStaticMeshActor* B=World->SpawnActor<AStaticMeshActor>(Location,FRotator::ZeroRotator))
        { B->GetStaticMeshComponent()->SetStaticMesh(Cube); B->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll")); B->SetActorScale3D(Scale); }
    }
}
AWiraGameMode::AWiraGameMode()
{
    DefaultPawnClass=AWiraCharacter::StaticClass(); HUDClass=AWiraHUD::StaticClass();
    PlayerControllerClass=AWiraPlayerController::StaticClass();
}
AActor* AWiraGameMode::ChoosePlayerStart_Implementation(AController* Player)
{ return CampaignStart ? CampaignStart.Get() : Super::ChoosePlayerStart_Implementation(Player); }
void AWiraGameMode::BeginPlay()
{
    Super::BeginPlay();
    if (bSpawnGrayboxMission) BuildGrayboxMission();
    // All actors (including encounter spawners) must register before completion evaluation.
    GetWorldTimerManager().SetTimerForNextTick(this,&AWiraGameMode::InitializeMission);
}
void AWiraGameMode::InitializeMission()
{
    if(bFrontEndMenu)
    {
        if(auto* Progress=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>())Progress->bSkipStartMenuOnce=false;
        if(auto* PC=Cast<AWiraPlayerController>(UGameplayStatics::GetPlayerController(this,0)))PC->ShowMainMenu();
        return;
    }
    SetupCampaign();
#if WITH_DEV_AUTOMATION_TESTS
    // Only the stock, transient automation world. No production package or save is changed.
    if(Stage<0 && GetWorld()->GetOutermost()->GetName()==TEXT("/Engine/Maps/Templates/Template_Default") &&
       FParse::Param(FCommandLine::Get(),TEXT("WiraRouteTest")) && FParse::Param(FCommandLine::Get(),TEXT("WiraBossLab")))
    {
        auto* Lab=GetWorld()->SpawnActor<AWiraMissionSetup>();
        Lab->ConfigureCollectionStage(4);
    }
#endif
    StartedAt=GetWorld()->GetTimeSeconds();
    int32 SetupCount=0;
    for (TActorIterator<AWiraMissionSetup> It(GetWorld());It;++It) { Setup=*It; ++SetupCount; }
    if (SetupCount>1) { UE_LOG(LogTemp,Error,TEXT("Wira: only ONE MissionSetup is allowed per map.")); return; }
    if (Setup) EvidenceRequired=Setup->bBossMission ? 0 : FMath::Max(0,Setup->RequiredCodex);
    else if (IsPracticeMap()) EvidenceRequired=0;
    for (TActorIterator<AWiraEnemyCharacter> It(GetWorld());It;++It) RegisterEnemy(*It);
    TSet<FName> IDs;
    for (TActorIterator<AWiraEvidencePickup> It(GetWorld());It;++It)
    {
        const FName ID=It->GetCodexID();
        if (IDs.Contains(ID)) UE_LOG(LogTemp,Error,TEXT("Wira: duplicate Codex ID %s"),*ID.ToString());
        IDs.Add(ID);
    }
    if (IDs.Num()<EvidenceRequired) UE_LOG(LogTemp,Warning,TEXT("Wira: need %d distinct Codex pickups; found %d."),EvidenceRequired,IDs.Num());
    // Typed campaign stages use an exact quota; extra or wrong-type actors cannot inflate it.
    if (!(Setup && Setup->bBossMission) && (!Setup || Setup->CollectionStage<0)) EvidenceRequired=FMath::Max(EvidenceRequired,IDs.Num());
    if (Setup && Setup->CollectionStage>=0)
    {
        int32 Matching=0;
        for (TActorIterator<AWiraEvidencePickup> It(GetWorld());It;++It)
            if (WiraRules::AcceptsCollectionKind(Setup->CollectionStage,static_cast<int32>(It->GetEffectiveCollectibleKind()))) ++Matching;
        if (Matching!=EvidenceRequired) UE_LOG(LogTemp,Warning,TEXT("Wira: %s needs exactly %d matching pickups; found %d. Run the collection audit."),*GetCollectionLabel().ToString(),EvidenceRequired,Matching);
    }
    MissionState=EWiraMissionState::Playing;
    SetupField();
    OnMissionChanged.Broadcast(MissionState);
    OnHUDChanged.Broadcast();
    if (Setup)
    {
        if (Setup->AmbientMusic) UGameplayStatics::PlaySound2D(this,Setup->AmbientMusic);
        Setup->OnMissionStarted();
    }
    auto* Progress=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>();
    const bool SkipMenu=Progress && Progress->bSkipStartMenuOnce;
    if (Progress) Progress->bSkipStartMenuOnce=false;
    SetMenuAudio(!SkipMenu && Stage==0 ? 2 : 0);
    if (!SkipMenu && (IsPracticeMap() || (Setup && Setup->bShowMainMenuAtStart)))
        if (AWiraPlayerController* PC=Cast<AWiraPlayerController>(UGameplayStatics::GetPlayerController(this,0))) PC->ShowMainMenu();
}
bool AWiraGameMode::IsGameplayActive() const
{ return !bTravelRequested && (MissionState==EWiraMissionState::Playing || AwaitingDeployment()) && !UGameplayStatics::IsGamePaused(this); }
void AWiraGameMode::RegisterEnemy(AWiraEnemyCharacter* Enemy)
{
    if (IsValid(Enemy) && (MissionState==EWiraMissionState::Preparing || MissionState==EWiraMissionState::Playing) && !RegisteredEnemies.Contains(Enemy))
    {
        RegisteredEnemies.Add(Enemy);
        if(MissionState==EWiraMissionState::Playing)OnHUDChanged.Broadcast();
    }
}
void AWiraGameMode::ResolveBoss(AWiraEnemyCharacter* Boss)
{
    if(bFinale)
    {
        if(!bWon && bArmed && IsValid(Boss) && Boss==FinaleBoss.Get() && Boss->IsDefeated &&
           Boss->Health<=0 && MissionState==EWiraMissionState::Playing)
        {
            bWon=true;
            FinishedAt=GetWorld()->GetTimeSeconds();
            RegisteredEnemies.Remove(Boss);
            if(auto* Save=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>())Save->CompleteCampaign();
            WiraMedia::Play(this,TEXT("stinger_mission_complete"));
            SetMissionState(EWiraMissionState::Complete);
            if(Setup)Setup->OnMissionEnded(true);
            UE_LOG(LogTemp,Display,TEXT("FINALE_WON codex=%d arrests=%d"),GetEvidenceCollected(),GetArrestedCount());
        }
        return;
    }
    if(Stage>=0 || !Setup || !Setup->bBossMission || bBossArrested || !IsValid(Boss) ||
       Boss->EnemyKind!=EWiraEnemyKind::BossVIP || !Boss->IsDefeated || !RegisteredEnemies.Contains(Boss))return;
    RegisteredEnemies.Remove(Boss);
    bBossArrested=true;
    OnHUDChanged.Broadcast();UpdateMissionCompletion();
}
bool AWiraGameMode::RecordArrest(AWiraEnemyCharacter* Enemy)
{
    if (!IsGameplayActive() || !IsValid(Enemy) || !Enemy->IsDowned() || !RegisteredEnemies.Contains(Enemy) || ArrestedEnemies.Contains(Enemy)) return false;
    ArrestedEnemies.Add(Enemy);
    if(Stage==1)ApplyBanks();
    FieldProgress();
    if(Stage==0)for(TActorIterator<AWiraEvidencePickup> It(GetWorld());It;++It)It->UnlockPickup();
    WiraMedia::Play(this,TEXT("sfx_arrest_chime"));
    ShowFeedback(FText::FromString(FString::Printf(TEXT("Suspect arrested (%d/%d)"),GetArrestedCount(),GetEnemiesTotal())));
    
    RecordAction(EWiraAction::Arrest);
    OnHUDChanged.Broadcast();
    UpdateMissionCompletion(); return true;
}
bool AWiraGameMode::CollectCodex(FName ID)
{
    if (!IsGameplayActive() || ID.IsNone() || CollectedIDs.Contains(ID) || (Setup && Setup->bBossMission)) return false;
    // Also reject direct Blueprint CollectCodex calls for a locked reward.
    for (TActorIterator<AWiraEvidencePickup> It(GetWorld());It;++It)
        if (It->GetCodexID()==ID && It->IsPickupLocked())
        { ShowFeedback(FText::FromString(TEXT("Fragment locked. Complete its investigation first."))); return false; }
    if (Setup && Setup->CollectionStage>=0)
    {
        int32 Matches=0; EWiraCollectibleKind FoundKind=EWiraCollectibleKind::Codex;
        for (TActorIterator<AWiraEvidencePickup> It(GetWorld());It;++It)
            if (It->GetCodexID()==ID) { ++Matches; FoundKind=It->GetEffectiveCollectibleKind(); }
        if (!WiraRules::CanCollectStageItem(Setup->CollectionStage,static_cast<int32>(FoundKind),Matches,CollectedIDs.Contains(ID),CollectedIDs.Num()))
        {
            ShowFeedback(FText::Format(FText::FromString(TEXT("Cannot collect: this mission needs {0}. Check item type and unique ID.")),GetCollectionLabel()),4.0f);
            return false;
        }
    }
    WiraMedia::Play(this,TEXT("sfx_codex_pickup"));
    CollectedIDs.Add(ID);
    FieldProgress();
    OnHUDChanged.Broadcast(); RecordAction(EWiraAction::Collect); UpdateMissionCompletion(); return true;
}
void AWiraGameMode::AddPendingEncounter(AActor* Encounter)
{
    if (IsValid(Encounter) && (MissionState==EWiraMissionState::Playing || MissionState==EWiraMissionState::Preparing)) PendingEncounters.Add(Encounter);
}
void AWiraGameMode::FinishEncounter(AActor* Encounter)
{ PendingEncounters.Remove(Encounter); UpdateMissionCompletion(); }
void AWiraGameMode::RecordAction(EWiraAction Action)
{
    if(!IsGameplayActive() || TutorialActions.Contains(Action))return;
    if(Stage==0 && Action==EWiraAction::Fire && !TrainingReady())return;
    const bool WasReady=MovementReady();
    TutorialActions.Add(Action);
    if(Stage==0 && (!WasReady || Action==EWiraAction::Fire))
    {
        FieldProgress();
        if(!WasReady && MovementReady())
        {
            ShowFeedback(FText::FromString(TEXT("[R] Activate Cyber Detective Mode. Find the patrol log.")));
            WiraMedia::Play(this,TEXT("sfx_ui_navigate"));
        }
    }
    if(Stage==0)OnHUDChanged.Broadcast();
    if(Stage==0 && Action==EWiraAction::Fire)
        for(TActorIterator<AWiraEnemyCharacter> It(GetWorld());It;++It)It->bTrainingPassive=false;
    UpdateMissionCompletion();
}
WiraRules::Objectives AWiraGameMode::Objectives() const
{
    WiraRules::Objectives O;
    O.RequiredCodex=EvidenceRequired; O.CollectedCodex=GetEvidenceCollected();
    O.RegisteredEnemies=RequiredArrests(); O.ArrestedEnemies=ArrestedEnemies.Num();
    O.PendingEncounters=PendingEncounters.Num(); O.RequiresBoss=Setup && Setup->bBossMission; O.BossArrested=bBossArrested;
    O.RequiresTerminal=Setup && Setup->bRequireTerminal; O.TerminalHacked=bTerminalHacked;
    O.TutorialFinished=Stage==0 ? TrainingReady() && TutorialActions.Contains(EWiraAction::Fire) : !(Setup && Setup->bTutorial) || TutorialActions.Num()>=9;
    if(Stage>=1 && Stage<=3)O.PendingEncounters+=3-SystemsOnline();
    return O;
}
void AWiraGameMode::UpdateMissionCompletion()
{
    if (bFinale || MissionState!=EWiraMissionState::Playing || !Setup) return;
    const AWiraCharacter* Player=Cast<AWiraCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    // Do not complete while the player is still spawning or missing.
    if (!Player) return;
    const auto R=WiraRules::Evaluate(true,Player->GetHealth()>0.0f,Objectives());
    if (R==WiraRules::Result::Failed) { FailMission(); return; }
    if (R!=WiraRules::Result::Complete) return;
    if(Stage>=0)
    {
        GetWorldTimerManager().ClearTimer(FieldReminder);
        UnlockUntil=GetWorld()->GetTimeSeconds()+5.f;
        if(Deployment.IsValid())Deployment->SetUnlocked(true);
        SetMissionState(EWiraMissionState::AwaitingDeployment);
        WiraMedia::Play(this,TEXT("sfx_ui_navigate"));
        if(Stage>0)GetWorldTimerManager().SetTimer(DeploymentReminder,this,&AWiraGameMode::RemindDeployment,30.f,false);
        UE_LOG(LogTemp,Display,TEXT("WIRA_UNLOCK stage=%d arrests=%d codex=%d"),Stage,GetArrestedCount(),GetEvidenceCollected());
        return;
    }
    FinishedAt=GetWorld()->GetTimeSeconds();
    MissionState=EWiraMissionState::Complete;
    WiraMedia::Play(this,TEXT("stinger_mission_complete"));
    if (auto* Progress=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>())
        Progress->RecordCompletion(GetWorld()->GetOutermost()->GetName().Replace(*GetWorld()->StreamingLevelsPrefix,TEXT("")),
            Setup ? Setup->NextLevel.ToSoftObjectPath().GetLongPackageName() : FString());
    OnMissionChanged.Broadcast(MissionState);
    OnHUDChanged.Broadcast();
    if (Setup) Setup->OnMissionEnded(true);
}
void AWiraGameMode::SetMissionState(EWiraMissionState NewState)
{
    if(NewState==EWiraMissionState::Complete || NewState==EWiraMissionState::Transitioning)
        if(auto* Scanner=Detective())Scanner->Stop();
    MissionState=NewState;
    if(Deployment.IsValid())Deployment->ShowStatus(AwaitingDeployment() || NewState==EWiraMissionState::Playing);
    OnMissionChanged.Broadcast(MissionState);
    OnHUDChanged.Broadcast();
}
void AWiraGameMode::RemindDeployment()
{
    if(AwaitingDeployment() && !bTravelRequested && Deployment.IsValid())
    {
        const APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
        if(P && FVector::Dist(P->GetActorLocation(),Deployment->AimPoint())>Deployment->InteractionRange)
        {
            ShowFeedback(FText::FromString(TEXT("Wira, your mission is complete. Follow the waypoint to the Deployment Terminal.")),5.f);
            UE_LOG(LogTemp,Display,TEXT("WIRA_REMINDER stage=%d"),Stage);
        }
    }
}
void AWiraGameMode::AccessDeployment(AWiraExitTerminal* Terminal)
{
    if(bFinale || !Terminal || Terminal!=Deployment.Get() || !IsGameplayActive() || Stage<=0 || IsPuzzleVisitActive())return;
    if(!AwaitingDeployment() || !Terminal->IsUnlocked() || WiraRules::Evaluate(true,true,Objectives())!=WiraRules::Result::Complete)
    {
        ShowFeedback(GetExitStatus(),5.f);
        return;
    }
    GetWorldTimerManager().ClearTimer(DeploymentReminder);
    UnlockUntil=FeedbackUntil=0;
    FinishedAt=GetWorld()->GetTimeSeconds();
    SetMissionState(EWiraMissionState::Complete);
    if(!bSummaryRecorded)
    {
        bSummaryRecorded=true;
        WiraMedia::Play(this,TEXT("stinger_mission_complete"));
        // At the end of the available campaign there is no Next button to commit progress.
        if(Setup->NextLevel.IsNull())
            if(auto* Progress=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>())
                Progress->RecordCompletion(GetWorld()->GetOutermost()->GetName().Replace(*GetWorld()->StreamingLevelsPrefix,TEXT("")),FString());
    }
}
void AWiraGameMode::ContinueExploring()
{
    if(bFinale || Stage<=0 || bTravelRequested || !IsMissionComplete())return;
    FinishedAt=-1;
    SetMissionState(EWiraMissionState::AwaitingDeployment);
}
bool AWiraGameMode::CanDeploy() const
{
    if(!Setup || bTravelRequested || Setup->NextLevel.IsNull())return false;
    const FString Destination=Setup->NextLevel.ToSoftObjectPath().GetLongPackageName();
    const FString Current=GetWorld()->GetOutermost()->GetName().Replace(*GetWorld()->StreamingLevelsPrefix,TEXT(""));
    return Destination!=Current && FPackageName::DoesPackageExist(Destination);
}
void AWiraGameMode::FailMission()
{
    if (MissionState!=EWiraMissionState::Playing && !AwaitingDeployment()) return;
    GetWorldTimerManager().ClearTimer(DeploymentReminder);
    UnlockUntil=0;
    FinishedAt=GetWorld()->GetTimeSeconds();
    WiraMedia::Play(this,TEXT("stinger_mission_failed"));
    GetWorldTimerManager().ClearTimer(FieldReminder);
    if(auto* Scanner=Detective())Scanner->Stop();
    MissionState=EWiraMissionState::Failed; OnMissionChanged.Broadcast(MissionState);
    OnHUDChanged.Broadcast();
    if (Setup) Setup->OnMissionEnded(false);
}
bool AWiraGameMode::IsPracticeMap() const
{
    // Once the tutorial has its own mission actors, its authored progression takes over.
    return !Setup && GetWorld()->GetOutermost()->GetName().Replace(*GetWorld()->StreamingLevelsPrefix,TEXT("")) == TEXT("/Game/Maps/TutorialMap");
}
FString AWiraGameMode::TravelOptions() const
{
    return DefaultPawnClass && DefaultPawnClass->IsChildOf(AWiraVRCharacter::StaticClass())?TEXT("WiraVR=1"):FString();
}
void AWiraGameMode::StartFromMenu()
{
    if (Stage==0) { RetryMission(); return; }
    if (bTravelRequested) return;
    const FString Destination=TEXT("/Game/Maps/TutorialMap");
    if (!FPackageName::DoesPackageExist(Destination))
    {
        ShowFeedback(FText::FromString(TEXT("Tutorial is unavailable. Please retry.")));
        return;
    }
    bTravelRequested=true;
    if (auto* Progress=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>()) Progress->bSkipStartMenuOnce=true;
    UGameplayStatics::SetGamePaused(this,false);
    UGameplayStatics::OpenLevel(this,FName(*Destination),true,TravelOptions());
}
void AWiraGameMode::RetryMission()
{
    if(bFinale){BeginFinale();return;}
    if (bTravelRequested) return;
    bTravelRequested=true; UGameplayStatics::SetGamePaused(this,false);
    if (auto* Progress=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>()) Progress->bSkipStartMenuOnce=true;
    const FString Map=GetWorld()->GetOutermost()->GetName().Replace(*GetWorld()->StreamingLevelsPrefix,TEXT(""));
    UGameplayStatics::OpenLevel(this,FName(*Map),true,TravelOptions());
}
bool AWiraGameMode::TravelToNextLevel()
{
    if(Stage==3 && CanStartFinale())return BeginFinale();
    return TravelToMission(Setup ? Setup->NextLevel : TSoftObjectPtr<UWorld>());
}
bool AWiraGameMode::TravelToMission(TSoftObjectPtr<UWorld> TargetLevel)
{
    if (bTravelRequested) return false;
    if(Stage>=0)
    {
        if(!Setup || TargetLevel!=Setup->NextLevel || !CanDeploy() ||
            WiraRules::Evaluate(true,true,Objectives())!=WiraRules::Result::Complete)return false;
        if(Stage==0)
        {
            if(!AwaitingDeployment() || !TrainingPortal.IsValid() ||
                !TrainingPortal->Trigger->IsOverlappingActor(UGameplayStatics::GetPlayerPawn(this,0)))return false;
        }
        else if(!IsMissionComplete() || !Deployment.IsValid() || !Deployment->IsUnlocked())return false;
    }
    else if (!IsMissionComplete()) { ShowFeedback(GetExitStatus()); return false; }
    if (TargetLevel.IsNull())
    { ShowFeedback(FText::FromString(TEXT("Mission complete. No next level has been assigned."))); return false; }
    const FString Package=TargetLevel.ToSoftObjectPath().GetLongPackageName();
    const FString Current=GetWorld()->GetOutermost()->GetName().Replace(*GetWorld()->StreamingLevelsPrefix,TEXT(""));
    if (Package==Current)
    { ShowFeedback(FText::FromString(TEXT("Exit points to this map. Choose a different Next Level."))); return false; }
    if (!FPackageName::DoesPackageExist(Package))
    {
        ShowFeedback(FText::FromString(TEXT("Next level is missing or not included in the build.")),6.0f);
        UE_LOG(LogTemp,Error,TEXT("Wira: next map missing or not cooked: %s"),*Package); return false;
    }
    bTravelRequested=true;
    if (auto* Progress=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>())
    { Progress->RecordCompletion(Current,Package); Progress->bSkipStartMenuOnce=true; }
    UGameplayStatics::SetGamePaused(this,false);
    if(Stage>=0)
    {
        GetWorldTimerManager().ClearTimer(DeploymentReminder);
        SetMissionState(EWiraMissionState::Transitioning);
        Setup->OnMissionEnded(true);
        if(auto* PC=GetWorld()->GetFirstPlayerController();PC && PC->PlayerCameraManager)
            PC->PlayerCameraManager->StartCameraFade(0.f,1.f,.3f,FLinearColor::Black,false,true);
        GetWorldTimerManager().SetTimer(Departure,FTimerDelegate::CreateWeakLambda(this,[this,TargetLevel]()
        { UGameplayStatics::OpenLevelBySoftObjectPtr(this,TargetLevel,true,TravelOptions()); }),.32f,false);
        return true;
    }
    UGameplayStatics::OpenLevelBySoftObjectPtr(this,TargetLevel,true,TravelOptions()); return true;
}
void AWiraGameMode::ShowFeedback(FText Message,float Duration)
{
    FeedbackMessage=Message;
    FeedbackUntil=GetWorld()->GetTimeSeconds()+FMath::Max(0.1f,Duration);
}
FText AWiraGameMode::GetFeedback() const
{
    if(AwaitingDeployment() && GetWorld()->GetTimeSeconds()<UnlockUntil)
        return FText::FromString(Stage==0?TEXT("TRAINING COMPLETE\nBlue Portal Unlocked"):
            TEXT("ALL OBJECTIVES COMPLETED\nDeployment Terminal Unlocked"));
    return GetWorld() && GetWorld()->GetTimeSeconds()<FeedbackUntil ? FeedbackMessage : FText::GetEmpty();
}
FText AWiraGameMode::GetExitStatus() const
{
    if (!Setup) return FText::FromString(TEXT("Exit unavailable: this map needs a WiraMissionSetup."));
    if (IsMissionComplete() || AwaitingDeployment()) return FText::FromString(TEXT("Exit unlocked"));
    if(Stage>0 && MissionState==EWiraMissionState::Playing)
    {
        FString Status=FString::Printf(TEXT("DEPLOYMENT TERMINAL LOCKED\nArrest Suspect: %d/%d   /   Recover Codex: %d/%d"),
            GetArrestedCount(),RequiredArrests(),GetEvidenceCollected(),EvidenceRequired);
        if(PendingEncounters.Num())Status+=FString::Printf(TEXT("\nEncounters remaining: %d"),PendingEncounters.Num());
        else Status+=TEXT("\nComplete all mission objectives to unlock deployment.");
        return FText::FromString(Status);
    }
    if (MissionState!=EWiraMissionState::Playing) return GetMissionObjective();
    const int32 MissingCodex=FMath::Max(0,EvidenceRequired-GetEvidenceCollected());
    const int32 MissingArrests=FMath::Max(0,GetEnemiesRemaining());
    if (MissingCodex || MissingArrests || PendingEncounters.Num())
        return FText::FromString(FString::Printf(TEXT("Exit locked: %d %s, %d arrest(s), %d encounter(s) remaining."),MissingCodex,*GetCollectionLabel().ToString(),MissingArrests,PendingEncounters.Num()));
    return FText::Format(FText::FromString(TEXT("Exit locked: {0}")),GetMissionObjective());
}
bool AWiraGameMode::CanHackTerminal() const
{ return IsGameplayActive() && Setup && Setup->bRequireTerminal && WiraRules::GoalsMet(Objectives()) && !bTerminalHacked; }
void AWiraGameMode::NotifyTerminalHacked()
{ if (CanHackTerminal()) { bTerminalHacked=true; UpdateMissionCompletion(); } }
void AWiraGameMode::NotifyEvidenceCollected() { UE_LOG(LogTemp,Warning,TEXT("Wira: unkeyed pickup ignored; use CollectCodex.")); }
void AWiraGameMode::NotifyEnemyResolved() { UE_LOG(LogTemp,Warning,TEXT("Wira: unkeyed arrest ignored; use RecordArrest.")); }
FText AWiraGameMode::GetCollectionLabel() const
{ return Setup ? Setup->GetCollectionLabel() : FText::FromString(TEXT("Codex")); }
FText AWiraGameMode::GetMissionObjective() const
{
    if(bFinale)return FText::FromString(bWon?TEXT("Core Codex restored"):!bArmed?TEXT("Collect the Bullpup at the gold stand [E]"):TEXT("Neutralize Boss VIP"));
    if(AwaitingDeployment())return FText::FromString(Stage==0?TEXT("Enter the blue portal."):
        Stage==3?TEXT("Climb the stairs beside the servers. Follow the upper walkway to the terminal."):
        Stage==2?TEXT("Proceed to the Deployment Terminal.\nFollow the lane past the crane to the ramp."):
        TEXT("Proceed to the Deployment Terminal.\nTake the ramp between the railings."));
    if (MissionState==EWiraMissionState::Complete && Setup && !Setup->CompletionMessage.IsEmpty()) return Setup->CompletionMessage;
    if(Stage==0 && MissionState==EWiraMissionState::Playing)
    {
        if(!TutorialActions.Contains(EWiraAction::Move))return FText::FromString(TEXT("WASD  /  Walk 1.5 metres"));
        if(!TutorialActions.Contains(EWiraAction::Turn))return FText::FromString(TEXT("Move the mouse to look around"));
        if(!TutorialActions.Contains(EWiraAction::Sprint))return FText::FromString(TEXT("Hold Left Shift while moving to sprint"));
        if(!TutorialActions.Contains(EWiraAction::Jump))return FText::FromString(TEXT("Press Space to jump"));
        if(auto* Log=FieldNode(0);Log && !Log->IsLogged())
            return FText::FromString(Log->IsScanned()?TEXT("[E] Inspect the patrol log."):
                Investigating()?TEXT("Focus on the orange patrol log."):TEXT("[R] Activate Detective Mode."));
        if(auto* Link=FieldNode(1);Link && !Link->IsLogged())
            return FText::FromString(Investigating()?TEXT("Hold focus on Uplink to auto-verify."):TEXT("[R] Trace the Uplink."));
        if(Investigating() && !TutorialActions.Contains(EWiraAction::Fire))
            return FText::FromString(TEXT("[R] Normal vision. Optional repair pad nearby."));
        if(!TutorialActions.Contains(EWiraAction::Fire))
            return FText::FromString(FieldNode(1) && !FieldNode(1)->IsResolved()?
                TEXT("Optional repair pad  /  0 fists  LMB left  RMB right  F kick  /  1 stun + LMB"):TEXT("0 fists  LMB left  RMB right  F kick  /  1 stun + LMB  /  E arrest"));
        if(!GetArrestedCount())
        {
            for(TActorIterator<AWiraEnemyCharacter> It(GetWorld());It;++It)
                if(It->IsDowned())return FText::FromString(TEXT("Approach the handcuffs. Aim and press E."));
            return FText::FromString(TEXT("0 fists / F kick   or   1 + LMB stun. E arrest at 0 HP."));
        }
        return FText::FromString(TEXT("Find the blue Codex. Aim and press E."));
    }
    if (IsPracticeMap()) return FText::FromString(TEXT("Free practice  |  P > Main menu > Start Level 1"));
    if (!Setup) return FText::FromString(TEXT("Free exploration  |  P for menu"));
    if (MissionState==EWiraMissionState::Preparing) return FText::FromString(TEXT("Preparing mission (check Output Log if this persists)"));
    if (MissionState==EWiraMissionState::Failed) return FText::FromString(TEXT("MISSION FAILED - Retry or Main Menu"));
    if (MissionState==EWiraMissionState::Complete) return FText::FromString(Setup && Setup->bFinalMission ? TEXT("THE BROKEN CODE RESTORED - Final mission complete") : TEXT("MISSION COMPLETE - Continue or enter the blue portal"));
    if (Setup && Setup->bTutorial)
    {
        static const TCHAR* Steps[]={TEXT("Move"),TEXT("Turn"),TEXT("Practice left punch (Z)"),TEXT("Practice right punch (X)"),TEXT("Practice left kick (C)"),TEXT("Practice right kick (V)"),TEXT("Fire Stun Gun (LMB)"),TEXT("Reduce enemy HP to zero, then arrest"),TEXT("Collect the Data Fragment")};
        for(int32 I=0;I<9;++I) if(!TutorialActions.Contains(static_cast<EWiraAction>(I))) return FText::FromString(FString::Printf(TEXT("TUTORIAL %d/9: %s"),I+1,Steps[I]));
    }
    return FText::FromString(FString::Printf(TEXT("%s %d/%d | Arrested %d/%d | Pending encounters %d%s"),
        *GetCollectionLabel().ToString(),GetEvidenceCollected(),EvidenceRequired,GetArrestedCount(),GetEnemiesTotal(),PendingEncounters.Num(),CanHackTerminal()?TEXT(" | Activate terminal"):TEXT("")));
}

void AWiraGameMode::BuildGrayboxMission()
{
    UWorld* World = GetWorld();
    if (!World) return;

    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube)
    {
        SpawnBlock(World, Cube, FVector(900, 0, -50), FVector(24, 12, 1));
        SpawnBlock(World, Cube, FVector(900, -620, 180), FVector(24, 0.5f, 4));
        SpawnBlock(World, Cube, FVector(900, 620, 180), FVector(24, 0.5f, 4));
        SpawnBlock(World, Cube, FVector(550, -300, 60), FVector(2, 1, 1.2f));
        SpawnBlock(World, Cube, FVector(1050, 320, 60), FVector(2, 1, 1.2f));
        SpawnBlock(World, Cube, FVector(1750, -300, 60), FVector(2, 1, 1.2f));
        SpawnBlock(World, Cube, FVector(2000, 320, 60), FVector(2, 1, 1.2f));
    }

    const FVector EvidenceLocations[] = {
        FVector(500, 180, 45), FVector(1000, -160, 45), FVector(1500, 180, 45)
    };
    for (const FVector& Location : EvidenceLocations)
        World->SpawnActor<AWiraEvidencePickup>(Location, FRotator::ZeroRotator);

    // The GDD baseline has no terminal requirement.

    const FVector EnemyLocations[] = {
        FVector(900, -260, 110), FVector(1250, 250, 110), FVector(1750, -120, 110)
    };
    for (const FVector& Location : EnemyLocations)
    {
        if (AWiraEnemyCharacter* Enemy = World->SpawnActor<AWiraEnemyCharacter>(Location, FRotator::ZeroRotator))
            Enemy->bUseNavigation = false;
    }
}

bool AWiraGameMode::TryBeginPuzzleVisit(AActor* VisitRequester)
{
    if(bFinale)return false;
    if(!IsGameplayActive() || !IsValid(VisitRequester) || PuzzleVisitOwner.IsValid())return false;
    auto* Gate=Cast<AWiraPuzzleGateway>(VisitRequester);
    if(!Gate || Gate->GetWorld()!=GetWorld() || !Gate->CanCommitEntry() || !HasClearance(Gate))return false;
    if(auto* Scanner=Detective())Scanner->Stop();
    PuzzleVisitOwner=VisitRequester;
    OnHUDChanged.Broadcast();
    for(TActorIterator<AWiraEnemyCharacter> It(GetWorld());It;++It)It->SetPuzzleSuspended(true);
    return true;
}
void AWiraGameMode::EndPuzzleVisit(AActor* VisitRequester)
{
    if(PuzzleVisitOwner.IsValid() && PuzzleVisitOwner.Get()!=VisitRequester)return;
    PuzzleVisitOwner.Reset();
    FieldProgress();
    OnHUDChanged.Broadcast();
    for(TActorIterator<AWiraEnemyCharacter> It(GetWorld());It;++It)It->SetPuzzleSuspended(false);
}
