#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Game/WiraGameplayTypes.h"
#include "Game/WiraMissionRules.h"
#include "WiraGameMode.generated.h"
class AWiraEnemyCharacter;
class AWiraMissionSetup;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWiraMissionChanged, EWiraMissionState, State);
UCLASS()
class WIRA_API AWiraGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AWiraGameMode();
    bool IsFrontEndMenu() const {return bFrontEndMenu;}
    FString TravelOptions() const;
    const class AWiraFieldNode* GateFile(const class AWiraPuzzleGateway* Gate) const;
    bool HasClearance(const class AWiraPuzzleGateway* Gate) const;
    bool TryBeginPuzzleVisit(AActor* VisitRequester);
    void EndPuzzleVisit(AActor* VisitRequester);
    UFUNCTION(BlueprintPure, Category="Puzzle") bool IsPuzzleVisitActive() const { return PuzzleVisitOwner.IsValid(); }
    virtual void BeginPlay() override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    UFUNCTION(BlueprintPure, Category="Mission") bool IsGameplayActive() const;
    UFUNCTION(BlueprintPure, Category="Mission") EWiraMissionState GetMissionState() const { return MissionState; }
    UFUNCTION(BlueprintPure, Category="Mission") bool IsMissionComplete() const { return MissionState==EWiraMissionState::Complete; }
    UFUNCTION(BlueprintPure, Category="Mission") FText GetMissionObjective() const;
    UFUNCTION(BlueprintPure, Category="Mission") FText GetCollectionLabel() const;
    UFUNCTION(BlueprintPure, Category="Mission") int32 GetEvidenceCollected() const { return CollectedIDs.Num(); }
    UFUNCTION(BlueprintPure, Category="Mission") int32 GetEvidenceRequired() const { return EvidenceRequired; }
    UFUNCTION(BlueprintPure, Category="Mission") int32 GetEnemiesRemaining() const { return RegisteredEnemies.Num()-ArrestedEnemies.Num(); }
    UFUNCTION(BlueprintPure, Category="Mission") int32 GetEnemiesTotal() const { return RegisteredEnemies.Num(); }
    UFUNCTION(BlueprintPure, Category="Mission") int32 GetArrestedCount() const { return ArrestedEnemies.Num(); }
    UFUNCTION(BlueprintPure, Category="Mission") AWiraMissionSetup* GetSetup() const { return Setup; }
    UFUNCTION(BlueprintCallable, Category="Mission") void RegisterEnemy(AWiraEnemyCharacter* Enemy);
    bool CanStartFinale() const;
    bool IsFinale() const { return bFinale; }
    bool CampaignWon() const { return bWon; }
    bool FinaleArmed() const { return bArmed; }
    AWiraEnemyCharacter* FinaleTarget() const;
    class AWiraRifleLocker* RifleStand() const;
    void ActivateVIP(AWiraEnemyCharacter* VIP);
    void ResolveBoss(AWiraEnemyCharacter* Boss);
    UFUNCTION(BlueprintCallable, Category="Mission") bool RecordArrest(AWiraEnemyCharacter* Enemy);
    UFUNCTION(BlueprintCallable, Category="Mission") bool CollectCodex(FName ID);
    UFUNCTION(BlueprintCallable, Category="Mission") void AddPendingEncounter(AActor* Encounter);
    UFUNCTION(BlueprintCallable, Category="Mission") void FinishEncounter(AActor* Encounter);
    UFUNCTION(BlueprintCallable, Category="Mission") void FailMission();
    UFUNCTION(BlueprintCallable, Category="Mission") void RetryMission();
    virtual void InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage) override;
    int32 CampaignStage() const {return Stage;}
    int32 RequiredArrests() const {return WiraRules::ArrestQuota(Stage,RegisteredEnemies.Num());}
    bool AwaitingDeployment() const { return MissionState==EWiraMissionState::AwaitingDeployment; }
    bool CanDeploy() const;
    void AccessDeployment(class AWiraExitTerminal* Terminal);
    void ContinueExploring();
    class AWiraExitTerminal* GetDeploymentTerminal() const;
    AActor* ResolveInteraction(AActor* Hit) const;
    bool MovementReady() const;
    bool TrainingReady() const;
    class AWiraFieldNode* FieldNode(int32 I) const;
    void RegisterFile(class AWiraFieldNode* Node);
    void TrackFile(class AWiraFieldNode* Node);
    const auto& CaseFiles() const {return Devices;}
    const auto& Suspects() const {return RegisteredEnemies;}
    bool Investigating() const;
    class UWiraDetectiveComponent* Detective() const;
    FName KnownSuspect() const;
    TArray<FName> CollectedCodexIDs() const {return CollectedIDs.Array();}
    bool AllowsScan(const class AWiraFieldNode* Node) const;
    void FieldProgress();
    bool RegisterSolution(class AWiraPuzzleStation* Station);
    void ReportRestoration(class AWiraPuzzleStation* Station);
    int32 SystemsOnline() const;
    bool VerifiedBanks() const {return BanksValid;}
    FString SystemLine() const;
    int32 MissionSeconds() const;
    FString Guidance() const;
    UFUNCTION(BlueprintCallable,Category="Investigation") void RequestBearing();
    UPROPERTY(EditDefaultsOnly,Category="Investigation",meta=(ClampMin="100")) float NearGuidanceCm=1000;
    UPROPERTY(EditDefaultsOnly,Category="Investigation",meta=(ClampMin="0")) float GuidanceMarginCm=75;
    UPROPERTY(EditDefaultsOnly,Category="Investigation",meta=(ClampMin="1")) float BearingSeconds=8;
    void SetMenuAudio(int32 Screen);
    bool IsPracticeMap() const;
    void StartFromMenu();
    UFUNCTION(BlueprintCallable, Category="Mission") bool TravelToNextLevel();
    UFUNCTION(BlueprintCallable, Category="Feedback") void ShowFeedback(FText Message, float Duration = 3.0f);
    UFUNCTION(BlueprintPure, Category="Feedback") FText GetFeedback() const;
    UFUNCTION(BlueprintPure, Category="Mission") FText GetExitStatus() const;
    UFUNCTION(BlueprintCallable, Category="Mission") bool TravelToMission(TSoftObjectPtr<UWorld> TargetLevel);
    UFUNCTION(BlueprintCallable, Category="Mission") void RecordAction(EWiraAction Action);
    UFUNCTION(BlueprintPure, Category="Mission") bool CanHackTerminal() const;
    UFUNCTION(BlueprintCallable, Category="Mission") void NotifyTerminalHacked();
    UFUNCTION(BlueprintPure, Category="Mission") bool IsTerminalHacked() const { return bTerminalHacked; }
    // Kept for Blueprint compatibility; unkeyed calls no longer mutate objective counts.
    UFUNCTION(BlueprintCallable, Category="Legacy", meta=(DeprecatedFunction,DeprecationMessage="Use CollectCodex with a unique ID")) void NotifyEvidenceCollected();
    UFUNCTION(BlueprintCallable, Category="Legacy", meta=(DeprecatedFunction,DeprecationMessage="Use RecordArrest with the actual enemy")) void NotifyEnemyResolved();
    FSimpleMulticastDelegate OnHUDChanged;
    UPROPERTY(BlueprintAssignable) FWiraMissionChanged OnMissionChanged;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Level Setup") bool bSpawnGrayboxMission = false;
