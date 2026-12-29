#pragma once
#if WITH_DEV_AUTOMATION_TESTS
#include "Characters/WiraVRCharacter.h"
#include "MotionControllerComponent.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetInteractionComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/Button.h"

// Explicit opt-in, no HMD. Provide synthetic tracking poses to the existing route.
// Never move a pawn, complete an objective or set combat state from this adapter.
class FWiraXRFlow
{
public:
    static bool Requested()
    {
        return FParse::Param(FCommandLine::Get(),TEXT("WiraXRSim")) &&
            FParse::Param(FCommandLine::Get(),TEXT("WiraRouteTest")) &&
            !UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
    }
    static void Pose(AWiraVRCharacter* X,const FRotator& R)
    {
        auto* Cam=X->GetGameplayCamera();
        Cam->SetWorldRotation(R);
        const auto Eye=Cam->GetComponentLocation();
        X->LeftHand->SetWorldLocationAndRotation(Eye+R.RotateVector(FVector(47,-21,-30)),R);
        X->RightHand->SetWorldLocationAndRotation(Eye+R.RotateVector((X->Chamber.IsValid() || X->Context()==AWiraVRCharacter::EContext::Menu)?FVector(36,23,-20):FVector(20,0,-10)),R);
        X->LeftAim->SetWorldLocationAndRotation(Eye+R.Vector()*8,R);
        X->RightAim->SetWorldLocationAndRotation(Eye+R.Vector()*8,R);
    }
    static void Frame(AWiraVRCharacter* X,AWiraPlayerController* PC,const TSet<FKey>& Keys)
    {
        if(!X->bSimulated)
        {
            X->bSimulated=X->bSimLeft=X->bSimRight=true;
            X->GetGameplayCamera()->bLockToHmd=false;
            X->GetGameplayCamera()->SetRelativeLocation(FVector(0,0,165));
            UE_LOG(LogTemp,Display,TEXT("XR_SIM synthetic poses, no hardware. Map=%s"),*X->GetWorld()->GetMapName());
        }
        Pose(X,PC->GetControlRotation());
        X->MoveVRForward(int(Keys.Contains(EKeys::W))-int(Keys.Contains(EKeys::S)));
        X->MoveVRRight(int(Keys.Contains(EKeys::D))-int(Keys.Contains(EKeys::A)));
    }
    static void Snap(AWiraVRCharacter* X){X->TurnVR(1);X->TurnVR(0);}
    static bool Click(AWiraVRCharacter* X,const FString& Label)
    {
        auto* Surface=X->VRPanel.Get();
        auto* Panel=Surface->GetUserWidgetObject();
        if(!Panel || !Panel->WidgetTree || !Surface->IsVisible())return false;
        const auto Size=Surface->GetDrawSize();
        FVector2D Pixel(330*Size.X/1280,438*Size.Y/720);
        if(Label!=TEXT("START"))
        {
            const FName Name(Label==TEXT("MAIN MENU")?TEXT("MainButton"):Label==TEXT("RETRY")?TEXT("RetryButton"):
                (Label==TEXT("CONTINUE EXPLORING") || Label==TEXT("RESUME"))?TEXT("StartButton"):TEXT("NextButton"));
            auto* Key=Cast<UButton>(Panel->WidgetTree->FindWidget(Name));
            if(!Key || !Key->GetIsEnabled() || !Key->IsVisible())return false;
            Pixel=Key->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2D(.5,.5));
        }
        const auto Center=Surface->GetPivot()*Size;
        const auto P=Surface->GetComponentTransform().TransformPosition(FVector(0,Center.X-Pixel.X,Center.Y-Pixel.Y));
        const auto Eye=X->GetGameplayCamera()->GetComponentLocation();
        const auto Dir=(P-Eye).GetSafeNormal();
        X->RightAim->SetWorldLocationAndRotation(Eye,Dir.Rotation());
        auto* Pointer=X->WidgetPointer.Get();
        Pointer->SetActive(true);
        X->TraceMenuRay();
        Pointer->TickComponent(.016f,LEVELTICK_PauseTick,&Pointer->PrimaryComponentTick);
        UE_LOG(LogTemp,Display,TEXT("XR_SIM_MENU %s pixel=%s hovered=%d"),*Label,*Pixel.ToString(),int(Pointer->IsOverHitTestVisibleWidget()));
        if(!Pointer->IsOverHitTestVisibleWidget())
        {
            UE_LOG(LogTemp,Warning,TEXT("XR trace start=%s panel=%s target=%s component=%s hit=%s"),*Eye.ToString(),
                *Surface->GetComponentLocation().ToString(),*P.ToString(),*GetNameSafe(Pointer->GetHoveredWidgetComponent()),*Pointer->GetLastHitResult().ToString());
            return false;
        }
        X->TriggerPressed();X->TriggerReleased();
        return true;
    }
    static bool Read(AWiraVRCharacter* X,TSubclassOf<UUserWidget> Class,const FString& Fragment)
    {
        const bool Room=Class==UWiraRoomHUD::StaticClass();
        if(!Room && !X->VRPanel->IsVisible())
        {
            auto* Label=Fragment.Contains(TEXT("Arrest Suspect")) || Fragment==X->GetWorld()->GetAuthGameMode<AWiraGameMode>()->SystemLine()?
                X->Wrist.Get():X->TargetInfo.Get();
            const auto Expected=Fragment.Contains(TEXT("Arrest Suspect"))?FString(TEXT("CUFF "))+Fragment.Right(3):Fragment;
            return Label->IsVisible() && Label->Text.ToString().Replace(TEXT("\n"),TEXT(" ")).Contains(Expected);
        }
        auto* Surface=Room?X->ChamberHUD.Get():X->VRPanel.Get();
        auto* Panel=Surface->GetUserWidgetObject();
        if(!Surface->IsVisible() || !Panel || !Panel->WidgetTree)return false;
        TArray<UWidget*> Items;
        Panel->WidgetTree->GetAllWidgets(Items);
        const FString Expected=Fragment==TEXT("ORDER RESTORED")?TEXT("MISSION COMPLETE"):
            Fragment.Contains(TEXT("HP REACHED"))?TEXT("MISSION FAILED"):Fragment==TEXT("H HINT")?TEXT("X  HINT"):Fragment;
        for(auto* Item:Items)
            if(auto* Label=Cast<UTextBlock>(Item);Label && Label->IsVisible() && Label->GetText().ToString().Contains(Expected))return true;
        return false;
    }
    static void Choose(AWiraVRCharacter* X,int Index)
    {
        X->Equipment();
        if(!X->bSelector)return;
        X->UpdateDisplay();
        const auto P=X->PadBack->GetComponentLocation()+FVector(0,0,8*(1-Index));
        X->RightAim->SetWorldRotation((P-X->RightAim->GetComponentLocation()).Rotation());
        X->TriggerPressed();X->TriggerReleased();
        UE_LOG(LogTemp,Display,TEXT("XR_SIM_EQUIP index=%d closed=%d"),Index,int(!X->bSelector));
    }
    static void Key(AWiraVRCharacter* X,FKey K,bool Down)
    {
        if(K==EKeys::LeftShift){if(Down)X->SprintDown();else X->SprintUp();}
        if(K==EKeys::SpaceBar){if(Down)X->JumpDown();else X->JumpUp();}
        if(!Down)return;
        const bool Room=X->Chamber.IsValid();
        if(K==EKeys::R && !Room)X->Observe();
        if(K==EKeys::H && Room)X->Observe();
        if(K==EKeys::Q)X->Equipment();
        if(K==EKeys::F)X->VirtualKick();
        if(K==EKeys::One || K==EKeys::Two)Choose(X,K==EKeys::One?1:2);
        if(K==EKeys::E && !Room)X->Inspect();
        if(K==EKeys::LeftMouseButton || (K==EKeys::E && Room))
        {
            X->TriggerPressed();X->TriggerReleased();
        }
    }
    static void RangeLog(AWiraVRCharacter* X,AWiraEnemyCharacter* Target)
    {
        const FVector Start=X->GunMuzzle;
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(WiraXRRouteSight),true,X);
        X->GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+X->GunAim.Vector()*500,ECC_Visibility,Q);
        UE_LOG(LogTemp,Display,TEXT("XR_SIM_RANGE target=%.0f d=%.1f handClear=%d muzzleClear=%d sight=%s component=%s context=%d"),
            Target->Health,FVector::Dist2D(X->GetActorLocation(),Target->GetActorLocation()),
            int(X->ClearTo(X->RightHand->GetComponentLocation())),int(X->ClearTo(Start)),
            *GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()),int(X->Context()));
    }
    static bool ReachCuffs(AWiraVRCharacter* X,AWiraEnemyCharacter* Enemy)
    {
        auto* Cuff=Cast<USphereComponent>(Enemy->GetDefaultSubobjectByName(TEXT("CuffTarget")));
        if(!Cuff || !Enemy->IsDowned())return false;
        const FVector To=Cuff->GetComponentLocation();
        const FVector Eye=X->GetGameplayCamera()->GetComponentLocation();
        const FVector Point=Eye+(To-Eye).GetClampedToMaxSize(90);
        X->LeftHand->SetWorldLocation(Point);
        X->LeftGrip(0);X->LeftGrip(1);X->LeftGrip(0);
        UE_LOG(LogTemp,Display,TEXT("XR_SIM_CUFF reach=%.1f gap=%.1f accepted=%d"),FVector::Dist(Point,Eye),FVector::Dist(Point,To),int(Enemy->IsDefeated));
        return Enemy->IsDefeated;
    }
    static bool Punch(AWiraVRCharacter* X,AWiraEnemyCharacter* Target,bool Left=false)
    {
        const FVector Start=X->GetActorLocation()+FVector(0,0,26);
        const FVector Dir=(Target->GetActorLocation()-Start).GetSafeNormal2D();
        auto* Hand=Left?X->LeftHand.Get():X->RightHand.Get();
        auto& H=Left?X->LeftState:X->RightState;
        H.Valid=false;
        const float Health=Target->Health;
        for(int Step=0;Step<=8;++Step)
        {
            Hand->SetWorldLocation(Start+Dir*(16+Step*8));
            X->Squeeze(Left,Step>=2?1.f:0.f);
            X->TickHand(Hand,H,Left,.025f);
            if(H.Gate.Hit)break;
        }
        const bool Hit=H.Gate.Hit && Target->Health<Health;
        UE_LOG(LogTemp,Display,TEXT("XR_SIM_PUNCH valid=%d hp=%.0f->%.0f left=%d"),int(Hit),Health,Target->Health,int(Left));
        H.Valid=false;X->Squeeze(Left,0);
        return Hit;
    }
};
#endif
