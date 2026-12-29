#include "Interaction/WiraDetectiveComponent.h"
#include "Characters/WiraVRCharacter.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraMedia.h"
#include "AI/WiraEnemyCharacter.h"
#include "Interaction/WiraPuzzleGateway.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Components/PostProcessComponent.h"
#include "Components/MeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"

UWiraDetectiveComponent::UWiraDetectiveComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=false;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UWiraDetectiveComponent::SetScanSource(USceneComponent* Source)
{
    Origin=Source;
    ResetFocus();
}

float UWiraDetectiveComponent::FadeFor(const AActor* A) const
{
    return Enabled && !Focus.IsValid() && A && A==Leaving.Get()?
        FMath::Clamp(1.f-(GetWorldTime()-LeftAt)/.22f,0.f,1.f):0.f;
}
void UWiraDetectiveComponent::ForgetArrested(AActor* Target)
{
    if(Focus.Get()==Target)ResetFocus();
    if(Leaving.Get()==Target)Leaving.Reset();
    Visible.RemoveAll([Target](const FWiraScanMark& Mark){return Mark.Target.Get()==Target;});
}
void UWiraDetectiveComponent::ResetFocus()
{
    if(Focus.IsValid()){Leaving=Focus;LeftAt=GetWorldTime();}
    Focus.Reset();
    Fraction=FocusedSeconds=0;
}

void UWiraDetectiveComponent::PlayCue(FName Key,float Pitch,float Volume) const
{
    if(Key.IsNone() || CueVolume<=0)return;
    if(auto* Sound=WiraMedia::Sound(Key.ToString()))
        UGameplayStatics::PlaySound2D(this,Sound,CueVolume*Volume,Pitch);
}

float UWiraDetectiveComponent::GetWorldTime() const {return GetWorld()->GetTimeSeconds();}
void UWiraDetectiveComponent::Toggle()
{
    auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(!Mode || !Mode->IsGameplayActive() || Mode->IsPuzzleVisitActive())return;
    Enabled=!Enabled;
    Leaving.Reset();
    WeakSector=-1;
    StartedPulse=GetWorldTime();
    Elapsed=0;
    ResetFocus();
    Visible.Reset();
    UpdateOutlines();
    SetComponentTickEnabled(true);
    PlayCue(TEXT("sfx_ui_navigate"),Enabled?1.28f:.78f);
    if(Enabled)RefreshTargets();
    Mode->OnHUDChanged.Broadcast();
    UE_LOG(LogTemp,Display,TEXT("DETECTIVE_TOGGLE stage=%d active=%d"),Mode->CampaignStage(),int32(Enabled));
}

void UWiraDetectiveComponent::Stop()
{
    Enabled=false;
    WeakSector=-1;
    ResetFocus();
    Visible.Reset();
    UpdateOutlines();
    Alpha=Elapsed=0;
    if(Lens)Lens->bEnabled=false;
    SetComponentTickEnabled(false);
}

void UWiraDetectiveComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    Stop();
    Super::EndPlay(Reason);
}

