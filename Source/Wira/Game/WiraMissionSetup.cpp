#include "Game/WiraMissionSetup.h"
#include "Game/WiraMissionRules.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "UObject/SoftObjectPath.h"
static_assert(static_cast<int32>(EWiraCollectibleKind::DataFragment)==1,"Collection rules enum mismatch");
static_assert(static_cast<int32>(EWiraCollectibleKind::DataCore)==2,"Collection rules enum mismatch");
static_assert(static_cast<int32>(EWiraCollectibleKind::CodexSphere)==3,"Collection rules enum mismatch");
AWiraMissionSetup::AWiraMissionSetup()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    MissionTitle = FText::FromString(TEXT("Wira: The Broken Code"));
}

void AWiraMissionSetup::ConfigureCleanMission(bool bTraining)
{
    Modify();
    ConfigureCollectionStage(bTraining?0:1);
    bTutorial=bTraining; bBossMission=false; bFinalMission=false;
    bRequireTerminal=false; bEnableLegacyAbilities=false; bShowMainMenuAtStart=false;
    RequiredCodex=bTraining?1:3;
    MissionTitle=FText::FromString(bTraining?TEXT("Tutorial - Streets of Neo-Nusantara"):TEXT("Level 1 - Stolen Relief"));
    MissionBriefing=FText::FromString(bTraining?
        TEXT("Practice moving, turning, both punches, both kicks and the Stun Gun. Subdue the training target, arrest it and collect the Codex. Enter the blue portal after all objectives."):
        TEXT("Investigate the relief corruption case. Subdue and arrest all suspects. Recover all three Codex fragments. No lethal force."));
    CompletionMessage=FText::FromString(bTraining?TEXT("TRAINING COMPLETE - Continue or enter the blue portal"):
        TEXT("LEVEL 1 COMPLETE - Evidence secured and suspects arrested."));
    NextLevel=bTraining?TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Maps/Main.Main"))):TSoftObjectPtr<UWorld>();
}
bool AWiraMissionSetup::SnapPlacement(AActor* PlacedActor,float HeightAboveGround)
{
    if (!IsValid(PlacedActor) || PlacedActor->GetWorld()!=GetWorld()) return false;
    const FVector Position=PlacedActor->GetActorLocation();
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WiraEditorPlacement),true,PlacedActor);
    Params.AddIgnoredActor(this);
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Position+FVector(0,0,160),Position-FVector(0,0,600),ECC_Visibility,Params)) return false;
    if (Hit.ImpactNormal.Z<0.65f) return false;
    PlacedActor->Modify();
    return PlacedActor->SetActorLocation(Hit.ImpactPoint+FVector(0,0,HeightAboveGround));
}

void AWiraMissionSetup::BeginPlay()
{
    Super::BeginPlay();
    if (CollectionStage>=0) ConfigureCollectionStage(CollectionStage);
}
bool AWiraMissionSetup::ConfigureCollectionStage(int32 NewStage)
{
    if (NewStage<0 || NewStage>4) return false;
    CollectionStage=NewStage;
    RequiredCodex=WiraRules::CollectionCountForStage(NewStage);
    bTutorial=NewStage==0; bBossMission=NewStage==4;
    return true;
}
EWiraCollectibleKind AWiraMissionSetup::GetRequiredCollectibleKind() const
{ return static_cast<EWiraCollectibleKind>(WiraRules::CollectionKindForStage(CollectionStage)); }
FText AWiraMissionSetup::GetCollectionLabel() const
{
    switch(CollectionStage)
    {
        case 0: return FText::FromString(TEXT("Training Codex"));
        case 1: return FText::FromString(TEXT("Data Fragments"));
        case 2: return FText::FromString(TEXT("Data Cores"));
        case 3: return FText::FromString(TEXT("Codex Spheres"));
        default: return FText::FromString(TEXT("Codex"));
    }
}
