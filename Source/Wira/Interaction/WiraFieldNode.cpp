#include "Interaction/WiraFieldNode.h"
#include "Interaction/WiraFoundry.h"
#include "Components/BoxComponent.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Interaction/WiraPuzzleGateway.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Interaction/WiraPuzzleRoom.h"
#include "Interaction/WiraPuzzleVisuals.h"
#include "Game/WiraGameMode.h"
#include "AI/WiraEnemyCharacter.h"
#include "Game/WiraMedia.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"

AWiraFieldNode::AWiraFieldNode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    PrimaryActorTick.TickInterval=1.f/30.f;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Stand")));
    Palette=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Rooms06/M_WiraPalette.M_WiraPalette"));
    auto Part=[this](const TCHAR* Name,FVector At,FVector Size)
    {
        auto* C=CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
        C->SetupAttachment(RootComponent);
        C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        C->SetRelativeLocation(At);
        C->SetRelativeScale3D(Size*.01);
        C->SetCanEverAffectNavigation(false);
        C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        C->SetCollisionResponseToAllChannels(ECR_Ignore);
        C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        C->SetGenerateOverlapEvents(false);
        C->SetCastShadow(false);
        return C;
    };
    Part(TEXT("Frame"),{-4,0,-33},{10,16,116});
    Part(TEXT("Base"),{-4,0,-87},{27,40,8});
    Display=Part(TEXT("Display"),{0,0,6},{13,66,46});
    Strip=Part(TEXT("SignalStrip"),{0,0,31},{14,66,3});
    Caption=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Caption"));
    Caption->SetupAttachment(RootComponent);
    Caption->SetRelativeLocation({7,0,6});
    WiraPuzzleVisuals::Text(Caption,5.8f);
    Signal=CreateDefaultSubobject<UPointLightComponent>(TEXT("LocalIndicator"));
    Signal->SetupAttachment(RootComponent);
    Signal->SetRelativeLocation({31,0,40});
    Signal->SetCastShadows(false);
    Signal->SetIntensityUnits(ELightUnits::Candelas);
    Signal->SetAttenuationRadius(610);
    Signal->SetMobility(EComponentMobility::Movable);
}
void AWiraFieldNode::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if(!File.Title.IsEmpty()) Refresh(Online,Secure);
}
void AWiraFieldNode::BeginPlay()
{
    Super::BeginPlay();
    if(!File.EvidenceID.IsNone()) Configure(File,false);
}
void AWiraFieldNode::Configure(const FWiraCaseFile& Data,bool Training)
{
    File=Data;
    TrainingNode=Training;
    if(!Body && (File.Device!=EWiraDevice::Legacy || File.DeviceMesh))
    {
        if(!File.MountReference.IsNone())FitMount();
        else FitDevice();
    }
    if(!TrainingNode)Signal->SetRelativeLocation({55,0,65});
    if(auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>())M->RegisterFile(this);
    Refresh(IsResolved(),false);
}
void AWiraFieldNode::FitMount()
{
    // Coordinates are local centimetres. The scan bounds cover the fault, never the full feeder run.
    struct FMount
    {
        const TCHAR *Static,*Action,*Damaged,*Recovered;
        FVector Screen,Half;
    };
    static const FMount Parts[]={
        {nullptr,nullptr,TEXT("FAULT"),TEXT("ONLINE"),{13,0,0},{12,30,22}},
        {TEXT("PoliceSeal"),nullptr,TEXT("BROKEN SEAL"),TEXT("SEAL LOGGED"),{13,0,4},{16,35,21}},
        {TEXT("SealRadio"),nullptr,TEXT("NO SIGNAL"),TEXT("LINK ONLINE"),{13,0,4},{16,35,21}},
        {TEXT("StockSeal"),TEXT("LatchBar"),TEXT("STOCK LOCKED"),TEXT("STOCK OPEN"),{13,0,13},{16,34,22}},
        {TEXT("LampRelay"),TEXT("FuseLink"),TEXT("FUSE OPEN"),TEXT("STREET ON"),{13,0,34},{18,35,32}},
        {TEXT("WatchBracket"),TEXT("WatchEye"),TEXT("FILE LOCKED"),TEXT("FILE OPEN"),{13,0,4},{14,32,24}},
        {TEXT("SampleDuct"),TEXT("Impeller"),TEXT("PUMP OFFLINE"),TEXT("AIR NORMAL"),{13,0,-43},{19,36,36}},
        {TEXT("WestFeeder"),TEXT("LineCoupler"),TEXT("GRID OFFLINE"),TEXT("GRID ONLINE"),{13,-107,23},{13,46,15}},
        {TEXT("DockHasp"),TEXT("LatchBar"),TEXT("DOCK LOCKED"),TEXT("LOG ONLINE"),{13,0,30},{18,44,21}}
    };
    const auto& Part=Parts[int32(File.Device)];
    auto* Static=File.DeviceMesh?File.DeviceMesh.Get():(Part.Static?WiraFoundry::Mesh(Part.Static):nullptr);
    if(!Static)return;
    Body=WiraFoundry::Attach(this,RootComponent,Static,FVector::ZeroVector);
    const bool Custom=File.Device==EWiraDevice::Legacy;
    if(!Custom)
    {
        File.ScanOffset=FVector(5,0,0);
        File.ScanExtent=Part.Half;
        File.DisplayOffset=Part.Screen;
    }
    if(File.OfflineLabel.IsEmpty())File.OfflineLabel=Part.Damaged;
    if(File.OnlineLabel.IsEmpty())File.OnlineLabel=Part.Recovered;
    for(auto* Key:{TEXT("Frame"),TEXT("Base")})
        if(auto* Legacy=Cast<UStaticMeshComponent>(GetDefaultSubobjectByName(Key)))
        { Legacy->SetVisibility(false);Legacy->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
    auto* Face=NewObject<UBoxComponent>(this);
    AddInstanceComponent(Face);
    Face->SetupAttachment(Body);
    Face->SetRelativeLocation(File.ScanOffset);
    Face->SetBoxExtent(File.ScanExtent);
    Face->SetCanEverAffectNavigation(false);
    Face->SetGenerateOverlapEvents(false);
    Face->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Face->SetCollisionResponseToAllChannels(ECR_Ignore);
    Face->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    // Existing wall/container collision still carries the load. No volume spans the cables.
    if(!Custom && File.Device!=EWiraDevice::Cable)Face->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Face->RegisterComponent();
    const FVector At=File.DisplayOffset;
    Display->SetRelativeLocation(At);
    Display->SetRelativeScale3D({.013,.5,.135});
    Caption->SetRelativeLocation(At+FVector(1,0,0));
    Strip->SetRelativeLocation(At+FVector(.9,0,6.4));
    Strip->SetRelativeScale3D({.012,.50,.013});
    UStaticMesh* Cube=Display->GetStaticMesh();
    Meter=WiraFoundry::Attach(this,Body,Cube,At+FVector(.9,0,-6.3));
    if(Part.Action || File.MovingMesh)
        Moving=WiraFoundry::Attach(this,Body,File.MovingMesh?File.MovingMesh.Get():WiraFoundry::Mesh(Part.Action),FVector::ZeroVector);
    if(File.Device==EWiraDevice::Air)
    {
        WiraFoundry::Attach(this,Body,WiraFoundry::Mesh(TEXT("GaugeBezel")),FVector::ZeroVector);
        Dial=WiraFoundry::Attach(this,Body,Cube,FVector(28,0,48),FRotator::ZeroRotator,FVector(.018,.017,.106));
        WiraPuzzleVisuals::Skin(Dial,Palette,FLinearColor(.45,.007,.002));
    }
    Pose(0);
    UE_LOG(LogTemp,Display,TEXT("KIT_MOUNT id=%s model=%s attached=%s origin=%s yaw=%.1f focus=%s"),
        *File.EvidenceID.ToString(),*Static->GetName(),*File.MountReference.ToString(),*GetActorLocation().ToString(),
        GetActorRotation().Yaw,*ScanPoint().ToString());
}
void AWiraFieldNode::PoseMount(float T)
{
    Meter->SetRelativeScale3D(FVector(.016,.045+.43*T,.01));
    Meter->SetRelativeLocation(File.DisplayOffset+FVector(1,-21.5+21.5*T,-6.3));
    if(!Moving)return;
    switch(File.Device)
    {
    case EWiraDevice::Cable:
        Moving->SetVisibility(Online);
        Moving->SetRelativeLocation({1,0,0});
        Moving->SetRelativeScale3D(FVector(1,.03+.97*T,1));
        Moving->SetRelativeRotation(FRotator(0,0,80*(1-T)));
        break;
    case EWiraDevice::Air:
        Moving->SetRelativeLocation({17,0,0});
        Moving->SetRelativeRotation(FRotator(0,0,FMath::Fmod(AnimationTime*215.f,360.f)));
        Dial->SetRelativeRotation(FRotator(0,0,-60+68*T));
        Dial->SetRelativeLocation(FVector(28,0,48)+Dial->GetRelativeRotation().RotateVector(FVector(0,0,5)));
        break;
    case EWiraDevice::Grid:
        Moving->SetRelativeLocation({18,0,0});Moving->SetRelativeRotation(FRotator(0,0,55*(1-T)));break;
    case EWiraDevice::Dispatch:
        Moving->SetRelativeLocation({26,0,85});Moving->SetRelativeRotation(FRotator(-49+36*T,-31*T,0));break;
    case EWiraDevice::Aid:
        Moving->SetRelativeScale3D(FVector(.78,.63,.73));Moving->SetRelativeLocation({19,-31*T,-8});break;
    case EWiraDevice::Cargo:
        Moving->SetRelativeLocation({12,-64*T,0});break;
    default:
        FTransform PoseTransform;
        PoseTransform.Blend(File.DamagedPose,File.RestoredPose,T);
        Moving->SetRelativeTransform(PoseTransform);
        break;
    }
}
bool AWiraFieldNode::MechanicalState(bool Repaired) const
{
    if(!Body || Online!=Repaired || (Repaired && AnimationTime<.95f))return false;
    if(!Moving)return File.Device==EWiraDevice::Patrol || File.Device==EWiraDevice::Uplink || File.Device==EWiraDevice::Legacy;
    const auto Pos=Moving->GetRelativeLocation();
    switch(File.Device)
    {
    case EWiraDevice::Cable:return Moving->IsVisible()==Repaired && (!Repaired || Moving->GetRelativeScale3D().Y>.99);
    case EWiraDevice::Air:return Dial && (Dial->GetRelativeRotation().Roll>0)==Repaired && (AnimationTime>0)==Repaired;
    case EWiraDevice::Grid:return (FMath::Abs(Moving->GetRelativeRotation().Roll)<1)==Repaired;
    case EWiraDevice::Dispatch:return (Moving->GetRelativeRotation().Pitch>-20)==Repaired;
    case EWiraDevice::Aid:case EWiraDevice::Cargo:return (Pos.Y<-30)==Repaired;
    default:return true;
    }
}
void AWiraFieldNode::FitDevice()
{
    struct FBuild {const TCHAR *Mesh,*Off,*On,*Part;};
    static const FBuild Kit[]={
        {nullptr,TEXT("OFFLINE"),TEXT("RESTORED"),nullptr},
        {TEXT("PatrolReader"),TEXT("SEAL BROKEN"),TEXT("SEAL LOGGED"),nullptr},
        {TEXT("PoliceUplink"),TEXT("NO LINK"),TEXT("LINK VERIFIED"),nullptr},
        {TEXT("AidSupply"),TEXT("LOCKED"),TEXT("UNLOCKED"),TEXT("AidShutter")},
        {TEXT("GridFault"),TEXT("FUSE OPEN"),TEXT("POWER ONLINE"),TEXT("FuseLink")},
        {TEXT("DispatchDesk"),TEXT("ACCESS RESTRICTED"),TEXT("RECORDS RECOVERED"),nullptr},
        {TEXT("AirMonitor"),TEXT("SAMPLING OFFLINE"),TEXT("SAMPLING ACTIVE"),TEXT("Impeller")},
        {TEXT("CableJunction"),TEXT("SIGNAL LOST"),TEXT("SIGNAL RESTORED"),TEXT("Bypass")},
        {TEXT("CargoControl"),TEXT("ROUTE LOCKED"),TEXT("CARGO ROUTE RESTORED"),nullptr}
    };
    const auto& K=Kit[int32(File.Device)];
    auto* Mesh=File.DeviceMesh?File.DeviceMesh.Get():(K.Mesh?WiraFoundry::Mesh(K.Mesh):nullptr);
    if(!Mesh)return;
    if(File.OfflineLabel.IsEmpty())File.OfflineLabel=K.Off;
    if(File.OnlineLabel.IsEmpty())File.OnlineLabel=K.On;
    FHitResult Ground;
    const FVector P=GetActorLocation();
    const bool Hit=GetWorld()->LineTraceSingleByChannel(Ground,P+FVector(0,0,10),P-FVector(0,0,170),
        ECC_Pawn,FCollisionQueryParams(SCENE_QUERY_STAT(DeviceFoot),false,this)) && Ground.ImpactNormal.Z>.7;
    const double Floor=Hit?Ground.ImpactPoint.Z-P.Z:-90.;
    const auto Bounds=Mesh->GetBoundingBox();
    const double Lift=Floor-Bounds.Min.Z;
    auto* Root=GetRootComponent();
    Body=WiraFoundry::Attach(this,Root,Mesh,FVector(0,0,Lift));
    for(auto* Key:{TEXT("Frame"),TEXT("Base")})
        if(auto* Legacy=Cast<UStaticMeshComponent>(GetDefaultSubobjectByName(Key)))
        { Legacy->SetVisibility(false);Legacy->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
    // A simple fitted body for Pawn sweeps and a separate, precise visibility
    // target for the working face. Never let the moving parts change collision.
    auto* Core=NewObject<UBoxComponent>(this);
    AddInstanceComponent(Core);
    Core->SetupAttachment(Body);
    Core->SetRelativeLocation(FVector(-5,0,-30));
    Core->SetBoxExtent(FVector(17,FMath::Clamp(Bounds.GetExtent().Y-6.,16.,35.),57));
    Core->SetCanEverAffectNavigation(false);
    Core->SetGenerateOverlapEvents(false);
    Core->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Core->SetCollisionResponseToAllChannels(ECR_Ignore);
    Core->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Core->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Core->RegisterComponent();
    UStaticMesh* Cube=Display->GetStaticMesh();
    const double Width=File.Device==EWiraDevice::Aid?57:File.Device==EWiraDevice::Uplink?59:62;
    Display->SetRelativeLocation({14.7,0,11+Lift});
    Display->SetRelativeScale3D({.013,Width*.01,.208});
    Caption->SetRelativeLocation({15.65,0,11+Lift});
    Strip->SetRelativeLocation({15.5,0,22+Lift});
    Strip->SetRelativeScale3D({.015,Width*.01,.018});
    Meter=WiraFoundry::Attach(this,Body,Cube,FVector(15.6,0,.9));
    if(K.Part)Moving=WiraFoundry::Attach(this,Body,WiraFoundry::Mesh(K.Part),FVector::ZeroVector);
    if(File.Device==EWiraDevice::Air)
    {
        Dial=WiraFoundry::Attach(this,Body,Cube,FVector(4,0,37),FRotator::ZeroRotator,FVector(.01,.016,.112));
        WiraPuzzleVisuals::Skin(Dial,Palette,FLinearColor(.4,.006,.002));
    }
    Pose(0);
    UE_LOG(LogTemp,Display,TEXT("KIT_DEVICE %s %s model=%s origin=%s ground=%.1f hit=%d"),
        *GetName(),*File.EvidenceID.ToString(),*Mesh->GetName(),*P.ToString(),P.Z+Floor,int(Hit));
}
void AWiraFieldNode::Pose(float T)
{
    if(!Meter)return;
    if(!File.MountReference.IsNone()){PoseMount(T);return;}
    Meter->SetRelativeScale3D(FVector(.018,Online?.09+.48*T:.065,.014));
    Meter->SetRelativeLocation(FVector(15.6,Online?-24+24*T:-25,.9));
    switch(File.Device)
    {
    case EWiraDevice::Aid: Moving->SetRelativeLocation({22,0,-46-25*T});break;
    case EWiraDevice::Grid:
        Moving->SetRelativeLocation({16,0,-38}); Moving->SetRelativeRotation(FRotator(0,0,56*(1-T)));break;
    case EWiraDevice::Air:
        Moving->SetRelativeLocation({17,0,-39});
        Moving->SetRelativeRotation(FRotator(0,0,AnimationTime*215));
        Dial->SetRelativeRotation(FRotator(0,0,-68+112*T));
        Dial->SetRelativeLocation(FVector(4,0,37)+Dial->GetRelativeRotation().RotateVector(FVector(0,0,4)));
        break;
    case EWiraDevice::Cable: Moving->SetRelativeLocation({17,0,-15-25*T});break;
    default:break;
    }
}
void AWiraFieldNode::Tick(float Delta)
{
    Super::Tick(Delta);
    if(!Online || !Body){SetActorTickEnabled(false);return;}
    AnimationTime+=Delta;
    Pose(FMath::SmoothStep(0.f,1.f,AnimationTime/.95f));
    if(AnimationTime>=1.f && File.Device!=EWiraDevice::Air)SetActorTickEnabled(false);
}
bool AWiraFieldNode::IsResolved() const
{
    if(TrainingNode && !Gateway)return Logged;
    return Online || (IsValid(Gateway) && IsValid(Gateway->Station) && Gateway->Station->IsSolved());
}
FString AWiraFieldNode::Destination() const
{
    return IsValid(Gateway) && IsValid(Gateway->Room)?Gateway->GetVisitTitle().ToString():FString();
}
void AWiraFieldNode::Refresh(bool Power,bool Secured)
{
    const bool WasOnline=Online;
    Online=TrainingNode && !Gateway?Logged:Power;
    Secure=Secured;
    const bool Focus=Scanned && !Logged;
    const FColor Lamp=Online?FColor(22,255,177):FColor(255,64,49);
    Signal->SetLightColor(FLinearColor::FromSRGBColor(Lamp));
    Signal->SetIntensity(TrainingNode?5.f:Online?135.f:85.f);
    if(Body)
    {
        const FColor Accent=Online?Lamp:Logged?FColor(255,177,54):Focus?FColor(79,228,253):Lamp;
        WiraPuzzleVisuals::Skin(Display,Palette,FLinearColor(.004,.012,.021));
        WiraPuzzleVisuals::Skin(Strip,Palette,FLinearColor::FromSRGBColor(Accent)*2.4f);
        WiraPuzzleVisuals::Skin(Meter,Palette,FLinearColor::FromSRGBColor(Lamp)*1.8f);
        Caption->SetTextRenderColor(Accent);
        const FString State=Online?File.OnlineLabel:File.OfflineLabel;
        const TCHAR* Sub=Focus?TEXT("[E] INSPECT"):Logged?(Online?TEXT("LOGGED"):TEXT("VERIFIED")):
            Online?TEXT("ARCHIVE"):TEXT("UNREAD");
        if(!File.MountReference.IsNone())
        {
            Caption->SetWorldSize(4.4f);
            Caption->SetText(FText::FromString(State));
        }
        else
        {
        Caption->SetWorldSize(FMath::Min(4.6f,80.f/FMath::Max(16,State.Len())));
        Caption->SetText(FText::FromString(File.Title+TEXT("\n")+State+TEXT("\n")+Sub));
        }
        if(WasOnline!=Online)
        {
            AnimationTime=0;
            Pose(0);
            SetActorTickEnabled(Online);
            if(Online && !TrainingNode)
                if(auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>())
                    if(auto* Scan=M->Detective())Scan->PlayCue(File.Device==EWiraDevice::Aid?
                        TEXT("sfx_handcuff_click"):TEXT("sfx_ui_navigate"),.78f,.4f);
        }
        return;
    }
    WiraPuzzleVisuals::Skin(Display,Palette,Focus?FLinearColor(.006,.052,.105):FLinearColor(.005,.012,.026));
    WiraPuzzleVisuals::Skin(Strip,Palette,Focus?FLinearColor(.04,1.4,2.1):FLinearColor::FromSRGBColor(Lamp)*3);
    Caption->SetTextRenderColor(Focus?FColor::Cyan:Lamp);
    const TCHAR* Status=TrainingNode?(Logged?TEXT("VERIFIED"):TEXT("PENDING")):(Online?TEXT("ONLINE"):TEXT("OFFLINE"));
    Caption->SetText(FText::FromString(FString::Printf(TEXT("%s\n%s  /  %s\n%s%s"),*File.Title,*File.ObjectiveID.ToString(),Status,
        Logged?TEXT("LOGGED"):Focus?TEXT("[E] INSPECT"):IsResolved()?TEXT("RESTORED"):TEXT("UNREAD"),Secure?TEXT("  SECURED"):TEXT(""))));
}
bool AWiraFieldNode::MatchesPower(bool Power) const
{
    return Online==Power && Signal->IsVisible() && Signal->Intensity>0 &&
        ((Signal->LightColor.G>Signal->LightColor.R)==Power);
}
bool AWiraFieldNode::Discover()
{
    if(Scanned || File.EvidenceID.IsNone())return false;
    Scanned=true;
    Refresh(Online,Secure);
    return true;
}
bool AWiraFieldNode::Verify()
{
    auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(Logged || !Scanned || !M || !M->IsGameplayActive() || M->IsPuzzleVisitActive() || !M->AllowsScan(this))return false;
    Logged=true;
    VerifiedAt=GetWorld()->GetTimeSeconds();
    Refresh(Online,Secure);
    M->TrackFile(this);
    M->FieldProgress();
    const FString Next=IsResolved() && !TrainingNode?File.Completion:File.Report;
    if(Gateway && File.bRequiresVerification)Gateway->RefreshAccess();
    else M->ShowFeedback(FText::FromString(FString(TEXT("VERIFIED  /  "))+File.Title+TEXT("\n")+Next),4.5f);
    if(auto* Scan=M->Detective())Scan->PlayCue(File.ScanSound,1.14f);
    UE_LOG(LogTemp,Display,TEXT("CITY_LOG stage=%d node=%s id=%s"),M->CampaignStage(),*File.Title,*File.EvidenceID.ToString());
    return true;
}
FText AWiraFieldNode::GetInteractionPrompt_Implementation() const
{
    if(File.Device==EWiraDevice::Cable && IsResolved())
        if(auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();M && M->CampaignStage()==2 && !M->GetArrestedCount())
            return FText::FromString(TEXT("Ground suspect's circuit"));
    if(!Scanned || !RequiresInspection() || Logged)return FText::GetEmpty();
    return FText::FromString((Logged?FString(TEXT("Review ")):FString(TEXT("Inspect ")))+File.Title);
}
void AWiraFieldNode::Interact_Implementation(AActor* Interactor)
{
    auto* M=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(!M || !M->IsGameplayActive() || M->IsPuzzleVisitActive() || !Interactor ||
        Interactor!=UGameplayStatics::GetPlayerPawn(this,0) || GetDistanceTo(Interactor)>190.f)return;
    if(M->CampaignStage()==2 && File.Device==EWiraDevice::Cable && IsResolved() && !M->GetArrestedCount())
    {
        for(auto W:M->Suspects())
            if(auto* E=W.Get();E && E->EnemyKind==EWiraEnemyKind::CableThief)
                M->ShowFeedback(FText::FromString(E->Disrupt()?TEXT("Breaker tripped  /  3s opening"):TEXT("Breaker cooling down")),1.5f);
        return;
    }
    if(Logged || !RequiresInspection())return;
    if(!Verify())
        M->ShowFeedback(TrainingNode?M->GetMissionObjective():FText::FromString(M->Investigating()?
            TEXT("Hold your aim on the screen to analyse it."):TEXT("[R] Detective Mode  /  Focus on the screen.")));
}
