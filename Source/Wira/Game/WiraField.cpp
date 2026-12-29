#include "Game/WiraGameMode.h"
#include "Game/WiraPlacement.h"
#include "Game/WiraMedia.h"
#include "Characters/WiraCharacter.h"
#include "Interaction/WiraDetectiveComponent.h"
#include "Interaction/WiraFieldNode.h"
#include "Interaction/WiraPuzzleGateway.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Engine/Light.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/LocalLightComponent.h"
#include "EngineUtils.h"
#include "TimerManager.h"

namespace
{
    struct FPanelSpec
    {
        FVector At;
        float Yaw;
        const TCHAR *ID,*Title,*Line,*Clue,*Analysis,*Report,*Completion;
    };
    const FPanelSpec Training[]={
        {{1475,-23,191},90,TEXT("Training.Patrol"),TEXT("Patrol log"),TEXT("LOG"),TEXT("Patrol record  /  broken seal"),
         TEXT("The seal no longer matches the patrol log."),TEXT("Check the seal against the Uplink nearby."),TEXT("Seal reference logged.")},
        {{1055,-23,191},90,TEXT("Training.Uplink"),TEXT("Uplink"),TEXT("LINK"),TEXT("Police network  /  seal reader"),
         TEXT("The original seal is on this uplink."),TEXT("Seal matched. Approach the suspect."),TEXT("Training seal verified.")}};
    const FPanelSpec Slums[]={
        {{-347,1652,132},20,TEXT("Aid.Receipt"),TEXT("Aid receipt"),TEXT("AID"),TEXT("Public aid  /  receipt"),
         TEXT("The aid ledger lists a missing delivery."),TEXT("Code Lock / Read three signs to open the ledger."),TEXT("Aid ledger recovered. Check dispatch.")},
        {{-287,1325,162},0,TEXT("Aid.Fault"),TEXT("Grid fault"),TEXT("STREET"),TEXT("Street lighting  /  relay"),
         TEXT("Power failed along the delivery route."),TEXT("Circuit / Connect IN to OUT to relight the lane."),TEXT("Delivery lane lighting restored.")},
        {{-286,737,155},0,TEXT("Aid.Dispatch"),TEXT("Dispatch log"),TEXT("FILE"),TEXT("Dispatch  /  shipment records"),
         TEXT("A rider diverted the aid shipment."),TEXT("Records / Trace the rider by sorting dispatch times."),TEXT("Records link Mat Rempit to the diversion.")}};
    const FPanelSpec Yard[]={
        // West container surfaces sampled in PIE. Keep the navigation turn at (-1064,1691) clear.
        {{-1475,1340,143},0,TEXT("Haze.Air"),TEXT("Air monitor"),TEXT("PUMP"),TEXT("Haze monitor  /  sampling line"),
         TEXT("Haze readings stopped during waste dumping."),TEXT("Pressure / Balance the valves to restart sampling."),TEXT("Pressure stable. Haze monitor online.")},
        {{-1912,2620,148},0,TEXT("Haze.Cable"),TEXT("Power cable"),TEXT("GRID"),TEXT("Monitoring grid  /  damaged link"),
         TEXT("A stolen cable cut the monitoring link."),TEXT("Timing / Sync the channels to reconnect the grid."),TEXT("Monitoring grid synchronized.")},
        {{-713,3302,136},-90,TEXT("Haze.Cargo"),TEXT("Cargo log"),TEXT("DOCK"),TEXT("Dock  /  waste manifest"),
         TEXT("A waste shipment is missing from the log."),TEXT("Crane / Deliver the cargo to recover the manifest."),TEXT("Waste manifest recovered at the dock.")}};
    const FPanelSpec Tower[]={
        {{-719,-1124,1824},0,TEXT("Tower.Entry"),TEXT("Access bypass"),TEXT("ENTRY"),TEXT("Security gate  /  unsigned visitor"),
         TEXT("A forged pass opened both property scanners."),TEXT("Firewall / Restore all nodes to reject the forged pass."),TEXT("Firewall online. The stolen pass is revoked.")},
        {{-219,1169,1930},-90,TEXT("Tower.Core"),TEXT("Lost sequence"),TEXT("CORE"),TEXT("Core relay  /  sequence lost"),
         TEXT("The intruder erased the last authentication cycle."),TEXT("Memory / Watch the core pulse, then repeat its order."),TEXT("Core authenticated. A Scavenger trace survives.")},
        {{-393,3629,2569},-90,TEXT("Tower.Archive"),TEXT("Altered records"),TEXT("ARCHIVE"),TEXT("Legal archive  /  signature mismatch"),
         TEXT("Forged signatures concealed unauthorized changes."),TEXT("Integrity / Verify only records matching every rule."),TEXT("Original court records restored. Audit trail secured.")}
    };
    struct FSite { const TCHAR *Support,*Fault; };
    const FSite Sites[]={
        {TEXT("Wira_Facade_060"),TEXT("Patrol seal broken")},
        {TEXT("Wira_Facade_060"),TEXT("Police link offline")},
        {TEXT("cart + boxes_2"),TEXT("Aid inventory locked")},
        {TEXT("defaultMaterial2 + LampPost6 + LampPost5"),TEXT("Street fuse disconnected")},
        {TEXT("defaultMaterial3"),TEXT("Dispatch video inaccessible")},
        {TEXT("Cylinder_028_Material_003_11 + Cylinder_025_Material_002_3"),TEXT("Air sample out of range")},
        {TEXT("Cylinder_028_Material_003_12 + _13 + spotlight"),TEXT("Severed / sabotage confirmed")},
        {TEXT("Cylinder_028_Material_003_9"),TEXT("Waste manifest locked")}
    };
    struct FBank {int32 Index; FVector Pivot;};
    // Actor pivots from the live map survey. PIE and World Partition rename actors.
    const FBank StreetLights[]={{0,{290,1640,500}},{1,{-130,2170,500}},{1,{-110,1550,500}},
        {2,{730,820,280}},{2,{-110,1020,500}}};
    const FBank YardLights[]={{0,{-820,782,933}},{0,{79,1906,388}},{0,{161,1933,388}},{0,{87,1877,388}},
        {1,{-1969,3659,688}},{1,{-2037,3606,688}},{1,{-1986,3684,688}},
        {2,{-954,3489,737}},{2,{-937,3464,744}},{2,{13,4298,933}}};
}
AWiraFieldNode* AWiraGameMode::FieldNode(int32 I) const
{
    return Devices.IsValidIndex(I)?Devices[I].Get():nullptr;
}
void AWiraGameMode::SetupField()
{
    if(Stage<0 || Stage>3)return;
    // Keep the authored mission indices stable even when extra optional files stream in.
    auto Placed=MoveTemp(Devices);
    const auto* Specs=Stage==0?Training:Stage==1?Slums:Stage==2?Yard:Tower;
    for(int32 I=0;I<(Stage==0?2:3);++I)
    {
        const auto& D=Specs[I];
        auto* Panel=GetWorld()->SpawnActor<AWiraFieldNode>(D.At,FRotator(0,D.Yaw,0));
        if(!Panel){Devices.AddDefaulted();continue;}
        FWiraCaseFile File;
        const EWiraDevice DevicesByStage[][3]={{EWiraDevice::Patrol,EWiraDevice::Uplink,EWiraDevice::Legacy},
            {EWiraDevice::Aid,EWiraDevice::Grid,EWiraDevice::Dispatch},
            {EWiraDevice::Air,EWiraDevice::Cable,EWiraDevice::Cargo},
            {EWiraDevice::Dispatch,EWiraDevice::Grid,EWiraDevice::Uplink}};
        File.Device=DevicesByStage[Stage][I];
        File.EvidenceID=D.ID;
        File.CaseID=Stage==0?TEXT("Training"):Stage==1?TEXT("Public aid"):Stage==2?TEXT("Industrial haze"):TEXT("Core Tower");
        File.Title=D.Title;
        File.ObjectiveID=D.Line;
        File.ShortDescription=D.Clue;
        File.Analysis=D.Analysis;
        File.Report=D.Report;
        File.Completion=D.Completion;
        File.bRequired=true;
        const auto& Site=Sites[int32(File.Device)-1];
        File.MountReference=Site.Support;
        File.Fault=Site.Fault;
        if(Stage==3)
        {
            const TCHAR* Mounts[]={TEXT("Cube_039_Property_Scanner_001_1"),TEXT("datacorebig"),TEXT("Object_2_4")};
            const TCHAR* Faults[]={TEXT("Pass forged"),TEXT("Memory reset"),TEXT("Bad signature")};
            const TCHAR* Restored[]={TEXT("GATE SECURE"),TEXT("CORE ONLINE"),TEXT("AUDIT VALID")};
            File.MountReference=Mounts[I];File.Fault=File.OfflineLabel=Faults[I];File.OnlineLabel=Restored[I];
            if(I>0)File.SuspectID=TEXT("Scavenger");
        }
        File.bInspect=Stage==0 && I==0;
        File.bRequiresVerification=!File.bInspect;
        File.Category=I==1?EWiraScanKind::Technology:EWiraScanKind::Evidence;
        if(Stage==1 && I==2)File.SuspectID=TEXT("Mat Rempit");
        if(Stage==2 && I==1)File.SuspectID=TEXT("Cable Thief");
        if(File.bRequiresVerification)
        {
            File.EnvironmentGroup=D.Line;
            File.PuzzleIndex=Stage==0?int32(EWiraPuzzleKind::Circuit):3*(Stage-1)+I;
            for(TActorIterator<AWiraPuzzleGateway> It(GetWorld());It;++It)
                if(IsValid(It->Station) && int32(It->Station->PuzzleKind)==File.PuzzleIndex)
                {Panel->Gateway=*It;It->bEvidenceRequired=true;break;}
        }
        Panel->Configure(File,Stage==0);
        if(Stage>=2)
        {
            // Three shadowless work lights cover the approach, west aisle and crane crossing.
            const FVector Work[]={{-870,1190,335},{-1560,2120,365},{-450,3170,395}};
            auto* Light=NewObject<UPointLightComponent>(Panel);
            Panel->AddInstanceComponent(Light);
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetCastShadows(false);
            Light->SetIntensityUnits(ELightUnits::Candelas);
            Light->SetAttenuationRadius(890);
            Light->SetWorldLocation(Stage==3?D.At+Panel->GetActorForwardVector()*165+FVector(0,0,85):Work[I]);
            Light->RegisterComponent();
            WorkLights.Add(Light);
        }
        WiraPlacement::Apply(Panel,Stage>=2?WorkLights.Last().Get():nullptr,Stage,I);
        UE_LOG(LogTemp,Display,TEXT("CITY_NODE stage=%d %s %s %s yaw=%.0f"),Stage,*Panel->GetName(),D.Title,*Panel->GetActorLocation().ToString(),Panel->GetActorRotation().Yaw);
    }
    for(auto Weak:Placed)RegisterFile(Weak.Get());
    if(Stage>0)
    {
        // Rebuild from the stations, including any restored before mission startup.
        for(TActorIterator<AWiraPuzzleGateway> It(GetWorld());It;++It)RegisterSolution(It->Station);
        ApplyBanks();
        ShowFeedback(FText::FromString(Stage==1?
            TEXT("MISSING AID   /   [R] Detective Mode\nFocus on a fault to unlock its repair pad."):
            Stage==3?TEXT("LEVEL 3   /   CORE TOWER\n[R] Trace the breach at the entry scanners.") :
            TEXT("BLACKOUT   /   [R] Detective Mode\nTrace a fault. Hold focus to unlock its pad.")),7);
    }
    FieldProgress();
}
const AWiraFieldNode* AWiraGameMode::GateFile(const AWiraPuzzleGateway* Gate) const
{
    if(!IsValid(Gate))return nullptr;
    for(auto Weak:Devices)
        if(auto* Node=Weak.Get();Node && Node->Gateway==Gate && Node->File.bRequiresVerification)return Node;
    return nullptr;
}
bool AWiraGameMode::HasClearance(const AWiraPuzzleGateway* Gate) const
{
    if(!IsValid(Gate) || !IsValid(Gate->Station) || Gate->GetWorld()!=GetWorld() ||
       Gate->Station->SessionGateway!=Gate)return false;
    const auto* Node=GateFile(Gate);
    // Production investigation maps always fail closed, including missing or legacy links.
    if(!Node)return Stage!=1 && Stage!=2 && Stage!=3 && !Gate->bEvidenceRequired;
    return Node->IsLogged() && !Node->File.EvidenceID.IsNone() &&
        Node->File.PuzzleIndex==int32(Gate->Station->PuzzleKind);
}
int32 AWiraGameMode::SystemsOnline() const {return SolvedSystems.Num();}
FString AWiraGameMode::SystemLine() const
{
    if(Stage==1)return FString::Printf(TEXT("SLUMS   /   %d of 3 online   /   %s"),SystemsOnline(),GetArrestedCount()?TEXT("Secured"):TEXT("Open case"));
    if(Stage==3)return FString::Printf(TEXT("CORE TOWER   /   %d of 3 online"),SystemsOnline());
    if(Stage!=2)return {};
    const TCHAR* State[]={TEXT("Blackout"),TEXT("Emergency"),TEXT("Partial"),TEXT("Full")};
    return FString::Printf(TEXT("INDUSTRIAL POWER  %d%%   /   %s"),(SystemsOnline()*100+1)/3,State[SystemsOnline()]);
}
bool AWiraGameMode::ApplyBanks()
{
    if(Stage!=1 && Stage!=2 && Stage!=3)return false;
    const auto* Banks=Stage==1?StreetLights:YardLights;
    const int32 Expected=Stage==3?0:Stage==1?UE_ARRAY_COUNT(StreetLights):UE_ARRAY_COUNT(YardLights);
    int32 Found=0,On=0;
    bool Valid=true;
    for(TActorIterator<ALight> It(GetWorld());It;++It)
    {
        auto* Light=It->GetLightComponent();
        if(!Light || Light->Mobility==EComponentMobility::Static)continue;
        // Main and Tower have many stationary fixtures with 164 m radii in narrow streets.
        // Cull only distant lights. Keep their authored casts, intensity and bank state.
        if((Stage==1 || Stage==3) && Light->Mobility==EComponentMobility::Stationary && Light->MaxDrawDistance==0 &&
            !FParse::Param(FCommandLine::Get(),TEXT("WiraFullLightRange")))
        {
            if(const auto* Local=Cast<ULocalLightComponent>(Light))
            {
                const float Limit=Local->AttenuationRadius>2500.f?1675.f:2420.f;
                Light->SetMaxDrawDistance(Limit);
                Light->SetMaxDistanceFadeRange(600.f);
            }
        }
        for(int32 I=0;I<Expected;++I)
        {
            if(!It->GetActorLocation().Equals(Banks[I].Pivot,3))continue;
            const bool Restore=SolvedSystems.Contains(Banks[I].Index);
            Light->SetVisibility(Restore);
            Valid &= Light->IsVisible()==Restore;
            ++Found;
            if(Light->IsVisible())++On;
            if(!SystemsOnline())UE_LOG(LogTemp,Display,TEXT("CITY_LAMP group=%d %s %s"),Banks[I].Index+1,*It->GetName(),*It->GetActorLocation().ToString());
            break;
        }
    }
    for(int32 I=0;I<3;++I)
    {
        auto* Node=FieldNode(I);
        if(!Node){Valid=false;continue;}
        const bool Powered=SolvedSystems.Contains(I);
        Node->Refresh(Powered,Stage==1 && GetArrestedCount()>0);
        if(Stage>=2)
        {
            auto* Light=WorkLights.IsValidIndex(I)?WorkLights[I].Get():nullptr;
            if(!Light){Valid=false;continue;}
            Light->SetLightColor(Powered?FLinearColor(.45,.84,1):FLinearColor(1,.14,.1));
            Light->SetIntensity(Powered?570.f:185.f);
            Valid &= Light->IsVisible() && Light->Intensity>0 && ((Light->LightColor.B>Light->LightColor.R)==Powered);
        }
        Valid &= Node->MatchesPower(Powered);
    }
    BanksValid=Valid && Found==Expected;
    UE_LOG(LogTemp,Display,TEXT("CITY_POWER stage=%d solved=%d lights=%d/%d expected=%d valid=%d %s"),
        Stage,SystemsOnline(),On,Found,Expected,int(BanksValid),*SystemLine());
    if(Found<Expected && ++LightAttempts<10)
        GetWorldTimerManager().SetTimer(BankRetry,FTimerDelegate::CreateWeakLambda(this,[this](){ApplyBanks();}),1,false);
    return BanksValid;
}
bool AWiraGameMode::RegisterSolution(AWiraPuzzleStation* Station)
{
    if(!IsValid(Station) || !Station->IsSolved())return false;
    if(Stage==0 && Station->IsTrainingExercise())
    {
        auto* Link=FieldNode(1);
        if(!Link || Link->Gateway!=Station->SessionGateway || Link->DisplayOnline() || !HasClearance(Link->Gateway))return false;
        Link->Refresh(true,false);
        FieldProgress();
        return true;
    }
    if(Stage!=1 && Stage!=2 && Stage!=3)
    {
        for(auto Weak:Devices)
            if(auto* Node=Weak.Get();Node && Node->Gateway && Node->Gateway==Station->SessionGateway &&
                Node->Gateway->Station==Station && HasClearance(Node->Gateway) && !Node->DisplayOnline())
            { Node->Refresh(true,false); FieldProgress(); return true; }
        return false;
    }
    const int32 Index=int32(Station->PuzzleKind)-3*(Stage-1);
    auto* Gate=Station->SessionGateway.Get();
    if(Index<0 || Index>2 || SolvedSystems.Contains(Index) || !HasClearance(Gate) ||
        Gate->GetWorld()!=GetWorld() || Gate->Station!=Station)return false;
    SolvedSystems.Add(Index);
    ApplyBanks();
    FieldProgress();
    OnHUDChanged.Broadcast();
    return true;
}
void AWiraGameMode::ReportRestoration(AWiraPuzzleStation* Station)
{
    if(!IsValid(Station) || !Station->IsSolved() || Stage<1 || Stage>3)return;
    const int32 Kind=int32(Station->PuzzleKind);
    if(!SolvedSystems.Contains(Kind-3*(Stage-1)))return;
    const auto* Node=FieldNode(Kind-3*(Stage-1));
    if(!Node)return;
    const FString Status=Stage==2 && SystemsOnline()==3?TEXT("POWER RESTORED \u2014 100%"):SystemLine();
    ShowFeedback(FText::FromString(Status+TEXT("\n")+Node->File.Completion+TEXT("\nReward unlocked by the pad. Press E.")),5);
    WiraMedia::Play(this,TEXT("sfx_ui_navigate"));
}
bool AWiraGameMode::TrainingReady() const
{
    return MovementReady() && FieldNode(0) && FieldNode(0)->IsLogged() && FieldNode(1) && FieldNode(1)->IsLogged();
}
bool AWiraGameMode::AllowsScan(const AWiraFieldNode* Node) const
{
    if(!Node || Node->IsLogged())return false;
    if(Stage==0)return MovementReady() && Node==(FieldNode(0) && FieldNode(0)->IsLogged()?FieldNode(1):FieldNode(0));
    return Devices.ContainsByPredicate([Node](const auto& Weak){return Weak.Get()==Node;});
}
void AWiraGameMode::RegisterFile(AWiraFieldNode* Node)
{
    if(!IsValid(Node) || Node->File.EvidenceID.IsNone())return;
    for(const auto& Weak:Devices)
        if(auto* Other=Weak.Get();Other && Other!=Node && Other->File.EvidenceID==Node->File.EvidenceID)
        {
            UE_LOG(LogTemp,Warning,TEXT("Duplicate investigation ID %s"),*Node->File.EvidenceID.ToString());
            return;
        }
    Devices.AddUnique(Node);
}
void AWiraGameMode::TrackFile(AWiraFieldNode* Node)
{
    if(Node && Node->IsScanned() && !Node->IsResolved() && IsValid(Node->Gateway))TrackedFile=Node;
}
FName AWiraGameMode::KnownSuspect() const
{
    for(auto Weak:Devices)
        if(auto* File=Weak.Get();File && (File->IsLogged() || File->IsResolved()) && !File->File.SuspectID.IsNone())
            return File->File.SuspectID;
    return NAME_None;
}
UWiraDetectiveComponent* AWiraGameMode::Detective() const
{
    const auto* Pawn=Cast<AWiraCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    return Pawn?Pawn->GetDetective():nullptr;
}
bool AWiraGameMode::Investigating() const
{
    const auto* Scanner=Detective();
    return Scanner && Scanner->IsEnabled();
}
void AWiraGameMode::FieldProgress()
{
    if(Stage<0 || MissionState!=EWiraMissionState::Playing)return;
    OnHUDChanged.Broadcast();
    GetWorldTimerManager().SetTimer(FieldReminder,this,&AWiraGameMode::RemindField,30.f,false);
}
void AWiraGameMode::RemindField()
{
    if(!IsGameplayActive() || AwaitingDeployment() || IsPuzzleVisitActive())return;
    const FString Tip=Stage==0?GetMissionObjective().ToString():SystemsOnline()>GetEvidenceCollected()?
        TEXT("Collect the glowing reward by its pad with E."):SystemsOnline()<3?
        Investigating()?TEXT("Hold focus on the fault. Stand on its unlocked pad for 1s."):TEXT("[R] Find a fault. Hold focus to unlock its repair pad."):TEXT("Follow the suspect marker. Press E when subdued.");
    ShowFeedback(FText::FromString(TEXT("COMMAND  /  ")+Tip),5);
    WiraMedia::Play(this,TEXT("sfx_ui_click"));
}
