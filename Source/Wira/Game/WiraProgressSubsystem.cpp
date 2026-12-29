#include "Game/WiraProgressSubsystem.h"
#include "Game/WiraGameMode.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
void UWiraProgressSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
#if WITH_DEV_AUTOMATION_TESTS
    const bool bUseSlot = !FParse::Param(FCommandLine::Get(),TEXT("WiraRouteTest"));
#else
    constexpr bool bUseSlot = true;
#endif
    if (bUseSlot) Data = Cast<UWiraProgressSave>(UGameplayStatics::LoadGameFromSlot(TEXT("WiraCleanProgress_01"),0));
    if (!Data) Data = Cast<UWiraProgressSave>(UGameplayStatics::CreateSaveGameObject(UWiraProgressSave::StaticClass()));
    if (Data) Data->UnlockedMaps.AddUnique(TEXT("/Game/Maps/TutorialMap"));
}
void UWiraProgressSubsystem::RecordCompletion(const FString& CurrentMap, const FString& NextMap)
{
    if (!Data) return;
    if(auto* M=GetWorld()?GetWorld()->GetAuthGameMode<AWiraGameMode>():nullptr)
    {
        auto& Archive=Data->ClosedCases.FindOrAdd(CurrentMap);
        for(auto Weak:M->CaseFiles())
            if(auto* Node=Weak.Get())
            {
                const FName ID=Node->File.EvidenceID;
                if(Node->IsScanned())Archive.Analysed.AddUnique(ID);
                if(Node->IsLogged())Archive.Verified.AddUnique(ID);
                if(Node->IsResolved())Archive.Resolved.AddUnique(ID);
            }
        for(auto ID:M->CollectedCodexIDs())Archive.Codex.AddUnique(ID);
        Archive.Arrests=FMath::Max(Archive.Arrests,M->GetArrestedCount());
        if(auto* Scanner=M->Detective())Archive.bIdentified|=Scanner->SuspectIdentified();
        UE_LOG(LogTemp,Display,TEXT("DETECTIVE_ARCHIVE %s read=%d verified=%d resolved=%d codex=%d arrests=%d"),
            *CurrentMap,Archive.Analysed.Num(),Archive.Verified.Num(),Archive.Resolved.Num(),Archive.Codex.Num(),Archive.Arrests);
    }
    Data->CompletedMaps.AddUnique(CurrentMap);
    Data->UnlockedMaps.AddUnique(CurrentMap);
    if (!NextMap.IsEmpty()) Data->UnlockedMaps.AddUnique(NextMap);
    SaveProgress();
}
void UWiraProgressSubsystem::SetSmoothTurn(bool bEnabled)
{ if (Data) { Data->bSmoothTurn=bEnabled; SaveProgress(); } }
bool UWiraProgressSubsystem::UsesSmoothTurn() const { return Data && Data->bSmoothTurn; }
TArray<FString> UWiraProgressSubsystem::GetUnlockedMaps() const
{
    TArray<FString> Result;
    if (Data) for (const FString& Map:Data->UnlockedMaps)
        if (Map.StartsWith(TEXT("/Game/")) && FPackageName::DoesPackageExist(Map)) Result.AddUnique(Map);
    return Result;
}
FWiraClosedCase UWiraProgressSubsystem::CompletedCase(const FString& Map) const
{
    return Data?Data->ClosedCases.FindRef(Map):FWiraClosedCase();
}
bool UWiraProgressSubsystem::SaveProgress()
{
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(),TEXT("WiraRouteTest")))
    {
        // Optional round trip through an isolated QA slot. Never read or replace player progress.
        if(!Data || !FParse::Param(FCommandLine::Get(),TEXT("WiraSaveProbe")))return false;
        static const FString ProbeSlot=TEXT("WiraDeploymentQA_")+FGuid::NewGuid().ToString();
        const bool Written=UGameplayStatics::SaveGameToSlot(Data,ProbeSlot,0);
        auto* Loaded=Written?Cast<UWiraProgressSave>(UGameplayStatics::LoadGameFromSlot(ProbeSlot,0)):nullptr;
        if(!Loaded || Loaded->CompletedMaps!=Data->CompletedMaps || Loaded->UnlockedMaps!=Data->UnlockedMaps ||
           Loaded->bCoreRestored!=Data->bCoreRestored || Loaded->bSmoothTurn!=Data->bSmoothTurn || !Loaded->ClosedCases.OrderIndependentCompareEqual(Data->ClosedCases))
        {UE_LOG(LogTemp,Error,TEXT("WIRA_SAVE round trip failed"));return false;}
        UE_LOG(LogTemp,Display,TEXT("WIRA_SAVE verified completed=%s unlocked=%s"),
            *FString::Join(Loaded->CompletedMaps,TEXT(",")),*FString::Join(Loaded->UnlockedMaps,TEXT(",")));
        return true;
    }
#endif
    const bool OK = Data && UGameplayStatics::SaveGameToSlot(Data, TEXT("WiraCleanProgress_01"),0);
    if (!OK) UE_LOG(LogTemp, Warning, TEXT("Wira: could not save progress."));
    return OK;
}
