#include "Interaction/WiraDamageZone.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Game/WiraGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
AWiraDamageZone::AWiraDamageZone()
{
    PrimaryActorTick.bCanEverTick=true;
    Area=CreateDefaultSubobject<UBoxComponent>(TEXT("Area")); RootComponent=Area; Area->SetBoxExtent(FVector(200,200,50));
    Area->SetCollisionEnabled(ECollisionEnabled::QueryOnly); Area->SetCollisionResponseToAllChannels(ECR_Ignore);
    Area->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap); Area->SetGenerateOverlapEvents(true);
    Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("StateLabel")); Label->SetupAttachment(Area);
    Label->SetRelativeLocation(FVector(0,0,100)); Label->SetWorldSize(25); Label->SetHorizontalAlignment(EHTA_Center);
}
void AWiraDamageZone::SetZoneEnabled(bool Enabled)
{ bEnabled=Enabled; CycleTime=0; LastPhase=-1; NextDamageTime=0; }
void AWiraDamageZone::Tick(float DT)
{
    Super::Tick(DT);
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    if (!M || !M->IsGameplayActive() || M->IsPuzzleVisitActive()) return;
    const float W=FMath::Max(0.0f,WarningSeconds), A=FMath::Max(.1f,ActiveSeconds), S=FMath::Max(0.0f,SafeSeconds);
    if (bEnabled) CycleTime=FMath::Fmod(CycleTime+DT,W+A+S);
    const int32 Phase=!bEnabled?0:CycleTime<W?1:CycleTime<W+A?2:0;
    if (Phase!=LastPhase)
    {
        LastPhase=Phase; Label->SetText(FText::FromString(Phase==2?TEXT("DANGER - ELECTRIFIED"):Phase==1?TEXT("WARNING - MOVE AWAY"):TEXT("SAFE")));
        Label->SetTextRenderColor(Phase==2?FColor::Red:Phase==1?FColor::Yellow:FColor::Green);
        OnZoneStateChanged(Phase==2,Phase==1);
    }
    APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if (Player) Label->SetWorldRotation((Player->GetActorLocation()-Label->GetComponentLocation()).Rotation());
    const float Now=GetWorld()->GetTimeSeconds();
    if (Phase==2 && Player && Now>=NextDamageTime && Area->IsOverlappingActor(Player))
    { NextDamageTime=Now+FMath::Max(.1f,DamageInterval); UGameplayStatics::ApplyDamage(Player,FMath::Max(0.0f,Damage),nullptr,this,nullptr); }
}
