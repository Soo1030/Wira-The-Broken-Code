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

namespace
{
UTextRenderComponent* XRLabel(AActor* Owner,USceneComponent* Parent,float Size,FColor Tint)
{
    auto* T=NewObject<UTextRenderComponent>(Owner);
    T->SetupAttachment(Parent);T->SetHorizontalAlignment(EHTA_Center);
    T->SetVerticalAlignment(EVRTA_TextCenter);T->SetWorldSize(Size);
    T->SetTextRenderColor(Tint);T->SetText(FText::GetEmpty());
    T->SetCollisionEnabled(ECollisionEnabled::NoCollision);T->SetCastShadow(false);
    WiraPuzzleVisuals::SetupTextMaterial(T);T->RegisterComponent();
    return T;
}

}
void AWiraVRCharacter::InitTools()
{
    const FColor Cyan(105,233,255);
    auto* Palette=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Rooms06/M_WiraPalette.M_WiraPalette"));
    for(auto* G:{LeftGlove.Get(),RightGlove.Get()})
    {
        G->SetCollisionEnabled(ECollisionEnabled::NoCollision);G->SetCastShadow(false);
        G->SetCanEverAffectNavigation(false);G->SetOnlyOwnerSee(true);
        G->SetSkeletalMesh(WiraFX::Asset<USkeletalMesh>(G==LeftGlove?TEXT("SK_XRLeft"):TEXT("SK_XRRight")));
        if(!ensure(G->GetSkeletalMeshAsset()))continue;
        const FVector Origin=G->GetSocketLocation(TEXT("Wrist"));
        const auto Basis=FRotationMatrix::MakeFromXZ(G->GetSocketLocation(TEXT("Forward"))-Origin,
            G->GetSocketLocation(TEXT("Top"))-Origin);
        G->SetRelativeRotation((G->GetComponentQuat().Inverse()*Basis.ToQuat()).Inverse());
        G->SetBoundsScale(1.45f);
        UE_LOG(LogTemp,Display,TEXT("XR_HAND %s bones=%d poses=%d"),*G->GetName(),G->GetNumBones(),G->GetSkeletalMeshAsset()->GetMorphTargets().Num());
    }
    Stunner=WiraFX::Part(this,RightHand,TEXT("Cube"));
    Stunner->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Wira/Campaign/Art/SM_WiraProp.SM_WiraProp")));
    Stunner->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Campaign/Art/M_WiraProp.M_WiraProp")));
    Bullpup=WiraFX::Part(this,RightHand,TEXT("SM_FinBullpup"));
    Bullpup->ComponentTags.Add(TEXT("WiraBullpup"));
    KickArc=WiraFX::Part(this,GetRootComponent(),TEXT("Plane"),TEXT("M_Vis_Ion"));
    WiraFX::Style(KickArc,FLinearColor(.05f,.8f,1.7f));
    ScanRay=WiraFX::Part(this,LeftAim,TEXT("Cube"));
    PadBack=WiraFX::Part(this,GetRootComponent(),TEXT("Cube"));
    if(Palette){
        WiraPuzzleVisuals::Skin(ScanRay,Palette,FLinearColor(.05f,.94f,1.1f));
        WiraPuzzleVisuals::Skin(PadBack,Palette,FLinearColor(.009f,.027f,.066f));
    }
    PadBack->SetWorldScale3D(FVector(.005,.46,.30));
    PadText=XRLabel(this,GetRootComponent(),5.f,Cyan);
    Wrist=XRLabel(this,LeftHand,1.43f,Cyan);
    TargetInfo=XRLabel(this,GetRootComponent(),3.4f,FColor(255,211,106));
    EquipmentLabel=XRLabel(this,RightHand,1.4f,FColor(202,236,255));
    // Dark local backing remains legible against sunlit streets. Parent it to the
    // label so late controller updates move both surfaces as a single unit.
    if(Palette)
    {
        for(auto* Label:{Wrist.Get(),EquipmentLabel.Get()})
        {
            auto* Back=WiraFX::Part(this,Label,TEXT("Cube"));
            WiraPuzzleVisuals::Skin(Back,Palette,FLinearColor(.007f,.019f,.048f));
            Back->SetRelativeLocation(FVector(-.22,0,0));
            Back->SetRelativeScale3D(FVector(.001,.01,.01));
            Back->SetOnlyOwnerSee(true);
            Back->SetHiddenInGame(false);
            Back->ComponentTags.Add(TEXT("XRCaptionBack"));
        }
    }
    // The wrist guide must remain visible in unlit bays without filling in the
    // empty space between its objective and action strips.
    if(auto* GuideSurface=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Wira/Campaign/Foundry/M_XRGuide.M_XRGuide")))
    {
        ChamberHUD->SetBackgroundColor(FLinearColor::Transparent);
        ChamberHUD->SetBlendMode(EWidgetBlendMode::Masked);
        ChamberHUD->SetMaterial(0,GuideSurface);
        UE_LOG(LogTemp,Display,TEXT("XR_GUIDE unlit masked %s"),*GetNameSafe(ChamberHUD->GetMaterial(0)));
    }
    VRPanel->SetCastShadow(false);
    VRPanel->SetVisibility(false);
    Comfort(-1);
    if(UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayConnected() && !UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())
        UHeadMountedDisplayFunctionLibrary::EnableHMD(true);
    UE_LOG(LogTemp,Display,TEXT("XR_WIRA map=%s hmd=%d origin=LocalFloor"),*GetWorld()->GetName(),int32(UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()));
}
void AWiraVRCharacter::SetPose(bool Left,float DT)
{
    auto* G=Left?LeftGlove.Get():RightGlove.Get();
    auto* Hand=Left?LeftHand.Get():RightHand.Get();
    const auto& H=Left?LeftState:RightState;
    const bool Present=Live(Hand) && FVector::DistSquared(Hand->GetComponentLocation(),FollowCamera->GetComponentLocation())<FMath::Square(130.f);
    G->SetHiddenInGame(!Present);
    if(!Present)return;
    const bool Weapon=!Left && Context()==EContext::Armed;
    const bool Point=Context()==EContext::Menu || Context()==EContext::Chamber || Context()==EContext::Equipment;
    const bool Support=Left && bSupported;
    const float Grip=Point || Weapon || Support?0.f:H.Grip;
    const auto Morph=[&](FName Name,float Value){
        const float Last=G->GetMorphTarget(Name);
        const float V=FMath::FInterpConstantTo(Last,Value,DT,11.f);
        if(!FMath::IsNearlyEqual(Last,V))G->SetMorphTarget(Name,V);
    };
    Morph(TEXT("Rest"),(!Point && !Weapon && !Support)?(1-Grip)*(1-H.Trigger)*.85f:0);
    Morph(TEXT("Fist"),Grip);
    Morph(TEXT("Point"),Point?1.f:Weapon || Support?0.f:H.Trigger*(1-Grip));
    Morph(TEXT("Support"),Support?1:0);
    Morph(TEXT("Sidearm"),Weapon && CombatComponent->GetCurrentWeapon()==EWiraWeaponType::StunGun?1:0);
    Morph(TEXT("Bullpup"),Weapon && CombatComponent->GetCurrentWeapon()==EWiraWeaponType::PulseRifle?1:0);
    Morph(TEXT("Press"),Weapon?H.Trigger:0);
}
void AWiraVRCharacter::UpdateTools(float DT)
{
    const bool Gun=Context()==EContext::Armed && Live(RightHand) && Live(RightAim);
    const bool bUsingRifle=Gun && CombatComponent->GetCurrentWeapon()==EWiraWeaponType::PulseRifle;
    bSupported=false;
    GunAim=RightAim->GetComponentRotation();
    const FVector Grip=RightHand->GetComponentLocation();
    if(bUsingRifle && Live(LeftHand) && LeftState.Grip>.55f)
    {
        const FVector Span=LeftHand->GetComponentLocation()-Grip;
        const FVector Target=GunAim.RotateVector(FVector(16,0,1));
        if(Span.Size()>10 && (Span-Target).Size()<13 && FVector::DotProduct(Span.GetSafeNormal(),GunAim.Vector())>.85)
        {
            bSupported=true;
            GunAim=FRotationMatrix::MakeFromXZ((GunAim.Vector()+Span.GetSafeNormal())*.5,RightAim->GetUpVector()).Rotator();
        }
    }
    const bool Fire=CombatComponent->Action==4 && CombatComponent->Elapsed<.14f;
    const float Impulse=Fire?FMath::Sin(PI*CombatComponent->Elapsed/.14f):0.f;
    const auto Offset=GunAim.RotateVector(FVector(-1.1*Impulse,0,0));
    if(bUsingRifle)
    {
        Bullpup->SetWorldRotation(GunAim);
        Bullpup->SetWorldLocation(Grip+Offset+Bullpup->GetComponentLocation()-Bullpup->GetSocketLocation(TEXT("Grip")));
        GunMuzzle=Bullpup->GetSocketLocation(TEXT("Muzzle"));
    }
    else if(Gun)
    {
        Stunner->SetWorldLocationAndRotation(Grip+Offset+GunAim.RotateVector(FVector(5,0,5)),
            GunAim.Quaternion()*FRotator(0,90,0).Quaternion());
        const auto D=Stunner->GetStaticMesh()?Stunner->GetStaticMesh()->GetBoundingBox():FBox(ForceInit);
        GunMuzzle=Stunner->GetComponentLocation()+GunAim.RotateVector(FVector(FMath::Max(6.,-D.Min.Y),0,D.Max.Z*.58));
    }
    const bool Visible=Gun && ClearTo(Grip) && ClearTo(GunMuzzle);
    Stunner->SetHiddenInGame(!Visible || bUsingRifle);Bullpup->SetHiddenInGame(!Visible || !bUsingRifle);
    SetPose(true,DT);SetPose(false,DT);
    const bool Kick=CombatComponent->Action==3 && CombatComponent->Duration>0 && CombatComponent->Elapsed<CombatComponent->Duration;
    KickArc->SetHiddenInGame(!Kick || !CanPlay());
    if(Kick)
    {
        const float A=FMath::Clamp(CombatComponent->Elapsed/CombatComponent->Duration,0.f,1.f);
        const FVector Ankle=GetActorLocation()+MovementRotation().RotateVector(FVector(21,13,-62));
        const float Push=FMath::Sin(PI*A);
        WiraFX::Ribbon(KickArc,Ankle,Ankle+MovementRotation().RotateVector(FVector(82*Push,0,38*Push)),8*Push);
    }
}
void AWiraVRCharacter::DrawPointer(UStaticMeshComponent* Line,const FVector& A,const FVector& B)
{
    Line->SetHiddenInGame(false);Line->SetVisibility(true);
    Line->SetWorldLocationAndRotation((A+B)*.5,(B-A).Rotation());
    Line->SetWorldScale3D(FVector((B-A).Size()/100.,.0023,.0023));
}
int32 AWiraVRCharacter::PointedOption() const
{
    if(!PadBack || PadBack->bHiddenInGame || !Live(RightAim))return INDEX_NONE;
    const auto Inv=PadBack->GetComponentQuat().Inverse();
    const FVector Start=Inv.RotateVector(RightAim->GetComponentLocation()-PadBack->GetComponentLocation());
    const FVector Dir=Inv.RotateVector(RightAim->GetForwardVector());
    if(Dir.X<=.02 || Start.X>=0 || -Start.X/Dir.X>145)return INDEX_NONE;
    const FVector P=Start-Dir*(Start.X/Dir.X);
    if(FMath::Abs(P.Y)>22 || FMath::Abs(P.Z)>14)return INDEX_NONE;
    if(bSelector)
    {
        if(P.Z>4)return 0;
        if(P.Z> -4)return 1;
        return CombatComponent->Authorized()?2:INDEX_NONE;
    }
    return P.Z>=0?0:1;
}
