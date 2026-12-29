#include "Game/WiraGameMode.h"
#include "Game/WiraMedia.h"
#include "Game/WiraProgressSubsystem.h"
#include "AI/WiraEnemyCharacter.h"
#include "Characters/WiraCharacter.h"
#include "Characters/WiraVRCharacter.h"
#include "Combat/WiraRifleLocker.h"
#include "Combat/WiraCombatComponent.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"

AWiraEnemyCharacter* AWiraGameMode::FinaleTarget()const{return FinaleBoss.Get();}
AWiraRifleLocker* AWiraGameMode::RifleStand()const{return Locker.Get();}
bool AWiraGameMode::CanStartFinale()const
{
    return Stage==3 && !bFinale && IsMissionComplete() && !bTravelRequested && bSummaryRecorded &&
        Deployment.IsValid() && Deployment->IsUnlocked() && !IsPuzzleVisitActive() &&
        SystemsOnline()==3 && GetEvidenceCollected()==3 && GetArrestedCount()==1 && GetEnemiesRemaining()==0 &&
        WiraRules::Evaluate(true,true,Objectives())==WiraRules::Result::Complete;
}
void AWiraGameMode::ClearFinaleActors()
{
    if(auto* E=FinaleBoss.Get()){RegisteredEnemies.Remove(E); E->Destroy();}
    if(auto* L=Locker.Get())L->Destroy();
    FinaleBoss.Reset();Locker.Reset();bArmed=false;
}
bool AWiraGameMode::BeginFinale()
{
    if(bWon || bTravelRequested || MissionState==EWiraMissionState::Transitioning ||
       (!bFinale && !CanStartFinale()) || (MissionState!=EWiraMissionState::Failed && FinaleTarget() && FinaleTarget()->Health<=0))return false;
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* P=PC?Cast<AWiraCharacter>(PC->GetPawn()):nullptr;
    if(!P)return false;
    bFinale=true;
    SetMissionState(EWiraMissionState::Transitioning);
    ClearFinaleActors();
    GetWorldTimerManager().ClearTimer(FieldReminder);
    GetWorldTimerManager().ClearTimer(DeploymentReminder);
    FinishedAt=-1;
    UnlockUntil=FeedbackUntil=0;
    P->GetCharacterMovement()->StopMovementImmediately();
    P->GetCharacterMovement()->DisableMovement();
    UGameplayStatics::SetGamePaused(this,false);
    if(PC->PlayerCameraManager)PC->PlayerCameraManager->StartCameraFade(0,1,.4,FLinearColor(.005,.04,.085),false,true);
    GetWorldTimerManager().SetTimer(DropTimer,this,&AWiraGameMode::DeployFinale,.45f,false);
    return true;
}
void AWiraGameMode::DeployFinale()
{
    auto* W=GetWorld();
    auto* PC=W->GetFirstPlayerController();
    auto* P=PC?Cast<AWiraCharacter>(PC->GetPawn()):nullptr;
    if(!P)return;
    if(PC->PlayerCameraManager)PC->PlayerCameraManager->StartCameraFade(1,0,.6,FLinearColor(.005,.04,.085));
    // Western lane of Plane23. The centre column and the east-side memory station stay clear.
    FVector Start(-614,1120,1803),End(-614,1830,1803),Stand(-695,1315,1803);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FinaleDeck),false,P);
    auto Floor=[&](FVector& At,float Half,float Radius)
    {
        FHitResult Hit;
        if(!W->LineTraceSingleByChannel(Hit,At+FVector(0,0,165),At-FVector(0,0,24),ECC_Pawn,Query) ||
            Hit.ImpactNormal.Z<.85 || FMath::Abs(Hit.ImpactPoint.Z-1803)>12)return false;
        At.Z=Hit.ImpactPoint.Z+Half+3;
        return !W->OverlapBlockingTestByChannel(At,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Radius,Half),Query);
    };
    auto* CC=P->GetCapsuleComponent();
    bool Clear=Floor(Start,CC->GetScaledCapsuleHalfHeight(),CC->GetScaledCapsuleRadius()) &&
        Floor(End,91,43) && Floor(Stand,50,43) && !W->LineTraceTestByChannel(Start,End,ECC_Visibility,Query);
    auto* Path=Clear?UNavigationSystemV1::FindPathToLocationSynchronously(W,Start,End,P):nullptr;
    const bool Nav=Path && Path->IsValid() && !Path->IsPartial();
    UE_LOG(LogTemp,Display,TEXT("FINALE_DECK clear=%d nav=%d wira=%s vip=%s locker=%s"),Clear,Nav,*Start.ToString(),*End.ToString(),*Stand.ToString());
    if(Clear && P->SetActorLocation(Start))
    {
        P->RestoreForVIP();
        const FRotator View=(Stand+FVector(0,0,62)-(Start+FVector(0,0,64))).Rotation();
        if(auto* XR=Cast<AWiraVRCharacter>(P))XR->AlignAfterTravel();
        else {P->SetActorRotation(FRotator(0,View.Yaw,0)); PC->SetControlRotation(View);}
        const FTransform T(FRotator(0,-90,0),End);
        auto* VIP=W->SpawnActorDeferred<AWiraEnemyCharacter>(AWiraEnemyCharacter::StaticClass(),T,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
        if(VIP)
        {
            FinaleBoss=VIP;
            VIP->EnemyKind=EWiraEnemyKind::BossVIP;
            VIP->DetectionRange=1800;
            VIP->bUseNavigation=Nav;
            VIP->FinishSpawning(T);
            if(IsValid(VIP))
            {
                Locker=W->SpawnActor<AWiraRifleLocker>(Stand,FRotator(0,-68,0));
                if(auto* L=Locker.Get())
                {
                    L->LinkedBoss=VIP;
                    RegisteredEnemies.Add(VIP);
                    SetMissionState(EWiraMissionState::Playing);
                    Deployment->ShowStatus(false);
                    WiraMedia::Play(this,TEXT("sfx_ui_navigate"));
                    ShowFeedback(FText::FromString(TEXT("CORE TOWER   /   VIP detected. Collect the Bullpup [E].")),5);
                    UE_LOG(LogTemp,Display,TEXT("FINALE_READY hp=%.0f vip=%.0f codex=%d arrest=%d"),P->GetHealth(),VIP->Health,GetEvidenceCollected(),GetArrestedCount());
                    return;
                }
            }
        }
    }
    UE_LOG(LogTemp,Error,TEXT("Finale deployment failed. No unsafe spawn permitted."));
    ClearFinaleActors();
    SetMissionState(EWiraMissionState::Playing);
    FailMission();
}
void AWiraGameMode::ActivateVIP(AWiraEnemyCharacter* VIP)
{
    if(!bFinale || bArmed || !VIP || VIP!=FinaleBoss.Get() || !IsGameplayActive())return;
    bArmed=true;
    WiraMedia::Play(this,TEXT("sfx_ui_navigate"));
    UE_LOG(LogTemp,Display,TEXT("FINALE_ARMED"));
    OnHUDChanged.Broadcast();
}