void UWiraDetectiveComponent::UpdateVisuals()
{
    const float Amount=Alpha*FMath::Clamp(FilterStrength,0.f,1.f);
    if(Amount<=0)
    {
        if(Lens)Lens->bEnabled=false;
        return;
    }
    if(!Lens)
    {
        // An independent, local blend layer keeps camera settings and power volumes intact.
        Lens=NewObject<UPostProcessComponent>(GetOwner());
        Lens->bUnbound=true;
        Lens->Priority=150;
        Lens->Settings.bOverride_ColorSaturation=true;
        Lens->Settings.ColorSaturation=FVector4(1,1,1,.60);
        Lens->Settings.bOverride_ColorGain=true;
        Lens->Settings.ColorGain=FVector4(.72,1.03,1.18,1.03);
        Lens->Settings.bOverride_ColorOffset=true;
        Lens->Settings.ColorOffset=FVector4(0,.009,.022,0);
        if(auto* Source=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Campaign/M_WiraInvestigation.M_WiraInvestigation")))
        {
            OutlineMaterial=UMaterialInstanceDynamic::Create(Source,Lens);
            Lens->Settings.AddBlendable(OutlineMaterial,1);
        }
        Lens->RegisterComponent();
    }
    Lens->bEnabled=true;
    Lens->BlendWeight=FMath::SmoothStep(0.f,1.f,Amount);
    if(OutlineMaterial)
    {
        OutlineMaterial->SetScalarParameterValue(TEXT("FirstCode"),float(FMath::Clamp(FirstStencil,1,252)));
        OutlineMaterial->SetScalarParameterValue(TEXT("Strength"),bUseOutlines?1.f:0.f);
    }
}

void UWiraDetectiveComponent::UpdateOutlines()
{
    // Own only previously unused meshes. Never clear another system's stencil.
    TMap<TWeakObjectPtr<UPrimitiveComponent>,int32> Wanted;
    if(Enabled && bUseOutlines && FilterStrength>0 && OutlineMaterial)
        for(const auto& Mark:Visible)
        {
            auto* A=Mark.Target.Get();
            if(!A)continue;
            if(const auto* File=Cast<AWiraFieldNode>(A);File && (File->IsLogged() || File->IsResolved()))continue;
            TInlineComponentArray<UMeshComponent*> Meshes(A);
            for(auto* Mesh:Meshes)
            {
                if(!Mesh || !Mesh->IsVisible() || Mesh->bHiddenInGame)continue;
                if(A->IsA<AWiraFieldNode>() && Mesh->Bounds.SphereRadius>145)continue;
                if(A->IsA<AWiraEnemyCharacter>() && Mesh!=CastChecked<AWiraEnemyCharacter>(A)->GetMesh())continue;
                if(!Outlined.Contains(Mesh) && (Mesh->bRenderCustomDepth || Mesh->CustomDepthStencilValue!=0))continue;
                Wanted.Add(Mesh,FMath::Clamp(FirstStencil,1,252)+int32(Mark.Kind));
            }
        }
    for(auto& Pair:Outlined)
        if(auto* Mesh=Pair.Key.Get();Mesh && !Wanted.Contains(Pair.Key) && Mesh->CustomDepthStencilValue==Pair.Value)
        {
            Mesh->SetRenderCustomDepth(false);
            Mesh->SetCustomDepthStencilValue(0);
        }
    for(auto& Pair:Wanted)
        if(Outlined.FindRef(Pair.Key)!=Pair.Value)
        {
            Pair.Key->SetCustomDepthStencilValue(Pair.Value);
            Pair.Key->SetRenderCustomDepth(true);
        }
    Outlined=MoveTemp(Wanted);
}

void UWiraDetectiveComponent::RefreshTargets()
{
    Gateways.Reset();
    Rewards.Reset();
    for(TActorIterator<AWiraPuzzleGateway> It(GetWorld());It;++It)Gateways.Add(*It);
    for(TActorIterator<AWiraEvidencePickup> It(GetWorld());It;++It)Rewards.Add(*It);
    CacheUntil=GetWorld()->GetTimeSeconds()+2;
}

void UWiraDetectiveComponent::TickComponent(float DT,ELevelTick Type,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(DT,Type,Fn);
    // Input can pause the world after this frame's component ticks have been queued.
    if(UGameplayStatics::IsGamePaused(this))return;
    auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(!Mode || !Mode->IsGameplayActive() || Mode->IsPuzzleVisitActive()){Stop();return;}
    const float OldAlpha=Alpha;
    Alpha=FMath::FInterpConstantTo(Alpha,Enabled?1.f:0.f,DT,1.f/FMath::Max(.1f,FadeSeconds));
    if(OldAlpha!=Alpha || LastStrength!=FilterStrength || LastBase!=FirstStencil || LastOutline!=bUseOutlines)
    {
        UpdateVisuals();
        LastStrength=FilterStrength;
        LastBase=FirstStencil;
        LastOutline=bUseOutlines;
    }
    if(!Enabled){if(Alpha<=0)SetComponentTickEnabled(false);return;}
    Elapsed+=DT;
    if(Elapsed<FMath::Clamp(ScanInterval,.03f,.25f))return;
    if(GetWorld()->GetTimeSeconds()>=CacheUntil)RefreshTargets();
    FVector Eye;
    FRotator View;
    if(auto* XR=Cast<AWiraVRCharacter>(GetOwner()); XR && !XR->CanScanFromHand())
    {
        // A lost controller must not fall back to HMD aim or keep analysing.
        Elapsed=0;ResetFocus();Visible.Reset();UpdateOutlines();return;
    }
    if(auto* Tool=Origin.Get()){Eye=Tool->GetComponentLocation();View=Tool->GetComponentRotation();}
    else if(auto* PC=GetWorld()->GetFirstPlayerController())PC->GetPlayerViewPoint(Eye,View);
    else {Stop();return;}
    Sample(*Mode,Eye,View.Vector(),FMath::Min(Elapsed,.15f));
    Elapsed=0;
    UpdateOutlines();
}

bool UWiraDetectiveComponent::SuspectIdentified() const
{
    const auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    return Identified || (M && (!M->KnownSuspect().IsNone() || M->GetArrestedCount()>0));
}

void UWiraDetectiveComponent::Sample(AWiraGameMode& Mode,const FVector& Eye,const FVector& Forward,float Delta)
{
    Visible.Reset();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(WiraInvestigation),true,GetOwner());
    if(Origin.IsValid())Q.AddIgnoredActor(Origin->GetOwner());
    FHitResult Crosshair;
    GetWorld()->LineTraceSingleByChannel(Crosshair,Eye,Eye+Forward*3000,ECC_Visibility,Q);
    auto* Direct=Mode.ResolveInteraction(Crosshair.GetActor());
    AActor* Best=nullptr;
    double Score=-1;
    auto Mark=[&](AActor* A,FVector At,FVector Half,float Range,EWiraScanKind Kind,
                  const FString& Label,const FString& Status,bool Highlight=true)
    {
        if(!IsValid(A) || A->IsHidden())return;
        const FVector To=At-Eye;
        const double Dot=Forward|To.GetSafeNormal();
        if(To.SizeSquared()>FMath::Square(double(Range)) || Dot<.62)return;
        FHitResult Hit;
        const bool Block=GetWorld()->LineTraceSingleByChannel(Hit,Eye,At,ECC_Visibility,Q);
        const bool Panel=A->IsA<AWiraFieldNode>();
        if(Block && Mode.ResolveInteraction(Hit.GetActor())!=A)return;
        if(Panel && !Block)return;
        const bool Aligned=Direct==A || (Dot>(Focus.Get()==A?.996:.998) && (!Panel || !Direct));
        if(Aligned)
        {
            const double Rank=Dot+(Direct==A?2.:0.)+(Focus.Get()==A?.005:0.);
            if(Rank>Score){Score=Rank;Best=A;}
        }
        if(!Highlight && !Aligned && Focus.Get()!=A && FadeFor(A)<=0)return;
        static const FLinearColor Colors[]={FLinearColor(1,.39,.042),FLinearColor(.03,.83,1),
            FLinearColor(1,.085,.105),FLinearColor(.11,1,.49)};
        Visible.Add({A,At,Half,Label,Status,Colors[int32(Kind)],Kind});
    };
    WeakSector=-1;
    double Closest=SignalRangeCm;
    for(auto Weak:Mode.CaseFiles())
    {
        auto* File=Weak.Get();
        if(!File || (!Mode.AllowsScan(File) && !File->IsLogged()))continue;
        const bool Solved=File->IsResolved();
        const bool Done=File->IsLogged();
        const auto Kind=(Solved || Done)?EWiraScanKind::Verified:File->File.Category;
        const auto At=File->ScanPoint();
        const auto& Volume=File->File.ScanExtent;
        const FVector Half=FBox(-Volume,Volume).TransformBy(File->GetActorTransform()).GetExtent();
        const int32 Prior=Visible.Num();
        Mark(File,At,Half,File->File.RangeCm,Kind,File->Label(),
            Solved?TEXT("RESTORED"):Done?TEXT("VERIFIED"):File->IsScanned()?TEXT("ANALYSED"):TEXT("DETECTED"),
            File->File.bHighlight && !Done && !Solved);
        // Expose only a coarse sector, never an occluded transform, actor label or suspect.
        const double Distance=FVector::Dist(At,Eye);
        if(bUseSignals && !Done && !Solved && !File->IsHidden() && !File->IsScanned() &&
           Distance<Closest && File->File.bHighlight && Prior==Visible.Num())
        {
            Closest=Distance;
            const double Bearing=FRotator::NormalizeAxis((At-Eye).Rotation().Yaw-Forward.Rotation().Yaw);
            WeakSector=(FMath::RoundToInt(Bearing/45.)+8)%8;
        }
    }
    for(auto Weak:Gateways)
        if(auto* Gate=Weak.Get();Gate && !Gate->IsHidden() && IsValid(Gate->Station))
        {
            const bool Solved=Gate->Station->IsSolved();
            Mark(Gate,Gate->GetActorLocation()+FVector(0,0,56),FVector(120,120,45),ContactRange,
                Solved?EWiraScanKind::Verified:EWiraScanKind::Technology,Gate->GetVisitTitle().ToString(),Gate->ScanStatus());
        }
    for(auto Weak:Rewards)
        if(auto* Reward=Weak.Get();Reward && !Reward->IsCollected() && !Reward->IsPickupLocked())
            Mark(Reward,Reward->GetActorLocation(),FVector(25),ContactRange,EWiraScanKind::Verified,TEXT("Codex"),TEXT("RECOVER [E]"));
    if(auto* Terminal=Mode.GetDeploymentTerminal())
        Mark(Terminal,Terminal->AimPoint(),FVector(33,33,20),ContactRange,
            Terminal->IsUnlocked()?EWiraScanKind::Verified:EWiraScanKind::Technology,TEXT("Deployment"),Terminal->IsUnlocked()?TEXT("READY"):TEXT("LOCKED"));
    for(auto Weak:Mode.Suspects())
        if(auto* Enemy=Weak.Get();Enemy && !Enemy->IsDefeated)
        {
            const auto State=Enemy->GetEnemyState();
            const TCHAR* Name=Enemy->EnemyKind==EWiraEnemyKind::MatRempit?TEXT("Mat Rempit"):
                Enemy->EnemyKind==EWiraEnemyKind::CableThief?TEXT("Cable Thief"):
                Enemy->EnemyKind==EWiraEnemyKind::Scavenger?TEXT("Scavenger"):
                Enemy->EnemyKind==EWiraEnemyKind::BossVIP?TEXT("Boss VIP"):TEXT("Suspect");
            FVector At;
            if(Enemy->EnemyKind==EWiraEnemyKind::Scavenger)
            {
                auto Signal=[&](FVector Center,const TCHAR* Label)
                {
                    if(FVector::Distance(Center,Eye)<ContactRange &&
                        !GetWorld()->LineTraceTestByChannel(Eye,Center,ECC_Visibility,Q))
                        Visible.Add({Enemy,Center,FVector(12),Label,TEXT("RECENT"),FLinearColor(.06,.8,1),EWiraScanKind::Technology});
                };
                if(Enemy->Trail(At) && FVector::Dist2D(At,Enemy->GetActorLocation())>100)Signal(At,TEXT("Movement trace"));
                if(Enemy->HasDevice(At))Signal(At,TEXT("Disruptor"));
            }
            const float Reach=Mode.CampaignStage()==3?FMath::Min(ContactRange,650.f+Mode.SystemsOnline()*220.f):ContactRange;
            Mark(Enemy,Enemy->GetActorLocation(),FVector(35,35,83),Reach,EWiraScanKind::Suspect,
                SuspectIdentified()?Name:TEXT("Unknown suspect"),
                Enemy->IsDowned()?TEXT("DOWNED"):State==EWiraEnemyState::Idle?TEXT("TRACKED"):TEXT("HOSTILE"));
        }
    if(Best!=Focus.Get() || !Best)
    {
        ResetFocus();
        Focus=Best;
        Delta=0;
    }
    if(!Best)return;
    FocusedSeconds+=Delta;
    if(Best->IsA<AWiraEnemyCharacter>() && !Identified && FocusedSeconds>=.24f)
    {
        Identified=true;
        PlayCue(TEXT("sfx_ui_navigate"),.9f);
        UE_LOG(LogTemp,Display,TEXT("DETECTIVE_IDENTIFIED stage=%d"),Mode.CampaignStage());
    }
    auto* File=Cast<AWiraFieldNode>(Best);
    if(!File || File->IsScanned() || !Mode.AllowsScan(File))return;
    if(!Heard.Contains(File->File.EvidenceID))
    {
        Heard.Add(File->File.EvidenceID);
        PlayCue(TEXT("sfx_ui_hover"),1.16f,.33f);
    }
    const float Old=Fraction;
    Fraction=FMath::Min(1.f,FocusedSeconds/FMath::Clamp(File->File.FocusSeconds,.25f,5.f));
    if(Old<.5f && Fraction>=.5f)PlayCue(TEXT("sfx_ui_click"),1.42f,.23f);
    if(Fraction<1 || !File->Discover())return;
    Fraction=0;
    UE_LOG(LogTemp,Display,TEXT("DETECTIVE_ANALYSED id=%s target=%s"),*File->File.EvidenceID.ToString(),*File->Destination());
    if(!File->RequiresInspection()){File->Verify();return;}
    PlayCue(File->File.ScanSound,1.35f);
    Mode.TrackFile(File);
    Mode.FieldProgress();
    Mode.ShowFeedback(FText::FromString(FString(TEXT("SCAN COMPLETE  /  "))+File->Label()+TEXT("\n")+File->File.Analysis),3.2f);
}

