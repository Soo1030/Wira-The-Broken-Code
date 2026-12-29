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

namespace {
void FitCaptionBack(UTextRenderComponent* Label)
{
    for(USceneComponent* Child:Label->GetAttachChildren())
    {
        if(!Child || !Child->ComponentHasTag(TEXT("XRCaptionBack")))continue;
        const FVector Size=Label->GetTextLocalSize();
        Child->SetRelativeScale3D(FVector(.001,(Size.Y+1.65)*.01,(Size.Z+.94)*.01));
    }
}
void Caption(UTextRenderComponent* T,FString S,int32 Width)
{
    int32 Begin=0;
    for(int32 I=0;I<S.Len();++I)
    {
        if(S[I]=='\n')Begin=I;
        else if(I-Begin>Width && S[I]==' '){S[I]='\n';Begin=I;}
    }
    if(T->Text.ToString()!=S)T->SetText(FText::FromString(S));
}
}
FString AWiraVRCharacter::Instructions(FString T)
{
    if(T.Contains(TEXT("Guard  /  LMB")))return TEXT("Grip and punch  /  A kick");
    if(T.Contains(TEXT("Stun Gun  /  LMB")))return TEXT("Aim with right hand  /  RT fire");
    if(T.Contains(TEXT("0 fists")))return TEXT("B equipment / A kick / RT fire / LT cuffs");
    T.ReplaceInline(TEXT("H HINT"),TEXT("X  HINT"));
    T.ReplaceInline(TEXT("WASD"),TEXT("Left stick"));
    T.ReplaceInline(TEXT("Move the mouse to look around"),TEXT("Right stick to turn"));
    T.ReplaceInline(TEXT("Left Shift"),TEXT("left stick click"));
    T.ReplaceInline(TEXT("Press Space"),TEXT("Click right stick"));
    T.ReplaceInline(TEXT("[LMB / E]"),TEXT("[RT]"));
    T.ReplaceInline(TEXT("LMB or E"),TEXT("RT"));
    T.ReplaceInline(TEXT("[R]"),TEXT("[X]"));
    T.ReplaceInline(TEXT("Scan with R"),TEXT("Scan with X"));
    T.ReplaceInline(TEXT("[E]"),TEXT("[LT]"));
    T.ReplaceInline(TEXT("press E"),TEXT("press LT"));
    T.ReplaceInline(TEXT("[Q]"),TEXT("[B]"));
    T.ReplaceInline(TEXT("Press Q"),TEXT("Press B"));
    T.ReplaceInline(TEXT("with Q"),TEXT("with B"));
    T.ReplaceInline(TEXT("[H]"),TEXT("[X]"));
    T.ReplaceInline(TEXT("[1]"),TEXT("[B: Stun]"));
    T.ReplaceInline(TEXT("[2]"),TEXT("[B: Rifle]"));
    T.ReplaceInline(TEXT("LMB"),TEXT("RT"));
    return T;
}
void AWiraVRCharacter::UpdateDisplay()
{
    const auto C=Context();
    auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(!M)return;
    const FVector Eye=FollowCamera->GetComponentLocation();
    const auto Left=LeftHand->GetComponentLocation();
    const auto Right=RightHand->GetComponentLocation();
    const bool Room=C==EContext::Chamber;
    const bool Menu=C==EContext::Menu;
    const bool Selecting=C==EContext::Equipment;
    const bool Scanning=C==EContext::Detective;
    const bool Active=C!=EContext::Blocked && C!=EContext::Cinema && !Menu;
    const FVector Raise(0,0,14);
    const bool WristUp=Active && Live(LeftHand) && !Selecting && !Room;
    Wrist->SetVisibility(WristUp,true);
    EquipmentLabel->SetVisibility(Active && Live(RightHand) && !Selecting,true);
    TargetInfo->SetVisibility(false);
    if(WristUp)Wrist->SetWorldLocationAndRotation(Left+Raise,(Eye-Left-Raise).Rotation());
    // Keep the sight line clear. Text sits outside the gun, never across the muzzle.
    const FVector Side=FollowCamera->GetRightVector();
    const FVector GearAt=Right+Side*16+FVector(0,0,4);
    EquipmentLabel->SetWorldLocationAndRotation(GearAt,(Eye-GearAt).Rotation());
    const bool Book=Room && Live(LeftHand);
    ChamberHUD->SetVisibility(Book);
    if(Book)
    {
        const auto At=Left+FVector(0,0,20);
        ChamberHUD->SetWorldLocationAndRotation(At,(Eye-At).Rotation());
        PadBack->SetWorldLocationAndRotation(Left-FVector(0,0,6),(Left-Eye).Rotation());
        PadBack->SetWorldScale3D(FVector(.005,.32,.20));
    }
    if(Selecting)PadBack->SetWorldScale3D(FVector(.005,.46,.30));
    PadBack->SetHiddenInGame(!Book && !Selecting);
    PadText->SetVisibility(Book || Selecting);
    if(Book || Selecting)
    {
        const int32 Index=PointedOption();
        const FVector Face=PadBack->GetForwardVector();
        PadText->SetWorldLocationAndRotation(PadBack->GetComponentLocation()-Face,(-Face).Rotation());
        PadText->SetWorldSize(Book?3.8f:4.5f);
        FString Rows;
        auto Add=[&](int32 Id,const TCHAR* Label){if(Id)Rows+=TEXT("\n\n");Rows+=(Id==Index?TEXT("> "):TEXT(""));Rows+=Label;};
        if(Book){Add(0,TEXT("HINT   X"));Add(1,TEXT("RETURN   B"));}
        else {Add(0,TEXT("UNARMED"));Add(1,TEXT("STUN GUN"));Add(2,CombatComponent->Authorized()?TEXT("BULLPUP"):TEXT("LOCKED"));}
        Caption(PadText,Rows,24);
    }
    MenuAimBeam->SetVisibility(false);ScanRay->SetVisibility(false);
    if((Menu || Selecting || Room) && Live(RightAim))
    {
        const auto Start=RightAim->GetComponentLocation();
        const auto Dir=RightAim->GetForwardVector();
        FHitResult Hit;
        float Length=180.f;
        if(Menu){const auto& Pick=WidgetPointer->GetLastHitResult(); Length=Pick.bBlockingHit?Pick.Distance:190;}
        else if(PointedOption()!=INDEX_NONE)
        {
            const auto N=PadBack->GetForwardVector();
            Length=FVector::DotProduct(PadBack->GetComponentLocation()-Start,N)/FVector::DotProduct(Dir,N);
        }
        else if(Room && FindInteractionTarget(&Hit))Length=Hit.Distance;
        DrawPointer(MenuAimBeam,Start,Start+Dir*Length);
    }
    if(Active && !Room && !Selecting && Live(LeftAim))
    {
        const auto A=LeftAim->GetComponentLocation();
        const auto B=A+LeftAim->GetForwardVector()*(Scanning?1150:175);
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(XRPointer),true,this);
        const bool Block=GetWorld()->LineTraceSingleByChannel(Hit,A,B,ECC_Visibility,Q);
        if(ClearTo(A) && (Scanning || !GetFocusedInteractionPrompt().IsEmpty()))
            DrawPointer(ScanRay,A,Block?Hit.ImpactPoint:B);
        if(Scanning && CanScanFromHand())
            if(auto* Focus=GetDetective()->FocusActor())
            {
                FVector Label=Block?Hit.ImpactPoint:Focus->GetActorLocation();
                for(const auto& Mark:GetDetective()->Marks())if(Mark.Target.Get()==Focus)Label=Mark.Center;
                const float Depth=FMath::Clamp(float(FVector::Distance(Eye,Label))*.70f,48.f,310.f);
                Label=Eye+(Label-Eye).GetSafeNormal()*Depth+FVector(0,0,Depth*.115f);
                TargetInfo->SetWorldLocationAndRotation(Label,(Eye-Label).Rotation());
                TargetInfo->SetWorldSize(FMath::Clamp(Depth*.028f,1.3f,9.f));
                TargetInfo->SetVisibility(true);
            }
    }
    if(!Active || GetWorld()->GetTimeSeconds()<NextStatus)return;
    NextStatus=GetWorld()->GetTimeSeconds()+.09f;
    auto* D=GetDetective();
    if(Scanning && D->FocusActor())
    {
        FString Subject,State;
        for(const auto& Mark:D->Marks())
            if(Mark.Target.Get()==D->FocusActor()){Subject=Mark.Label;State=Mark.Status;}
        if(D->AnalysisProgress()>0)State=FString::Printf(TEXT("%d%%"),FMath::RoundToInt(100*D->AnalysisProgress()));
        Caption(TargetInfo,Subject+TEXT("   ")+State+TEXT("\n")+Instructions(D->FocusDetail()),36);
    }
    FString Note=GetFocusedInteractionPrompt().ToString();
    if(Note.IsEmpty())Note=M->GetFeedback().ToString();
    if(Note.IsEmpty())Note=M->GetMissionObjective().ToString();
    if(Scanning && D->FocusActor())Note=D->FocusAction();
    FString Stat=FString::Printf(TEXT("HP %.0f   /   CODEX %d/%d   /   CUFF %d/%d\n%s   %s"),GetHealth(),M->GetEvidenceCollected(),
       M->GetEvidenceRequired(),M->GetArrestedCount(),M->RequiredArrests(),Scanning?TEXT("SCAN"):TEXT("WIRA"),*Instructions(Note));
    if(!Scanning && !Room && !M->IsFinale())Stat+=TEXT("\n")+Instructions(M->Guidance());
    if(M->CampaignStage()>0 && !M->IsFinale())Stat+=TEXT("\n")+M->SystemLine();
    if(auto* Boss=M->FinaleTarget())
        Stat+=FString::Printf(TEXT("\nVIP %.0f   P%d   %s"),Boss->Health,Boss->GetBossPhase(),
            Boss->Shielded()?TEXT("SHIELD / STUN"):M->FinaleArmed()?TEXT("RIFLE"):TEXT("GET RIFLE"));
    Caption(Wrist,Stat,37);
    FString Gear=Room?TEXT("RT  SELECT"):Scanning?TEXT("X  EXIT SCAN"):C==EContext::Unarmed?TEXT("UNARMED"):
        CombatComponent->GetCurrentWeapon()==EWiraWeaponType::PulseRifle?(bSupported?TEXT("BULLPUP +"):TEXT("BULLPUP")):TEXT("STUN GUN");
    if(C==EContext::Armed && Live(RightAim) && Stunner->bHiddenInGame && Bullpup->bHiddenInGame)
        Gear+=TEXT("\nMove hand back / clear muzzle");
    else if(!GetCombatFeedback().IsEmpty() && !Room)Gear+=TEXT("\n")+Instructions(GetCombatFeedback());
    EquipmentLabel->SetWorldSize(FMath::Clamp(float(FVector::Dist(GearAt,Eye)*.023),.72f,1.5f));
    Caption(EquipmentLabel,Gear,26);
    FitCaptionBack(Wrist);
    FitCaptionBack(EquipmentLabel);
}
