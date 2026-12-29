#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WiraProgressSubsystem.generated.h"
// A completed-case archive, never applied to a fresh mission or a Retry.
USTRUCT(BlueprintType)
struct FWiraClosedCase
{
    GENERATED_BODY()
    UPROPERTY(SaveGame,BlueprintReadOnly) TArray<FName> Analysed;
    UPROPERTY(SaveGame,BlueprintReadOnly) TArray<FName> Verified;
    UPROPERTY(SaveGame,BlueprintReadOnly) TArray<FName> Resolved;
    UPROPERTY(SaveGame,BlueprintReadOnly) TArray<FName> Codex;
    UPROPERTY(SaveGame,BlueprintReadOnly) bool bIdentified=false;
    UPROPERTY(SaveGame,BlueprintReadOnly) int32 Arrests=0;
    bool operator==(const FWiraClosedCase& B) const
    {
        return Analysed==B.Analysed && Verified==B.Verified && Resolved==B.Resolved &&
            Codex==B.Codex && bIdentified==B.bIdentified && Arrests==B.Arrests;
    }
};

UCLASS()
class WIRA_API UWiraProgressSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) TArray<FString> UnlockedMaps;
    UPROPERTY(SaveGame) TArray<FString> CompletedMaps;
    UPROPERTY(SaveGame) TMap<FString,FWiraClosedCase> ClosedCases;
    UPROPERTY(SaveGame) bool bCoreRestored = false;
    UPROPERTY(SaveGame) bool bSmoothTurn = false;
};
UCLASS()
class WIRA_API UWiraProgressSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    void CompleteCampaign(){ if(Data){Data->bCoreRestored=true;SaveProgress();} }
    bool CoreRestored() const {return Data && Data->bCoreRestored;}
    bool bSkipStartMenuOnce=false;
    // Per-session comfort preferences survive OpenLevel without a new save format.
    bool bSeatedXR=false;
    float XRWalk=220, XRStrength=1, XRSpeed=120, XRTurn=30;
    // In-memory anti-repeat history only. No save migration or attempt checkpoint.
    int32 LastMarketCode=0;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    UFUNCTION(BlueprintCallable) void RecordCompletion(const FString& CurrentMap, const FString& NextMap);
    UFUNCTION(BlueprintCallable) void SetSmoothTurn(bool bEnabled);
    UFUNCTION(BlueprintPure) bool UsesSmoothTurn() const;
    UFUNCTION(BlueprintPure) TArray<FString> GetUnlockedMaps() const;
    UFUNCTION(BlueprintPure,Category="Investigation") FWiraClosedCase CompletedCase(const FString& Map) const;
    UFUNCTION(BlueprintCallable) bool SaveProgress();
private:
    UPROPERTY() TObjectPtr<UWiraProgressSave> Data;
};
