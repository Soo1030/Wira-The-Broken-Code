#include "Characters/WiraVRCharacter.h"
#include "Combat/WiraCombatComponent.h"
#include "Combat/WiraEffects.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraProgressSubsystem.h"
#include "UI/WiraPlayerController.h"
#include "UI/WiraRoomHUD.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Interaction/WiraPuzzleGateway.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Interaction/WiraInteractables.h"
#include "Interaction/WiraPuzzleVisuals.h"
#include "AI/WiraEnemyCharacter.h"
#include "MotionControllerComponent.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/WidgetInteractionComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/GameInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

AWiraVRCharacter::EContext AWiraVRCharacter::Context() const
{
    const auto* PC=Cast<AWiraPlayerController>(Controller);
    if(!PC)return EContext::Blocked;
    if(PC->IsMenuOpen())return EContext::Menu;
    if(bCinema)return EContext::Cinema;
    if(!CanPlay() || UGameplayStatics::IsGamePaused(this) || bHeadBlocked || CombatComponent->Locked())return EContext::Blocked;
    const auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(!M)return EContext::Blocked;
    if(M->IsPuzzleVisitActive())return Chamber.IsValid()?EContext::Chamber:EContext::Blocked;
    if(bSelector)return EContext::Equipment;
    if(GetDetective()->IsEnabled())return EContext::Detective;
    return CombatComponent->GetCurrentWeapon()==EWiraWeaponType::Unarmed?EContext::Unarmed:EContext::Armed;
}
bool AWiraVRCharacter::Live(const UMotionControllerComponent* Source) const
{
    if(!Source)return false;
#if WITH_DEV_AUTOMATION_TESTS
    if(bSimulated)return (Source==LeftAim || Source==LeftHand)?bSimLeft:bSimRight;
#endif
    return Source->IsTracked() && Source->CurrentTrackingStatus==ETrackingStatus::Tracked;
}
bool AWiraVRCharacter::ClearTo(const FVector& To) const
{
    const FVector Eye=FollowCamera->GetComponentLocation();
    if(To.ContainsNaN() || FVector::DistSquared(Eye,To)>FMath::Square(185.f))return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(WiraXRReach),true,this);
    return !GetWorld()->LineTraceTestByChannel(Eye,To,ECC_Visibility,Q) &&
           !GetWorld()->LineTraceTestByChannel(Eye,To,ECC_Camera,Q);
}
void AWiraVRCharacter::GetActorEyesViewPoint(FVector& L,FRotator& R) const
{
    if(!FollowCamera){Super::GetActorEyesViewPoint(L,R);return;}
    L=FollowCamera->GetComponentLocation();R=FollowCamera->GetComponentRotation();
}
bool AWiraVRCharacter::CanScanFromHand()const
{
    return Context()==EContext::Detective && Live(LeftAim) && ClearTo(LeftAim->GetComponentLocation());
}
AActor* AWiraVRCharacter::FindInteractionTarget(FHitResult* Out)const
{
    const auto C=Context();
    if(C==EContext::Blocked || C==EContext::Menu || C==EContext::Equipment || C==EContext::Cinema)return nullptr;
    const auto* Aim=C==EContext::Chamber?RightAim.Get():LeftAim.Get();
    if(!Live(Aim) || !ClearTo(Aim->GetComponentLocation()))return nullptr;
    FHitResult Hit;
    if(!TraceUseRay(Aim->GetComponentLocation(),Aim->GetForwardVector(),Hit))return nullptr;
    if(Out)*Out=Hit;
    return GetWorld()->GetAuthGameMode<AWiraGameMode>()->ResolveInteraction(Hit.GetActor());
}
void AWiraVRCharacter::Observe()
{
    const auto C=Context();
    if(C==EContext::Chamber){if(Chamber.IsValid())Chamber->ShowHint();return;}
    if(C!=EContext::Unarmed && C!=EContext::Armed && C!=EContext::Detective)return;
    GetDetective()->Toggle();
    PulseHand(true,.2f);
}
void AWiraVRCharacter::Inspect()
{
    const auto C=Context();
    if(C!=EContext::Unarmed && C!=EContext::Armed && C!=EContext::Detective)return;
    if(FindInteractionTarget()){Interact();PulseHand(true,.18f);}
    else if(auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>())M->RequestBearing();
}
void AWiraVRCharacter::Equipment()
{
    const auto C=Context();
    if(C==EContext::Chamber){if(Chamber.IsValid())Chamber->RequestReturn();return;}
    if(C==EContext::Equipment){bSelector=false;return;}
    if(C!=EContext::Unarmed && C!=EContext::Armed && C!=EContext::Detective)return;
    if(C==EContext::Detective)GetDetective()->Toggle();
    bSelector=true;
    const FRotator Facing=MovementRotation();
    PadBack->SetWorldLocationAndRotation(FollowCamera->GetComponentLocation()+Facing.RotateVector(FVector(76,0,-8)),Facing);
    PulseHand(false,.15f);
}
void AWiraVRCharacter::VirtualKick()
{
    const auto C=Context();
    if(C==EContext::Unarmed || C==EContext::Armed)CombatComponent->RightKick();
}
void AWiraVRCharacter::SprintDown()
{
    if(!CanPlay() || bSelector || bHeadBlocked || bCinema || UGameplayStatics::IsGamePaused(this))return;
    bSprint=true;GetCharacterMovement()->MaxWalkSpeed=WalkRate*1.5f;
}
void AWiraVRCharacter::SprintUp(){bSprint=false;GetCharacterMovement()->MaxWalkSpeed=WalkRate;}
void AWiraVRCharacter::JumpDown()
{
    if(!bSelector && !bHeadBlocked && !bCinema && !UGameplayStatics::IsGamePaused(this))SafeJump();
}
void AWiraVRCharacter::JumpUp(){StopJumping();}
void AWiraVRCharacter::Squeeze(bool Left,float Value)
{
    auto& H=Left?LeftState:RightState;
    H.Grip=FMath::Clamp(Value,0.f,1.f);
    if(Value<.35f)H.bHold=false;
    if(Value<.65f || H.bHold)return;
    H.bHold=true;
    if(TryReach(Left)){H.Gate.Reset();H.Valid=false;PulseHand(Left,.44f);}
}
bool AWiraVRCharacter::TryReach(bool Left)
{
    const auto C=Context();
    if(C!=EContext::Unarmed && C!=EContext::Armed && C!=EContext::Detective)return false;
    auto* Hand=Left?LeftHand.Get():RightHand.Get();
    if(!Live(Hand) || bSupported)return false;
    FVector At=Hand->GetComponentLocation();
    if(FVector::DistSquared(At,GetActorLocation())>FMath::Square(135.f))return false;
    auto Visible=[&](AActor* Target,const FVector& End){
        FCollisionQueryParams Q(SCENE_QUERY_STAT(WiraHandReach),true,this);Q.AddIgnoredActor(Target);
        return !GetWorld()->LineTraceTestByChannel(FollowCamera->GetComponentLocation(),At,ECC_Visibility,Q)
            && !GetWorld()->LineTraceTestByChannel(At,End,ECC_Visibility,Q);
    };
    for(TActorIterator<AWiraEnemyCharacter> It(GetWorld());It;++It)
        if(It->IsDowned() && Visible(*It,At) && It->TryArrestAt(At,this))return true;
    for(TActorIterator<AWiraEvidencePickup> It(GetWorld());It;++It)
    {
        const auto Dest=It->GetActorLocation();
        if(!It->IsHidden() && FVector::DistSquared(At,Dest)<625 && Visible(*It,Dest)){
            IWiraInteractable::Execute_Interact(*It,this);return true;
        }
    }
    return false;
}
void AWiraVRCharacter::AlignAfterTravel()
{
    SprintUp();JumpUp();bSelector=false;
    LeftState.Valid=RightState.Valid=false;
    const auto Offset=GetActorLocation()-FollowCamera->GetComponentLocation();
    VROrigin->AddWorldOffset(FVector(Offset.X,Offset.Y,0));
    bHeadBlocked=false;
}
void AWiraVRCharacter::SetChamber(AWiraPuzzleGateway* Room,UWiraRoomHUD* Guide)
{
    Chamber=Room;
    ChamberHUD->SetWidget(Guide);
    ChamberHUD->SetVisibility(Guide!=nullptr);
    if(GetDetective()->IsEnabled())GetDetective()->Toggle();
    AlignAfterTravel();
}
void AWiraVRCharacter::RecenterXR()
{
    UHeadMountedDisplayFunctionLibrary::ResetOrientationAndPosition(0,EOrientPositionSelector::Position);
    AlignAfterTravel();
}
void AWiraVRCharacter::Comfort(int32 Option)
{
    auto* P=GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>();
    if(!P)return;
    switch(Option)
    {
    case 0:P->XRWalk=P->XRWalk<200?220:P->XRWalk<245?270:170;break;
    case 1:P->XRStrength=P->XRStrength>.8f?.45f:P->XRStrength>.1f?0:1;break;
    case 2:P->XRSpeed=P->XRSpeed<100?120:P->XRSpeed<145?160:85;break;
    case 3:P->bSeatedXR=!P->bSeatedXR;break;
    case 4:P->XRTurn=P->XRTurn<25?30:P->XRTurn<40?45:15;break;
    case 5:RecenterXR();return;
    default:break;
    }
    WalkRate=P->XRWalk;StrengthScale=P->XRStrength;PunchSpeedThreshold=P->XRSpeed;
    SnapTurnDegrees=P->XRTurn;SmoothTurnDegreesPerSecond=SnapTurnDegrees*2;
    SeatedOffset=P->bSeatedXR?42.f:0.f;
    FVector O=VROrigin->GetRelativeLocation();O.Z=SeatedOffset-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    VROrigin->SetRelativeLocation(O);SprintUp();
}