protected:
    UPROPERTY(EditDefaultsOnly, Category="Mission", meta=(ClampMin="0")) int32 EvidenceRequired = 3;
private:
    mutable TWeakObjectPtr<AActor> NearDestination;
    float BearingUntil=0;
    int32 Stage=-1;
    bool bFrontEndMenu=false;
    double StartedAt=0, FinishedAt=-1;
    void SetupCampaign();
    void SetupField();
    void RemindField();
    bool ApplyBanks();
    FTimerHandle FieldReminder,BankRetry;
    TArray<TWeakObjectPtr<class AWiraFieldNode>> Devices;
    TArray<TWeakObjectPtr<class UPointLightComponent>> WorkLights;
    TSet<int32> SolvedSystems;
    TWeakObjectPtr<class AWiraFieldNode> TrackedFile;
    bool BanksValid=false;
    int32 LightAttempts=0;
    void ConfigureDeployment();
    void RemindDeployment();
    void SetMissionState(EWiraMissionState NewState);
    TWeakObjectPtr<class AWiraExitTerminal> Deployment;
    TWeakObjectPtr<class AWiraLevelPortal> TrainingPortal;
    FTimerHandle DeploymentProbe;
    FTimerHandle DeploymentReminder;
    FTimerHandle Departure;
    float UnlockUntil=0;
    bool bSummaryRecorded=false;
    UPROPERTY() TObjectPtr<class APlayerStart> CampaignStart;
    UPROPERTY() TObjectPtr<class UAudioComponent> Music;
    UPROPERTY() TObjectPtr<class UAudioComponent> Ambience;
    int32 LastTrack=-1;
    TWeakObjectPtr<AActor> PuzzleVisitOwner;
    void BuildGrayboxMission();
    void InitializeMission();
    void UpdateMissionCompletion();
    WiraRules::Objectives Objectives() const;
    UPROPERTY() TObjectPtr<AWiraMissionSetup> Setup;
    UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess="true")) EWiraMissionState MissionState = EWiraMissionState::Preparing;
    TSet<TWeakObjectPtr<AWiraEnemyCharacter>> RegisteredEnemies;
    TSet<TWeakObjectPtr<AWiraEnemyCharacter>> ArrestedEnemies;
    TSet<TWeakObjectPtr<AActor>> PendingEncounters;
    TSet<FName> CollectedIDs;
    TSet<EWiraAction> TutorialActions;
    bool BeginFinale();
    void DeployFinale();
    void ClearFinaleActors();
    bool bFinale=false,bArmed=false,bWon=false;
    TWeakObjectPtr<AWiraEnemyCharacter> FinaleBoss;
    TWeakObjectPtr<class AWiraRifleLocker> Locker;
    FTimerHandle DropTimer;
    bool bBossArrested=false;
    bool bTerminalHacked=false;
    bool bTravelRequested=false;
    FText FeedbackMessage;
    float FeedbackUntil=0;
};
