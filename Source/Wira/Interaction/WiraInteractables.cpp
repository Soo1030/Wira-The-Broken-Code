#include "Interaction/WiraInteractables.h"
#include "Interaction/WiraPuzzleVisuals.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraMissionSetup.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
namespace
{
    AWiraMissionSetup* CollectionSetup(UWorld* World)
    {
        if (!World) return nullptr;
        AWiraMissionSetup* Found=nullptr;
        for (TActorIterator<AWiraMissionSetup> It(World);It;++It)
        { if (Found) return nullptr; Found=*It; }
        return Found;
    }
}
AWiraEvidencePickup::AWiraEvidencePickup()
{
    VisualMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh")); RootComponent=VisualMesh;
    VisualMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    VisualMesh->SetRelativeScale3D(FVector(.3f));
    VisualMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    VisualMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    VisualMesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
}
void AWiraEvidencePickup::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RefreshCollectionVisual();
}
void AWiraEvidencePickup::BeginPlay()
{
    Super::BeginPlay(); RefreshCollectionVisual();
    bPickupLocked=bStartLocked;
    if (bPickupLocked && bHideWhileLocked) { SetActorHiddenInGame(true); SetActorEnableCollision(false); }
}
void AWiraEvidencePickup::UnlockPickup()
{
    if (!bPickupLocked || bEvidenceCollected) return;
    bPickupLocked=false; SetActorHiddenInGame(false); SetActorEnableCollision(true); OnPickupUnlocked();
}
EWiraCollectibleKind AWiraEvidencePickup::GetEffectiveCollectibleKind() const
{
    // Old generic Codex actors inherit the level type; explicit wrong types stay detectable.
    if (CollectibleKind==EWiraCollectibleKind::Codex)
        if (const auto* Setup=CollectionSetup(GetWorld()))
            if (Setup->CollectionStage>=0) return Setup->GetRequiredCollectibleKind();
    return CollectibleKind;
}
void AWiraEvidencePickup::RefreshCollectionVisual()
{
    if (PickupMesh) { VisualMesh->SetStaticMesh(PickupMesh); return; }
    if (const auto* Setup=CollectionSetup(GetWorld()))
        if (Setup->CollectionMesh && Setup->GetRequiredCollectibleKind()==GetEffectiveCollectibleKind())
            VisualMesh->SetStaticMesh(Setup->CollectionMesh);
    if(FallbackMaterial && VisualMesh->GetStaticMesh() && VisualMesh->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Engine/BasicShapes/")))
    {
        const auto Kind=GetEffectiveCollectibleKind();
        const TCHAR* Shape=Kind==EWiraCollectibleKind::CodexSphere?TEXT("/Engine/BasicShapes/Sphere.Sphere"):
            Kind==EWiraCollectibleKind::DataCore?TEXT("/Engine/BasicShapes/Cylinder.Cylinder"):TEXT("/Engine/BasicShapes/Cube.Cube");
        VisualMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Shape));
        WiraPuzzleVisuals::Skin(VisualMesh.Get(),FallbackMaterial,WiraPuzzleVisuals::Accent(static_cast<int>(Kind))*1.5f);
    }
}
FText AWiraEvidencePickup::GetCollectibleName() const
{
    if (!DisplayName.IsEmpty()) return DisplayName;
    switch (GetEffectiveCollectibleKind())
    {
        case EWiraCollectibleKind::DataFragment: return FText::FromString(TEXT("Data Fragment"));
        case EWiraCollectibleKind::DataCore: return FText::FromString(TEXT("Data Core"));
        case EWiraCollectibleKind::CodexSphere: return FText::FromString(TEXT("Codex Sphere"));
        default: return FText::FromString(TEXT("Codex"));
    }
}
FName AWiraEvidencePickup::GetCodexID() const { return CodexID.IsNone()?GetFName():CodexID; }
FText AWiraEvidencePickup::GetInteractionPrompt_Implementation() const
{ return bPickupLocked?FText::FromString(TEXT("Locked - solve the linked puzzle")):bEvidenceCollected?FText::GetEmpty():FText::Format(FText::FromString(TEXT("Collect {0}")),GetCollectibleName()); }
void AWiraEvidencePickup::Interact_Implementation(AActor* Actor)
{
    if (bPickupLocked || bEvidenceCollected || Actor!=UGameplayStatics::GetPlayerPawn(this,0)) return;
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    if (!M || !M->CollectCodex(GetCodexID())) return;
    bEvidenceCollected=true;
    M->ShowFeedback(FText::Format(FText::FromString(TEXT("Collected: {0} ({1}/{2})")),
        GetCollectibleName(),FText::AsNumber(M->GetEvidenceCollected()),FText::AsNumber(M->GetEvidenceRequired())));
    if (PickupSound) UGameplayStatics::PlaySoundAtLocation(this,PickupSound,GetActorLocation());
    OnCollected(); SetActorHiddenInGame(true); SetActorEnableCollision(false);
}
AWiraSecurityTerminal::AWiraSecurityTerminal()
{
    VisualMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh")); RootComponent=VisualMesh;
    VisualMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
    VisualMesh->SetRelativeScale3D(FVector(.8f,.8f,1.2f)); VisualMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}
FText AWiraSecurityTerminal::GetInteractionPrompt_Implementation() const
{ return bTerminalHacked?FText::GetEmpty():FText::FromString(TEXT("Activate optional terminal")); }
void AWiraSecurityTerminal::Interact_Implementation(AActor* Actor)
{
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    if (bTerminalHacked || Actor!=UGameplayStatics::GetPlayerPawn(this,0) || !M || !M->CanHackTerminal()) return;
    M->NotifyTerminalHacked(); bTerminalHacked=true;
}