FString UWiraDetectiveComponent::CaseTitle() const
{
    const auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(Mode)
        for(auto Weak:Mode->CaseFiles())
            if(auto* File=Weak.Get();File && !File->File.CaseID.IsNone())return File->File.CaseID.ToString().ToUpper();
    return TEXT("CASE FILE");
}
FString UWiraDetectiveComponent::CaseSummary() const
{
    const auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(!Mode)return {};
    int32 Count=0,Read=0,Verified=0;
    for(auto Weak:Mode->CaseFiles())
        if(auto* File=Weak.Get()){++Count;Read+=File->IsScanned();Verified+=File->IsLogged();}
    return FString::Printf(TEXT("Read %d/%d   Verified %d/%d   %s"),Read,Count,Verified,Count,
        Mode->GetArrestedCount()?TEXT("Arrested"):SuspectIdentified()?TEXT("ID matched"):TEXT("ID pending"));
}
FString UWiraDetectiveComponent::FocusDetail() const
{
    const auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    auto* A=Focus.Get();
    if(!M)return {};
    if(auto* File=Cast<AWiraFieldNode>(A))
    {
        if(File->IsResolved() && File->IsLogged() && !File->File.Completion.IsEmpty())return File->File.Completion;
        if(File->IsLogged())return File->File.Report;
        return File->IsScanned()?File->File.Analysis:File->File.ShortDescription;
    }
    if(auto* Gate=Cast<AWiraPuzzleGateway>(A))
    {
        if(Gate->Station && Gate->Station->IsSolved())return Gate->ScanStatus();
        for(auto Weak:M->CaseFiles())
            if(auto* File=Weak.Get();File && File->Gateway==Gate && File->IsScanned())return File->File.Report;
        return TEXT("Secure puzzle room  /  ")+Gate->ScanStatus();
    }
    if(auto* Enemy=Cast<AWiraEnemyCharacter>(A))
    {
        if(!SuspectIdentified())return TEXT("Matching local case records...");
        if(Enemy->IsDowned())return TEXT("Suspect down. Approach to make the arrest.");
        if(Enemy->EnemyKind==EWiraEnemyKind::BossVIP)return Enemy->Shielded()?TEXT("Weak point: shield relay. Stun [1], then rifle [2]."):TEXT("Unshielded. Use authorized rifle [2].");
        if(Enemy->EnemyKind==EWiraEnemyKind::Scavenger)return TEXT("Short-lived trail. Move outside the marked ring.");
        if(!M->KnownSuspect().IsNone())return M->CampaignStage()==1?TEXT("Dispatch records link the rider to missing aid."):
            M->CampaignStage()==2?TEXT("Cut wire links this suspect to the blackout."):TEXT("Matched to a verified case record.");
        return TEXT("Identity confirmed. Check local records for links.");
    }
    if(auto* Terminal=Cast<AWiraExitTerminal>(A))return Terminal->IsUnlocked()?TEXT("Case ready for handover."):TEXT("Secure all Codex fragments and arrest the suspect.");
    if(A && A->IsA<AWiraEvidencePickup>())return TEXT("Puzzle solved. Recover the unlocked Codex.");
    if(M->AwaitingDeployment())return M->GetMissionObjective().ToString();
    if(M->CampaignStage()==0)return M->GetMissionObjective().ToString();
    if(M->SystemsOnline()>M->GetEvidenceCollected())return TEXT("Look for the unlocked Codex by a completed pad.");
    if(M->SystemsOnline()==3)return TEXT("Systems restored. Follow the mission objective.");
    return TEXT("Sweep for signals. [H] Request a bearing.");
}
FString UWiraDetectiveComponent::FocusAction() const
{
    auto* A=Focus.Get();
    if(auto* File=Cast<AWiraFieldNode>(A))
    {
        const auto Link=File->Destination();
        if(!File->IsScanned())return TEXT("Maintain focus to analyse");
        if(!File->IsLogged())return File->GetDistanceTo(GetOwner())>150.f?
            TEXT("Move closer to inspect  /  [E]"):TEXT("[E] Inspect and verify the record");
        if(!File->IsResolved() && !Link.IsEmpty())return TEXT("Follow ")+Link+TEXT("  /  Stand still on pad 1s");
        return File->IsResolved()?TEXT("System online"):TEXT("Evidence logged");
    }
    if(auto* Gate=Cast<AWiraPuzzleGateway>(A))
        return Gate->Station && !Gate->Station->IsSolved()?TEXT("Stand still 1s on pad   /   [Q] Return inside"):TEXT("Check the reward beside this pad");
    if(auto* Enemy=Cast<AWiraEnemyCharacter>(A))
        return Enemy->IsDowned()?TEXT("[E] Arrest at close range"):TEXT("Stay alert. The suspect can still move.");
    if(A && A->IsA<AWiraEvidencePickup>())return TEXT("[E] Recover Codex");
    if(A && A->IsA<AWiraExitTerminal>())return TEXT("[E] Access terminal");
    return TEXT("Hold focus on a fault to analyse it.");
}
