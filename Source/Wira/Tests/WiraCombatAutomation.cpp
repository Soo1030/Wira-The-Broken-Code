#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraMissionSetup.h"
#include "AI/WiraEnemyCharacter.h"
#include "Characters/WiraCharacter.h"
#include "Combat/WiraCombatComponent.h"
#include "Tests/WiraPoseCapture.h"
#include "Tests/WiraFeelReview.h"
#include "Game/WiraProgressSubsystem.h"
#include "Combat/WiraRifleLocker.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"

// Deliberate state/clock fixtures run only in the engine template. MainRoute remains the input regression.
struct FWiraCombatProbe final : IAutomationLatentCommand
{
    using ES=EWiraEnemyState;
    using EM=EWiraMove;
    FAutomationTestBase* Test;
    explicit FWiraCombatProbe(FAutomationTestBase* In):Test(In){}
    double Start=FPlatformTime::Seconds(),Since=0;
    double NextCapture=0;
    FWiraFeelReview Review;
    int32 ReviewFrames=0;
    int32 Step=0;
    float Before=0;
    FVector Old;
    APlayerController* PC=nullptr;
    AWiraCharacter* P=nullptr;
    AWiraEnemyCharacter* E=nullptr;
    AWiraRifleLocker* Locker=nullptr;
    ACameraActor* Cam=nullptr;
    FWiraPoseCapture HeroTake,EnemyTake;
    TSet<FString> Captured;
    TWeakObjectPtr<UWorld> PreviousWorld;
    bool Retrying=false;
    void Tap(FKey Key)
    {
        for(auto Event:{IE_Pressed,IE_Released})
            PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,Event,FPlatformTime::Cycles64()));
    }
    void Aim(AActor* Target)
    {
        PC->SetControlRotation((Target->GetActorLocation()-P->GetGameplayCamera()->GetComponentLocation()).Rotation());
    }
    void Photo(const FString& Label)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("WiraCleanTakes")) || Review.bActive)
        {
            if(!Captured.Contains(Label))UE_LOG(LogTemp,Display,TEXT("FEEL_TAG %s %d"),*Label,Review.FrameNumber-1);
            Captured.Add(Label);return;
        }
        if(!Captured.Contains(Label) && !FScreenshotRequest::IsScreenshotRequested())
        {
            Captured.Add(Label);FScreenshotRequest::RequestScreenshot(TEXT("Fight_")+Label,true,true);
        }
    }
    void Scene(bool External)
    {
        if(!External){PC->SetViewTarget(P);return;}
        if(!Cam)Cam=P->GetWorld()->SpawnActor<ACameraActor>();
        auto Loc=(E->GetActorLocation()+P->GetActorLocation())*.5;
        Cam->SetActorLocationAndRotation(Loc+FVector(35,432,64),FRotator(-6,-95,0));
        Cam->GetCameraComponent()->SetFieldOfView(62);
        PC->SetViewTarget(Cam);
    }
    void Check(bool Pass,const TCHAR* Name)
    {
        Test->TestTrue(Name,Pass);
        UE_LOG(LogTemp,Display,TEXT("FIGHT_CHECK %s %s"),Pass?TEXT("PASS"):TEXT("FAIL"),Name);
    }
    bool Update() override
    {
        UWorld* W=nullptr;
        for(auto& C:GEngine->GetWorldContexts())if(C.WorldType==EWorldType::Game)W=C.World();
        const bool Recording=FParse::Param(FCommandLine::Get(),TEXT("WiraReviewFrames"));
        // Synchronous HD readback costs wall time. Sample against simulation time,
        // keep all strike windows and assertions identical to the live run.
        if(FPlatformTime::Seconds()-Start>(Recording?300.:100.)){Test->AddError(FString::Printf(TEXT("Combat timeout step %d"),Step));return true;}
        if(!W)return false;
        auto* Mode=W->GetAuthGameMode<AWiraGameMode>();
        PC=W->GetFirstPlayerController();P=PC?Cast<AWiraCharacter>(PC->GetPawn()):nullptr;
        if(!P || !Mode || W->GetTimeSeconds()<1.3f)return false;
        auto* C=P->GetCombatComponent();
        const float T=W->GetTimeSeconds(),A=T-Since;
        const bool Boss=FParse::Param(FCommandLine::Get(),TEXT("WiraBossLab"));
        auto Next=[&](){Since=T;++Step;UE_LOG(LogTemp,Display,TEXT("FIGHT_STEP %d enemy=%.0f player=%.0f"),Step,E?E->Health:0,P->GetHealth());};
        if(Retrying && PreviousWorld.Get()==W)return false;
        if(Step==0)NextCapture=0;
        if(!Retrying)Review.Sample(W);
        if(Recording && !Review.bActive && Step>0 && T>=NextCapture && !FScreenshotRequest::IsScreenshotRequested() && ReviewFrames<450)
        {
            NextCapture=T+.079;
            const auto Track=FString::Printf(TEXT("ReviewVisual%s_%04d"),Boss?TEXT("Boss"):TEXT("Player"),ReviewFrames++);
            FScreenshotRequest::RequestScreenshot(Track,true,false);
            UE_LOG(LogTemp,Display,TEXT("REVIEW_FRAME %s %.3f"),*Track,T);
        }
        const bool Avoid=FParse::Param(FCommandLine::Get(),TEXT("WiraAvoidLab"));
        if(Step==0)
        {
            if(!Retrying && FParse::Param(FCommandLine::Get(),TEXT("WiraLegacyProbe")))
            {
                for(const TCHAR* Version:{TEXT("Deploy1080"),TEXT("VisualFullD")})
                {
                    TArray<uint8> Data;
                    const FString File=FPaths::ProjectSavedDir()/TEXT("Feel")/(FString(Version)+TEXT(".sav"));
                    auto* Save=FFileHelper::LoadFileToArray(Data,*File)?Cast<UWiraProgressSave>(UGameplayStatics::LoadGameFromMemory(Data)):nullptr;
                    Check(Save && !Save->CompletedMaps.IsEmpty() && !Save->UnlockedMaps.IsEmpty(),TEXT("read historical progress in memory"));
                    if(Save)UE_LOG(LogTemp,Display,TEXT("FEEL_SAVE %s done=%d available=%d archive=%d core=%d"),Version,Save->CompletedMaps.Num(),Save->UnlockedMaps.Num(),Save->ClosedCases.Num(),Save->bCoreRestored);
                }
            }
            if(W->GetOutermost()->GetName()!=TEXT("/Engine/Maps/Templates/Template_Default") || Mode->CampaignStage()!=-1)
            {Test->AddError(TEXT("Template only"));return true;}
            if(!P->GetCharacterMovement()->IsMovingOnGround())return false;
            const FTransform Spawn(FRotator(0,180,0),P->GetActorLocation()+FVector(Boss?138:106,0,0));
            E=W->SpawnActorDeferred<AWiraEnemyCharacter>(AWiraEnemyCharacter::StaticClass(),Spawn,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
            E->EnemyKind=Boss?EWiraEnemyKind::BossVIP:EWiraEnemyKind::Scavenger;
            E->bUseNavigation=false;E->FinishSpawning(Spawn);
            E->Interrupt(ES::Recovering,60);E->SpecialReady=T+60;
            Check(E->Health==(Boss?500:250),TEXT("initial HP"));
            Check(P->GetHealth()==100,TEXT("officer HP"));
            if(Retrying)
            {
                Check(Boss && !Mode->IsMissionComplete() && !C->Authorized() && E->GetBossPhase()==1 && !E->Resolved && !C->Locked(),TEXT("VIP retry reset"));
                E->TakeWiraDamage(350,false);Step=20;Since=T;return false;
            }
            Tap(EKeys::Two);Check(!C->Authorized(),TEXT("slot 2 locked"));
            if(Boss)
            {
                Locker=W->SpawnActor<AWiraRifleLocker>(P->GetActorLocation()+FVector(0,-102,-40),FRotator::ZeroRotator);
                Locker->LinkedBoss=E;Aim(Locker);
            }
            else {PC->SetControlRotation(FRotator(0,180,0));Tap(EKeys::Zero);}
            Next();return false;
        }
        if(!IsValid(E) && Step<18){Test->AddError(TEXT("unexpected enemy removal"));return true;}
        if(Step==20)
        {
            if(A<1.32)return false;
            E->BeginMove(EM::Burst,P,2.05);Next();return false;
        }
        if(Step==21)
        {
            EnemyTake.Sample(E->GetMesh(),TEXT("A_Burst"));
            if(A<2.14)return false;
            EnemyTake.Flush();
            Check(P->GetHealth()==50 && E->State==ES::Recovering,TEXT("phase three burst 50 once"));
            return true;
        }
        if(Avoid && !Boss)
        {
            switch(Step)
            {
            case 1:
                if(A<.6)return false;
                Aim(E);E->BeginMove(EM::Strike,P,E->WindupSeconds);Next();break;
            case 2:
                if(A<.8)return false;
                Check(P->GetHealth()==90,TEXT("ambush hit 10"));
                E->Interrupt(ES::Recovering,15);E->RetreatAt=0;Old=P->GetActorLocation();Next();break;
            case 3:
                if(FVector::Dist2D(Old,P->GetActorLocation())<215 && A<1.2){P->AddMovementInput(-FVector::ForwardVector);return false;}
                if(P->GetVelocity().Size2D()>1 && A<1.6)return false;
                Check(E->BeginSignature(P,E->GetDistanceTo(P)),TEXT("throw prepared"));
                Old=P->GetActorLocation();Next();break;
            case 4:
                if(A>.55 && FVector::Dist2D(Old,P->GetActorLocation())<260)P->AddMovementInput(FVector::RightVector);
                if(A<2.86)return false;
                Check(P->GetHealth()==90 && !E->Delivered,TEXT("walk outside device radius"));
                E->Interrupt(ES::Recovering,30);E->RetreatAt=0;E->SetActorTickEnabled(false);
                {
                    const FTransform Spawn(FRotator(0,180,0),P->GetActorLocation()+FVector(260,0,0));
                    E=W->SpawnActorDeferred<AWiraEnemyCharacter>(AWiraEnemyCharacter::StaticClass(),Spawn,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
                    E->EnemyKind=EWiraEnemyKind::CableThief;E->bUseNavigation=false;E->FinishSpawning(Spawn);
                    Check(E->BeginSignature(P,E->GetDistanceTo(P)),TEXT("voltage prepared"));Old=P->GetActorLocation();
                }
                Next();break;
            case 5:
                if(FVector::Dist2D(Old,P->GetActorLocation())<258)P->AddMovementInput(-FVector::RightVector);
                if(A<2.12)return false;
                Check(P->GetHealth()==90 && C->Stacks==0 && !C->Locked(),TEXT("missed voltage no stack"));
                Check(E->Disrupt() && !E->Disrupt() && E->State==ES::Stunned,TEXT("grounding and cooldown"));
                E->SpecialReady=T+30;E->Interrupt(ES::Recovering,20);C->Shock();C->Shock();Next();break;
            case 6:
                if(A<1.2)return false;
                Check(C->Stacks==1 && !C->Locked() && C->Protected(),TEXT("one second release and grace"));
                Next();break;
            case 7:
                if(A<7.1)return false;
                Check(C->Stacks==0 && !C->Protected(),TEXT("voltage decays after eight seconds"));
                return true;
            }
            return false;
        }
        if(IsValid(E))
        {
            FString Clip;
            if(Boss)
            {
                if(Step==4)Clip=TEXT("A_Brawler");
                if(Step==5 || Step==6)Clip=TEXT("A_Palm");
                if(Step==7)Clip=TEXT("A_Shield");
                if(Step==14)Clip=TEXT("A_Collapse");
            }
            else
            {
                if(Step==6)Clip=TEXT("A_Stagger");
                if(Step==8 || Step==9)Clip=TEXT("A_Shock");
                if(Step==10 && E->Move==EM::Device)Clip=TEXT("A_Disruptor");
                if(Step==12)Clip=TEXT("A_Down");
                if(Step==14)Clip=TEXT("A_Restrain");
            }
            EnemyTake.Sample(E->GetMesh(),Clip);
        }
        if(!Boss)
        {
            TInlineComponentArray<USkeletalMeshComponent*> Body(P);
            for(auto* Part:Body)if(Part!=P->GetMesh())
                HeroTake.Sample(Part,Step==4?TEXT("A_Left"):Step==5?TEXT("A_Right"):(Step==6 || (Step==7 && A<.2))?TEXT("A_Kick"):Step==8?TEXT("A_Fire"):Step==14?TEXT("A_Cuff"):TEXT(""));
        }
        if(Boss)
        {
            switch(Step)
            {
            case 1:
                if(A>.24)Photo(TEXT("Locker"));
                if(A<.6)return false;
                Tap(EKeys::E);Next();break;
            case 2:
                if(A<.6)return false;
                Check(C->Authorized() && C->GetCurrentWeapon()==EWiraWeaponType::PulseRifle,TEXT("deliberate rifle pickup"));
                Aim(E);Next();break;
            case 3:
                if(A>.12)Photo(TEXT("Rifle"));
                if(A<.4)return false;
                Tap(EKeys::LeftMouseButton);
                E->BeginMove(EM::Strike,P,E->WindupSeconds);Next();break;
            case 4:
                if(A>.045 && A<.18 && C->Action==4)Photo(TEXT("Live_Fire"));
                if(A>.25 && !Cam)Scene(true);
                if(A>.82)Photo(TEXT("Brawler"));
                if(A<1.2)return false;
                Check(E->Health==480,TEXT("20 live damage"));Check(P->GetHealth()==85,TEXT("boss normal 15"));
                E->BeginMove(EM::Palm,P,E->Special.Windup);Next();break;
            case 5:
                if(A>.6 && A<1.1 && !Captured.Contains(TEXT("Palm_Load"))){Photo(TEXT("Palm_Load"));Check(P->GetHealth()==85,TEXT("palm no early damage"));}
                if(A>1.23)Photo(TEXT("Palm_Contact"));
                if(A<1.65)return false;
                Check(P->GetHealth()==35,TEXT("palm 50 once"));Next();break;
            case 6:
                if(A<1.1)return false;
                E->TakeWiraDamage(130,false);Check(E->GetBossPhase()==2 && E->Shielded(),TEXT("shield at 70 percent"));
                Scene(false);Aim(E);Tap(EKeys::R);Next();break;
            case 7:
                if(A<1.2)return false;
                Photo(TEXT("Shield_Scan"));Check(P->GetDetective()->FocusDetail().Contains(TEXT("relay")),TEXT("scanner weakness"));
                Tap(EKeys::LeftMouseButton);Tap(EKeys::One);Next();break;
            case 8:
                if(A<.45)return false;
                Check(E->Health==350,TEXT("shield blocks live shot"));Tap(EKeys::LeftMouseButton);Tap(EKeys::R);Tap(EKeys::Two);Next();break;
            case 9:
                if(A<1.15)return false;
                Check(!E->Shielded(),TEXT("stun disrupts"));Tap(EKeys::LeftMouseButton);Next();break;
            case 10:
                if(A<.3)return false;
                Check(E->Health==330,TEXT("disruption opens vulnerability"));
                E->TakeWiraDamage(180,false);Check(E->GetBossPhase()==3,TEXT("phase three at 30 percent"));Scene(true);
                 E->SpecialReady=T+9;Next();break;
            case 11:
                if(A>.38)Photo(TEXT("Phase3"));if(A<1.3)return false;
                E->BeginMove(EM::Burst,P,2.05);Next();break;
            case 12:
                if(A<.6)return false;
                Photo(TEXT("Burst_Warning"));Scene(false);Aim(E);Next();break;
            case 13:
                if(A<.37)return false;
                E->TakeWiraDamage(999,false);Check(E->Health==1 && !E->IsDowned(),TEXT("nonlethal cannot finish VIP"));
                Tap(EKeys::LeftMouseButton);Scene(true);Next();break;
            case 14:
                if(A>.85)Photo(TEXT("Mechanical_Failure"));
                if(A>1.85)Photo(TEXT("Collapse"));
                if(A>2.63)Photo(TEXT("Dissolve"));
                if(A<3.1)return false;
                Check(E->State==ES::Collapse && E->Health==0,TEXT("live finish"));
                EnemyTake.Flush();Check(!E->Resolved && !E->TryArrest(),TEXT("VIP holds pose and rejects arrest"));Step=18;Since=T;break;
            default:
                if(A<.45 && !Mode->IsMissionComplete())return false;
                Check(Mode->IsMissionComplete() && Mode->GetArrestedCount()==0,TEXT("boss mission separate completion"));
                Review.Finish(W);PreviousWorld=W;Retrying=true;E=nullptr;Locker=nullptr;Cam=nullptr;Step=0;Mode->RetryMission();return false;
            }
            return false;
        }
        switch(Step)
        {
        case 1:
            if(A>.55)Photo(TEXT("Guard"));
            if(A<.95)return false;
            Check(C->GetCurrentWeapon()==EWiraWeaponType::Unarmed,TEXT("unarmed mode"));
            Tap(EKeys::LeftMouseButton);Next();break;
        case 2:
            if(A<.56)return false;
            Check(E->Health==250,TEXT("miss no damage"));Aim(E);Next();break;
        case 3:
            if(A>.10)Photo(TEXT("Ready"));
            if(A<.35)return false;
            Tap(EKeys::LeftMouseButton);Tap(EKeys::RightMouseButton);
            Check(E->Health==250,TEXT("no damage on input"));Next();break;
        case 4:
            if(A>.19)Photo(TEXT("Left"));
            if(A<.55)return false;
            Check(E->Health==240,TEXT("left 10 once"));Tap(EKeys::RightMouseButton);Next();break;
        case 5:
            if(A>.18)Photo(TEXT("Right"));
            if(A<.53)return false;
            Check(E->Health==230,TEXT("right 10"));Old=E->GetActorLocation();Tap(EKeys::F);Next();break;
        case 6:
            if(A>.38)Photo(TEXT("Kick"));
            if(A>.58)Photo(TEXT("Stagger"));
            if(A<.71)return false;
            UE_LOG(LogTemp,Display,TEXT("PUSH distance=%.2f"),FVector::Dist2D(Old,E->GetActorLocation()));
            Check(E->Health==220,TEXT("kick 10"));Check(FMath::IsNearlyEqual(FVector::Dist2D(Old,E->GetActorLocation()),80.,4.),TEXT("safe push 80 cm"));
            E->Interrupt(ES::Recovering,20);
            Tap(EKeys::One);Next();break;
        case 7:
            if(A>.36 && !C->Aiming && A<.66)PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::RightMouseButton,IE_Pressed,FPlatformTime::Cycles64()));
            if(A>.46 && C->Aiming)Photo(TEXT("ADS"));
            if(A<.66)return false;
            PC->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::RightMouseButton,IE_Released,FPlatformTime::Cycles64()));
            Aim(E);Tap(EKeys::LeftMouseButton);Tap(EKeys::LeftMouseButton);Next();break;
        case 8:
            if(C->Action==4 && E->Health==205)Photo(TEXT("Stun"));
            if(A<.28)return false;
            Check(E->Health==205,TEXT("stun 15 once"));Check(E->State==ES::Stunned,TEXT("electrical stun"));
            // Make the signature eligible before the first AI update after stun.
            // Waiting until after the stun let the suspect close inside the 160 cm throw minimum.
            E->SpecialReady=0;E->LastSeenTime=T;Next();break;
        case 9:
            if(A<.58 && P->GetDistanceTo(E)<225)
                P->AddMovementInput((P->GetActorLocation()-E->GetActorLocation()).GetSafeNormal2D());
            Aim(E);
            if(A<1.02 || (A<1.6 && E->State==ES::Stunned))return false;
            Check(E->Move==EM::Device && E->State==ES::Windup,TEXT("device windup after stun"));
            Tap(EKeys::LeftMouseButton);Next();break;
        case 10:
            if(Review.bActive && A>1.f)
            {
                FVector Device;
                if(A<2.15f && E->HasDevice(Device))
                    PC->SetControlRotation((Device-P->GetGameplayCamera()->GetComponentLocation()).Rotation());
                else Aim(E);
            }
            if(A>.25 && !Captured.Contains(TEXT("Device_Load")))
            {
                Check(E->Health==190 && E->State!=ES::Stunned,TEXT("stun resistance"));
                Photo(TEXT("Device_Load"));
            }
            if(A>.55)Photo(TEXT("Device_Throw"));
            if(A>1.2)Photo(TEXT("Device_Radius"));
            if(A<2.9)return false;
            Check(P->GetHealth()==50,TEXT("device 50 once"));Old=E->GetActorLocation();Tap(EKeys::R);Next();break;
        case 11:
            if(A<.81)return false;
            Aim(E);Photo(TEXT("Track"));
            if(A<1.55)return false;
            Check(FVector::Dist2D(Old,E->GetActorLocation())>75,TEXT("retreat without cover"));
            Check(P->GetDetective()->SuspectIdentified(),TEXT("scanner tracking"));Tap(EKeys::R);
            E->Interrupt(ES::Recovering,15);E->ReceiveStrike(190,true,0);
            Check(E->Health==0 && !E->TryArrest(),TEXT("knockdown precedes arrest"));Next();break;
        case 12:
            if(A>.54)Photo(TEXT("Knockdown"));
            if(A<.99)return false;
            Aim(E);
            if(P->GetDistanceTo(E)>128 && A<3.65)
            {
                P->AddMovementInput((E->GetActorLocation()-P->GetActorLocation()).GetSafeNormal2D());
                return false;
            }
            Check(E->IsDowned() && Mode->GetArrestedCount()==0,TEXT("downed not counted"));
            Next();break;
        case 13:
            Aim(E);
            if(A<.28)return false;
            Photo(TEXT("Arrest"));Tap(EKeys::E);
            Next();break;
        case 14:
            if(E->IsDefeated && !Captured.Contains(TEXT("Commit")))
            {
                Captured.Add(TEXT("Commit"));
                Check(P->GetFocusedInteractionPrompt().IsEmpty() && P->GetDetective()->FocusActor()!=E,TEXT("arrest prompt gone on commit"));
            }
            if(A>.32)Photo(TEXT("Cuffs"));
            if(A<1.1)return false;
            HeroTake.Flush();EnemyTake.Flush();Check(E->IsDefeated && Mode->GetArrestedCount()==1 && !E->TryArrest(),TEXT("one E arrest"));
            Check(!P->GetFocusedInteractionPrompt().ToString().Contains(TEXT("Arrest suspect")) && P->GetDetective()->FocusActor()!=E,TEXT("cleared arrest focus"));
            Review.Finish(W);return true;
        }
        return false;
    }
};
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWiraFightingTest,"Wira.Play.CombatLab",EAutomationTestFlags::ClientContext|EAutomationTestFlags::EngineFilter)
bool FWiraFightingTest::RunTest(const FString& Parameters)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("WiraRouteTest")))return false;
    ADD_LATENT_AUTOMATION_COMMAND(FWiraCombatProbe(this));
    return true;
}
#endif
