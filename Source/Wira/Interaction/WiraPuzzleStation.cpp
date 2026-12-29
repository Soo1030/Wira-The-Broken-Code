#include "Interaction/WiraPuzzleStation.h"
#include "Interaction/WiraPuzzleGateway.h"
#include "Interaction/WiraPuzzleVisuals.h"
#include "Characters/WiraCharacter.h"
#include "UI/WiraHoloDisplay.h"
#include "Components/WidgetComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "AI/WiraEnemyCharacter.h"
#include "Game/WiraGameMode.h"
#include "Game/WiraMedia.h"
#include "Interaction/WiraPuzzleRoom.h"
#include "Game/WiraProgressSubsystem.h"
#include "Engine/GameInstance.h"
#include "Game/WiraMissionSetup.h"
#include "Kismet/GameplayStatics.h"
namespace
{
const TCHAR* RecordLines[4]={TEXT("20:10  Aid arrives"),TEXT("20:25  Reroute approved"),TEXT("20:40  Private delivery"),TEXT("21:00  Records erased")};
void SetupText(UTextRenderComponent* T,float Size)
{
    WiraPuzzleVisuals::SetupTextMaterial(T);
    T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
    T->SetWorldSize(Size); T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    T->SetTextRenderColor(FColor::Black); T->SetCastShadow(false);
}
void SetupMesh(UStaticMeshComponent* M,UStaticMesh* Cube,bool Collide)
{
    M->SetStaticMesh(Cube); M->SetCollisionEnabled(Collide?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    M->SetCollisionResponseToAllChannels(ECR_Ignore);
    if(Collide) M->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    M->SetCanEverAffectNavigation(false); M->SetCastShadow(false);
}
}
AWiraPuzzleStation::AWiraPuzzleStation()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickInterval=0.05f;
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Panel=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panel")); Panel->SetupAttachment(RootComponent);
    SetupMesh(Panel,Cube,true); Panel->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); Panel->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block); Panel->SetRelativeScale3D(FVector(.04f,2.25f,2.2f));
    Title=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Title")); Title->SetupAttachment(RootComponent); SetupText(Title,5);
    Status=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Status")); Status->SetupAttachment(RootComponent); SetupText(Status,3.2f);
    for(int32 I=0;I<10;++I)
    {
        auto* B=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Button%d"),I));
        B->SetupAttachment(RootComponent); SetupMesh(B,Cube,true); Buttons.Add(B);
        auto* L=CreateDefaultSubobject<UTextRenderComponent>(*FString::Printf(TEXT("Label%d"),I));
        L->SetupAttachment(RootComponent); SetupText(L,5); Labels.Add(L);
    }
    for(int32 I=0;I<4;++I)
    {
        auto* Edge=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Frame%d"),I));
        Edge->SetupAttachment(RootComponent); SetupMesh(Edge,Cube,false);
        Edge->SetRelativeLocation(I<2?FVector(3,0,I==0?112:-112):FVector(3,I==2?114:-114,0));
        Edge->SetRelativeScale3D(I<2?FVector(.035f,2.3f,.025f):FVector(.035f,.025f,2.25f));FrameParts.Add(Edge);
    }
    for(int32 I=0;I<36;++I)
    {
        auto* P=CreateDefaultSubobject<UTextRenderComponent>(*FString::Printf(TEXT("Port%d"),I));
        P->SetupAttachment(RootComponent); SetupText(P,8); Ports.Add(P);
    }
}
void AWiraPuzzleStation::OnConstruction(const FTransform& Transform)
{ Super::OnConstruction(Transform); RefreshPanel(); }
FString AWiraPuzzleStation::ClueLine(int32 I) const
{
    if(I<0 || I>2)return {};
    const TCHAR* Fields[]={TEXT("STALL"),TEXT("STAFF"),TEXT("CRATES")};
    if(!(State.Clues&(1u<<I)))return FString::Printf(TEXT("%d   /   %s   ENCRYPTED"),I+1,Fields[I]);
    return FString::Printf(TEXT("%d   /   %s   %d"),I+1,Fields[I],State.Target[I]);
}
void AWiraPuzzleStation::BeginPlay()
{
    Super::BeginPlay(); State=WiraPuzzleRules::State{};
    if(PuzzleKind==EWiraPuzzleKind::CodeLock)
    {
        auto* History=GetGameInstance()?GetGameInstance()->GetSubsystem<UWiraProgressSubsystem>():nullptr;
        const int32 Previous=History?History->LastMarketCode:0;
        const int32 Code=WiraPuzzleRules::CodeFromDraw(FMath::RandHelper(Previous?899:900),Previous);
        State.SetAccessCode(Code);
        if(History)History->LastMarketCode=Code;
        // A placed clue may have received BeginPlay before its station.
        for(TActorIterator<AWiraPuzzleClue> It(GetWorld());It;++It)
            if(It->Station==this)It->RefreshRoomStyle();
    }
    SetActorTickEnabled(SessionGateway || PuzzleKind==EWiraPuzzleKind::Timing || PuzzleKind==EWiraPuzzleKind::Memory);
    bConfigurationValid=ValidateConfiguration();
    if(!bConfigurationValid) UE_LOG(LogTemp,Error,TEXT("Wira puzzle %s: needs unique locked reward, matching collection stage and valid guards."),*GetName());
    Notice=bConfigurationValid?TEXT("Aim and press LMB or E"):TEXT("CONFIG ERROR: check Reward / stage / guards");
    RefreshPanel();
    if(SessionGateway){SetActorHiddenInGame(true);SetActorEnableCollision(false);}
}
bool AWiraPuzzleStation::IsTrainingExercise() const
{
    const auto* M=GetWorld()?GetWorld()->GetAuthGameMode<AWiraGameMode>():nullptr;
    return bTrainingExercise && M && M->CampaignStage()==0 && PuzzleKind==EWiraPuzzleKind::Circuit &&
        IsValid(SessionGateway) && SessionGateway->Station==this && !Reward;
}
bool AWiraPuzzleStation::ValidateConfiguration() const
{
    if(IsTrainingExercise())return true;
    const int32 Stage=WiraIndustrialRules::StageForKind(static_cast<int>(PuzzleKind));
    const EWiraCollectibleKind Kind=Stage==3?EWiraCollectibleKind::CodexSphere:Stage==2?EWiraCollectibleKind::DataCore:EWiraCollectibleKind::DataFragment;
    if(Stage<0 || !IsValid(Reward) || Reward->GetWorld()!=GetWorld() || !Reward->bStartLocked || Reward->IsCollected() ||
       Reward->GetEffectiveCollectibleKind()!=Kind) return false;
    int32 Setups=0,Matches=0;
    for(TActorIterator<AWiraMissionSetup> It(GetWorld());It;++It)
    { ++Setups; if(It->CollectionStage!=Stage) return false; }
    for(TActorIterator<AWiraEvidencePickup> It(GetWorld());It;++It)
        if(It->GetCodexID()==Reward->GetCodexID()) ++Matches;
    if(Setups!=1 || Matches!=1) return false;
    for(TActorIterator<AWiraPuzzleStation> It(GetWorld());It;++It)
        if(*It!=this && It->Reward==Reward) return false;
    for(const auto& G:Guards) if(!IsValid(G) || G->GetWorld()!=GetWorld()) return false;
    return true;
}
bool AWiraPuzzleStation::IsAreaClear() const
{
    for(const auto& G:Guards) if(!IsValid(G) || !G->IsDefeated) return false;
    return true;
}
void AWiraPuzzleStation::PanelCue(bool Rejected)
{
    const double Now=GetWorld()->GetTimeSeconds();
    bStrokeRejected=Rejected;
    if(Now<NextCueAt)return;
    NextCueAt=Now+.14;
    const auto* Room=IsValid(SessionGateway)?SessionGateway->Room.Get():nullptr;
    const float Volume=IsValid(Room)?Room->CueVolume:.48f;
    if(Volume>0)
        if(auto* Wave=WiraMedia::Sound(Rejected?TEXT("sfx_ui_pause_close"):TEXT("sfx_ui_click")))
            UGameplayStatics::PlaySound2D(this,Wave,Volume*.62f,Rejected?.76f:1.14f);
}
void AWiraPuzzleStation::Feedback(const FString& Message) const
{ if(auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode())) M->ShowFeedback(FText::FromString(Message),5.0f); }
bool AWiraPuzzleStation::CanUse(AActor* Interactor) const
{
    const auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    if(!Interactor || Interactor!=UGameplayStatics::GetPlayerPawn(this,0) || !M || !M->IsGameplayActive())return false;
    if(!SessionGateway)return M->CampaignStage()!=1 && M->CampaignStage()!=2;
    return SessionGateway->Station==this && M->HasClearance(SessionGateway) && SessionGateway->IsInsideFor(Interactor);
}
void AWiraPuzzleStation::SetDisplayActive(bool Active)
{
    if(Active && !Display && int32(PuzzleKind)<=int32(EWiraPuzzleKind::Integrity))
    {
        Display=UWiraHoloDisplay::Mount(this,this);
        if(Display)
        {
            Title->SetHiddenInGame(true);
            Status->SetHiddenInGame(true);
            for(auto& Port:Ports)Port->SetHiddenInGame(true);
            for(auto& Label:Labels)Label->SetHiddenInGame(true);
            for(auto& Button:Buttons)
            {
                Button->SetHiddenInGame(true);
                Button->SetVisibility(false);
                Button->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            }
            for(const auto& Face:UWiraHoloDisplay::Layout(int(PuzzleKind)))
            {
                auto& B=Buttons[Face.Index];
                B->SetRelativeLocation({5,(500-Face.X)*.22,(500-Face.Y)*.22});
                B->SetRelativeScale3D({.04,Face.W*.0022,Face.H*.0022});
                B->SetVisibility(true);
                B->SetCollisionEnabled(PuzzleKind==EWiraPuzzleKind::Circuit && Face.Index==4?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
            }
        }
    }
    if(Display)
    {
        HoverButton=FocusedSign=INDEX_NONE;
        Display->SetVisibility(Active);
        Display->SetComponentTickEnabled(Active);
        if(Active)Display->RequestRedraw();
    }
}
int32 AWiraPuzzleStation::ButtonUnderAim(AActor* Interactor) const
{
    auto* Player=Cast<AWiraCharacter>(Interactor);
    FHitResult Hit;
    if(!Player || Player->FindInteractionTarget(&Hit)!=this)return INDEX_NONE;
    for(int I=0;I<Buttons.Num();++I)if(Buttons[I]==Hit.GetComponent())return I;
    return INDEX_NONE;
}
FString AWiraPuzzleStation::ControlVerb() const
{
    if(State.Solved)return {};
    if(FocusedSign>=0)return State.Clues&(1u<<FocusedSign)?TEXT("[LMB / E]   REVIEW RECORD"):TEXT("[LMB / E]   READ RECORD");
    if(HoverButton==INDEX_NONE)return TEXT("Aim at a lit control");
    if(HoverButton==9)return PuzzleKind==EWiraPuzzleKind::CodeLock && State.Clues!=7?
        TEXT("LOCKED   /   Read all 3 records"):PuzzleKind==EWiraPuzzleKind::Integrity?TEXT("[LMB / E]   VERIFY RECORDS"):TEXT("[LMB / E]   CONFIRM");
    const int I=HoverButton;
    switch(PuzzleKind)
    {
    case EWiraPuzzleKind::CodeLock:return TEXT("[LMB / E]   ADD 1   /   9 wraps to 0");
    case EWiraPuzzleKind::Circuit:return TEXT("[LMB / E]   ROTATE CLOCKWISE");
    case EWiraPuzzleKind::Records:return State.Selected<0?TEXT("[LMB / E]   SELECT RECORD"):
        State.Selected==I?TEXT("[LMB / E]   CANCEL SELECTION"):TEXT("[LMB / E]   SWAP RECORDS");
    case EWiraPuzzleKind::Pressure:
    {
        auto Preview=State.Industrial;
        if(!Preview.Press(3,I) || Preview.LastAction==WiraIndustrialRules::Action::Limit)return TEXT("VALVE LIMIT   /   Try the opposite control");
        const auto Before=State.Industrial.Pressures(), After=Preview.Pressures();
        FString Deltas=TEXT("[LMB / E]");
        for(int J=0;J<3;++J)
            if(After[J]!=Before[J])Deltas+=FString::Printf(TEXT("   %c %+d"),'A'+J,After[J]-Before[J]);
        return Deltas;
    }
    case EWiraPuzzleKind::Timing:return State.Industrial.Locked[I]?TEXT("LOCKED"):
        WiraIndustrialRules::State::InWindow(State.Industrial.Phases[I],TimingWindowHalfWidth)?TEXT("[LMB / E]   LOCK NOW"):TEXT("Wait for READY");
    case EWiraPuzzleKind::Crane:
    {
        const TCHAR* Directions[]={TEXT("UP"),TEXT("RIGHT"),TEXT("DOWN"),TEXT("LEFT"),TEXT("LIFT / DROP"),TEXT("RESET ROUTE")};
        return FString(TEXT("[LMB / E]   "))+Directions[I];
    }
    case EWiraPuzzleKind::Firewall:return TEXT("[LMB / E]   TOGGLE LINKED NODES");
    case EWiraPuzzleKind::Memory:return I==4?TEXT("[LMB / E]   PLAY SIGNAL"):State.Codex.Playing?TEXT("WATCH   /   Wait for your turn"):
        State.Codex.HasSeen?TEXT("[LMB / E]   ENTER SIGNAL"):TEXT("Start PLAY SIGNAL first");
    case EWiraPuzzleKind::Integrity:return TEXT("[LMB / E]   TOGGLE RECORD");
    default:return {};
    }
}
FText AWiraPuzzleStation::GetInteractionPrompt_Implementation() const
{
    if(Display)return FText::FromString(HoverButton==INDEX_NONE?FString():ControlVerb());
    if(State.Solved) return FText::FromString(TEXT("Solved - collect the unlocked ")+RewardName());
    if(!bConfigurationValid) return FText::FromString(TEXT("Puzzle setup incomplete"));
    if(!IsAreaClear()) return FText::FromString(TEXT("Arrest this area's guards before investigating"));
    if(PuzzleKind==EWiraPuzzleKind::Firewall) return FText::FromString(TEXT("E: toggle a node and its neighbors - switch all 9 ON"));
    if(PuzzleKind==EWiraPuzzleKind::Memory) return FText::FromString(TEXT("E: PLAY SIGNAL, watch the flashes, then repeat the order"));
    if(PuzzleKind==EWiraPuzzleKind::Integrity) return FText::FromString(TEXT("E: select valid records, then VERIFY"));
    if(PuzzleKind==EWiraPuzzleKind::Pressure) return FText::FromString(TEXT("E: adjust valves - put all gauges in range, then CONFIRM"));
    if(PuzzleKind==EWiraPuzzleKind::Timing) return FText::FromString(TEXT("E: lock a channel when it reads READY"));
    if(PuzzleKind==EWiraPuzzleKind::Crane) return FText::FromString(TEXT("E: move crane / LIFT at cargo / DROP at dock"));
    return FText::FromString(PuzzleKind==EWiraPuzzleKind::CodeLock?TEXT("E: change digit / confirm (read all 3 clues)"):
        PuzzleKind==EWiraPuzzleKind::Circuit?TEXT("E: rotate tile - connect IN to OUT"):TEXT("E: select two records to swap / confirm"));
}
void AWiraPuzzleStation::DiscoverClue(int32 Index)
{
    if(PuzzleKind!=EWiraPuzzleKind::CodeLock || Index<0 || Index>2 ||
        !CanUse(UGameplayStatics::GetPlayerPawn(this,0))) return;
    const unsigned ClueBit=1u<<Index;
    Stroke=10+Index;StrokeTime=GetWorld()->GetTimeSeconds();bStrokeRejected=false;
    if(State.Clues&ClueBit)
    {
        PanelCue(false);
        Notice=FString::Printf(TEXT("Already saved / %s"),*ClueLine(Index));
        Feedback(Notice);
        RefreshPanel();
        return;
    }
    if(!State.ReadClue(Index)) return;
    if(SessionGateway && SessionGateway->Room)
        for(auto& Sign:SessionGateway->Room->Clues)if(Sign && Sign->ClueIndex==Index)Sign->RefreshRoomStyle();
    ++Revision;
    const int32 SavedCount=static_cast<int32>((State.Clues&1u)!=0)+static_cast<int32>((State.Clues&2u)!=0)+static_cast<int32>((State.Clues&4u)!=0);
    Notice=FString::Printf(TEXT("SAVED %d/3 / %s - %s"),SavedCount,*ClueLine(Index),State.Clues==7?TEXT("Return to the code panel"):TEXT("Find the remaining signs"));
    PanelCue(false);
    Feedback(Notice); RefreshPanel();
}
void AWiraPuzzleStation::Interact_Implementation(AActor* Interactor)
{
    if(!CanUse(Interactor)) return;
    if(State.Solved) { Feedback(TEXT("Already solved. Collect the unlocked ")+RewardName()+TEXT(".")); return; }
    if(!bConfigurationValid || !ValidateConfiguration()) { Feedback(TEXT("Puzzle setup incomplete. Check linked reward and guards.")); return; }
    if(!IsAreaClear()) { Feedback(TEXT("Arrest this area's guards first.")); return; }
    ++Revision;
    const int32 I=ButtonUnderAim(Interactor);
    Stroke=I;StrokeTime=GetWorld()->GetTimeSeconds();bStrokeRejected=false;
    if(I<0) { PanelCue(true); Notice=TEXT("Move closer. Aim at a lit control."); Feedback(Notice); RefreshPanel(); return; }
    if(I==9) SubmitAnswer();
    else if(State.Press(static_cast<int>(PuzzleKind),I,TimingWindowHalfWidth))
    {
        bool Rejected=false;
        Notice=TEXT("Panel updated");
        if(PuzzleKind==EWiraPuzzleKind::CodeLock)
            Notice=FString::Printf(TEXT("Code now %d %d %d"),State.Digits[0],State.Digits[1],State.Digits[2]);
        if(PuzzleKind==EWiraPuzzleKind::Circuit)
            Notice=FString::Printf(TEXT("Rotated row %d, column %d"),I/3+1,I%3+1);
        if(PuzzleKind==EWiraPuzzleKind::Records)
            Notice=State.Selected>=0?TEXT("Selected - choose another row"):TEXT("Selection cleared - check the order");
        if(PuzzleKind==EWiraPuzzleKind::Pressure)
            Notice=FString::Printf(TEXT("Valve %c now %d/4"),'A'+I/2,State.Industrial.Valves[I/2]);
        if(PuzzleKind==EWiraPuzzleKind::Crane)
            Notice=FString::Printf(TEXT("Hook at row %d, column %d"),State.Industrial.CraneCell/4+1,State.Industrial.CraneCell%4+1);
        if(PuzzleKind==EWiraPuzzleKind::Firewall)
            Notice=FString::Printf(TEXT("Node %d and adjacent nodes flipped"),I+1);
        if(PuzzleKind==EWiraPuzzleKind::Integrity)
            Notice=FString::Printf(TEXT("Row %c %s"),'A'+I,(State.Codex.SelectedRecords&(1u<<I))?TEXT("selected"):TEXT("removed"));
        if(WiraIndustrialRules::CoreKind(static_cast<int>(PuzzleKind)))
        {
            using WiraIndustrialRules::Action;
            switch(State.Industrial.LastAction)
            {
            case Action::Limit: Rejected=true; Notice=TEXT("Valve limit: use the opposite button"); break;
            case Action::TimingMiss: Rejected=true; Notice=TEXT("Miss - retry this channel; other locks kept"); OnWrongAnswer(); break;
            case Action::ChannelLocked: Notice=TEXT("Channel locked - synchronize the remaining channels"); break;
            case Action::CraneBlocked: Rejected=true; Notice=TEXT("Blocked route - choose another direction"); break;
            case Action::Picked: Notice=TEXT("Cargo secured - carry it to DOCK (top left)"); break;
            case Action::WrongDock: Rejected=true; Notice=TEXT("LIFT at CARGO; DROP at DOCK only"); break;
            case Action::Reset: Notice=TEXT("Crane reset - cargo returned to its bay"); break;
            default: break;
            }
        }
        if(WiraIndustrialRules::StageForKind(static_cast<int>(PuzzleKind))==3)
        {
            using WiraCodexRules::Action;
            switch(State.Codex.LastAction)
            {
            case Action::Replay: Notice=TEXT("Watch the five flashes. Input after playback ends."); break;
            case Action::Wait: Notice=TEXT("Watch first - wait for YOUR TURN"); break;
            case Action::NeedReplay: Rejected=true; Notice=TEXT("Press PLAY SIGNAL before entering the sequence"); break;
            case Action::CorrectSignal: Notice=FString::Printf(TEXT("Correct - %d / 5 signals"),State.Codex.Matched); break;
            case Action::WrongSignal: Rejected=true; Notice=TEXT("Wrong signal - try from the start or replay"); OnWrongAnswer(); break;
            default: break;
            }
        }
        if((PuzzleKind==EWiraPuzzleKind::Circuit || PuzzleKind==EWiraPuzzleKind::Timing || PuzzleKind==EWiraPuzzleKind::Crane ||
            PuzzleKind==EWiraPuzzleKind::Firewall || PuzzleKind==EWiraPuzzleKind::Memory)
            && State.AnswerCorrect(static_cast<int>(PuzzleKind))) SubmitAnswer();
        else if(!State.Codex.Playing)PanelCue(Rejected);
    }
    RefreshPanel();
}
void AWiraPuzzleStation::SubmitAnswer()
{
    if(State.Solved) return;
    if(PuzzleKind==EWiraPuzzleKind::CodeLock && State.Clues!=7)
    { PanelCue(true); Notice=TEXT("Find and read all 3 clues first"); Feedback(Notice); return; }
    if(!State.Submit(static_cast<int>(PuzzleKind),ValidateConfiguration() && (IsTrainingExercise() || Reward->IsPickupLocked()),IsAreaClear()))
    {
        if(State.AnswerCorrect(static_cast<int>(PuzzleKind))) Notice=TEXT("Answer is correct. Check the reward setup.");
        else if(PuzzleKind==EWiraPuzzleKind::Records) Notice=TEXT("Check the event order from top to bottom.");
        else if(PuzzleKind==EWiraPuzzleKind::Pressure) Notice=TEXT("One or more gauges are outside their target ranges.");
        else if(PuzzleKind==EWiraPuzzleKind::Integrity) Notice=TEXT("Check each signature, matching code and CLEAN status.");
        else Notice=TEXT("Not correct yet. Your puzzle progress is kept.");
        PanelCue(true); Feedback(Notice); OnWrongAnswer(); return;
    }
    if(!SessionGateway) Reward->UnlockPickup();
    Notice=SessionGateway?TEXT("VERIFIED / Returning to the city..."):RewardName().ToUpper()+TEXT(" UNLOCKED - approach it and press E");
    Feedback(PuzzleKind==EWiraPuzzleKind::Records?TEXT("Evidence restored: shipment diverted. Collect the fragment."):Notice);
    if(auto* Mission=GetWorld()->GetAuthGameMode<AWiraGameMode>())Mission->RegisterSolution(this);
    OnPuzzleSolved(); RefreshPanel();
}
void AWiraPuzzleStation::RefreshPanel()
{
    if(Display)
    {
        if(State.Solved)
        {
            for(auto& Button:Buttons)Button->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            ApplyRoomStyle();
        }
        Display->RequestRedraw();
        return;
    }
    Title->SetRelativeLocation(FVector(5,0,99));
    Title->SetText(FText::FromString(PuzzleKind==EWiraPuzzleKind::CodeLock?TEXT("01  MARKET RECORD LOCK"):
        PuzzleKind==EWiraPuzzleKind::Circuit?TEXT("02  WAREHOUSE POWER"):TEXT("03  RESTORE SHIPMENT RECORDS")));
    Status->SetWorldSize(3.2f); Status->SetRelativeLocation(FVector(5,0,-96)); Status->SetText(FText::FromString(Notice));
    Status->SetTextRenderColor(State.Solved?FColor(0,100,20):FColor(140,65,0));
    for(int32 I=0;I<10;++I)
    {
        Buttons[I]->SetVisibility(false); Buttons[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision); Labels[I]->SetVisibility(false);
    }
    for(auto& P:Ports) P->SetVisibility(false);
    auto Button=[this](int32 I,float Y,float Z,float Width,float Height,const FString& Label,float Font=5.0f)
    {
        Buttons[I]->SetVisibility(true); Buttons[I]->SetCollisionEnabled(State.Solved?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
        Buttons[I]->SetRelativeLocation(FVector(5,Y,Z)); Buttons[I]->SetRelativeScale3D(FVector(.04f,Width/100,Height/100));
        Labels[I]->SetVisibility(true); Labels[I]->SetRelativeLocation(FVector(8,Y,Z)); Labels[I]->SetWorldSize(Font);
        Labels[I]->SetText(FText::FromString(Label)); Labels[I]->SetTextRenderColor(FColor::Black);
    };
    if(PuzzleKind==EWiraPuzzleKind::CodeLock)
    {
        const TCHAR* Names[3]={TEXT("STALL"),TEXT("STAFF"),TEXT("CRATES")};
        for(int32 I=0;I<3;++I)
            Button(I,65.0f-I*65,45,52,40,FString::Printf(TEXT("%s\n%d\n[E +1]"),Names[I],State.Digits[I]));
        // Passive text below each digit is the in-session clue notebook.
        for(int32 I=0;I<3;++I)
        {
            const int32 J=I+3; Labels[J]->SetVisibility(true); Labels[J]->SetRelativeLocation(FVector(5,0,8-I*17));
            Labels[J]->SetWorldSize(4); Labels[J]->SetTextRenderColor((State.Clues&(1u<<I))?FColor(0,100,20):FColor(75,75,75));
            Labels[J]->SetText(FText::FromString((State.Clues&(1u<<I))?ClueLine(I):FString(TEXT("Clue not read yet"))));
        }
        Button(9,0,-65,110,25,TEXT("CONFIRM  [E]"));
    }
    else if(PuzzleKind==EWiraPuzzleKind::Circuit)
    {
        const unsigned Power=WiraPuzzleRules::Powered(State.Tiles);
        for(int32 I=0;I<9;++I)
        {
            const float Y=62.0f-(I%3)*62, Z=60.0f-(I/3)*55;
            const bool On=(Power&(1u<<I))!=0;
            const FString Label=I==4?TEXT("BLOCKED"):FString::Printf(TEXT("%s%s"),I==0?TEXT("IN "):I==8?TEXT("OUT "):TEXT(""),On?TEXT("ON"):TEXT("OFF"));
            Button(I,Y,Z,47,43,Label,3.6f); Labels[I]->SetTextRenderColor(On?FColor(0,100,20):FColor::Black);
            if(I==4) Buttons[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            for(int32 D=0;D<4;++D)
            {
                auto* P=Ports[I*4+D].Get(); P->SetWorldSize(8.f); P->SetVisibility((State.Tiles[I]&(1<<D))!=0);
                const float OffY=D==1?-17:D==3?17:0, OffZ=D==0?15:D==2?-15:0;
                P->SetRelativeLocation(FVector(8,Y+OffY,Z+OffZ));
                P->SetText(FText::FromString(D%2==0?TEXT("|"):TEXT("--")));
                P->SetTextRenderColor(On?FColor(0,100,20):FColor::Black);
            }
        }
        Labels[9]->SetVisibility(true); Labels[9]->SetRelativeLocation(FVector(5,0,-78)); Labels[9]->SetWorldSize(3.5f);
        Labels[9]->SetText(FText::FromString(TEXT("IN: left of tile 1    OUT: right of tile 9")));
    }
    else if(PuzzleKind==EWiraPuzzleKind::Records)
    {
        for(int32 I=0;I<4;++I)
        {
            Button(I,0,65-I*32,190,25,FString::Printf(TEXT("%d   %s"),I+1,RecordLines[State.Records[I]]),4.3f);
            Labels[I]->SetTextRenderColor(State.Selected==I?FColor(140,65,0):FColor::Black);
        }
        Button(9,0,-70,110,25,TEXT("CONFIRM  [E]"));
    }
    else if(WiraIndustrialRules::StageForKind(static_cast<int>(PuzzleKind))==3) RefreshCodexPanel();
    else RefreshIndustrialPanel();
    ApplyRoomStyle();
}
void AWiraPuzzleStation::RefreshRoomStyle(){RefreshPanel();}
bool AWiraPuzzleStation::CanStartRoomVisit() const
{return bConfigurationValid && !State.Solved && ValidateConfiguration() && IsValid(SessionGateway)
     && SessionGateway->Station==this && SessionGateway->CanAccess();}
void AWiraPuzzleStation::ReleaseRoomReward()
{if(State.Solved && IsValid(Reward) && Reward->IsPickupLocked() && SessionGateway && GetWorld()->GetAuthGameMode<AWiraGameMode>() && GetWorld()->GetAuthGameMode<AWiraGameMode>()->HasClearance(SessionGateway))Reward->UnlockPickup();}
void AWiraPuzzleStation::ApplyRoomStyle()
{
    if(!PaletteMaterial)return;
    const FLinearColor Accent=State.Solved?FLinearColor(.035f,1.f,.38f):WiraPuzzleVisuals::Accent(WiraIndustrialRules::StageForKind(static_cast<int>(PuzzleKind)));
    WiraPuzzleVisuals::Skin(Panel.Get(),PaletteMaterial,FLinearColor(.008f,.018f,.034f));
    for(auto& Part:FrameParts)WiraPuzzleVisuals::Skin(Part.Get(),PaletteMaterial,Accent*1.5f);
    for(int I=0;I<Buttons.Num();++I)
    {
        const FColor Ink=WiraPuzzleVisuals::Ink(Labels[I]->TextRenderColor);
        WiraPuzzleVisuals::Skin(Buttons[I].Get(),PaletteMaterial,I==HoverButton?Accent*.32f:I==9?Accent*.13f:FLinearColor(.035f,.065f,.105f));
        Labels[I]->SetTextRenderColor(Ink);
    }
    for(auto& Port:Ports)Port->SetTextRenderColor(WiraPuzzleVisuals::Ink(Port->TextRenderColor));
    Title->SetTextRenderColor(Accent.ToFColor(true));
    Status->SetTextRenderColor(State.Solved?FColor(62,245,174):FColor(255,205,120));
}
FString AWiraPuzzleStation::RewardName() const
{ const int Stage=WiraIndustrialRules::StageForKind(static_cast<int>(PuzzleKind));
  return Stage==3?TEXT("codex sphere"):Stage==2?TEXT("data core"):TEXT("fragment"); }
void AWiraPuzzleStation::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(SessionGateway)
    {
        auto* Reader=Cast<AWiraCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
        if(Display)
        {
            const bool Valid=Reader && CanUse(Reader) && !State.Solved;
            const int OldKey=HoverButton,OldSign=FocusedSign;
            FHitResult Contact;
            auto* Target=Valid?Reader->FindInteractionTarget(&Contact):nullptr;
            auto* Sign=Cast<AWiraPuzzleClue>(Target);
            FocusedSign=Sign && Sign->Station==this?Sign->ClueIndex:INDEX_NONE;
            HoverButton=INDEX_NONE;
            if(Target==this)
                for(int I=0;I<Buttons.Num();++I)if(Buttons[I]==Contact.GetComponent()){HoverButton=I;break;}
            if(OldKey!=HoverButton || OldSign!=FocusedSign)Display->RequestRedraw();
        }
        else
        {
            const int32 NewHover=Reader&&CanUse(Reader)?ButtonUnderAim(Reader):INDEX_NONE;
            if(NewHover!=HoverButton){HoverButton=NewHover;RefreshPanel();}
        }
    }
    if((PuzzleKind!=EWiraPuzzleKind::Timing && PuzzleKind!=EWiraPuzzleKind::Memory) || State.Solved || !bConfigurationValid || !IsAreaClear()) return;
    auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Player || !CanUse(Player) || FVector::DistSquared(Player->GetActorLocation(),GetActorLocation())>FMath::Square(400.f)) return;
    if(PuzzleKind==EWiraPuzzleKind::Timing) State.Industrial.Advance(DeltaSeconds);
    else
    {
        if(!State.Codex.Playing) return;
        const bool bWasPlaying=State.Codex.Playing;
        State.Codex.Advance(DeltaSeconds,MemorySignalSeconds);
        if(bWasPlaying&&!State.Codex.Playing)
        {
            ++Revision;
            Notice=TEXT("YOUR TURN - repeat all five signals using A / B / C / D");
        }
    }
    RefreshPanel();
}
void AWiraPuzzleStation::RefreshIndustrialPanel()
{
    const FColor Green(0,100,20), Amber(140,65,0);
    auto Text=[this](int32 I,float Y,float Z,const FString& S,float Size,FColor Color)
    {
        auto* T=Ports[I].Get();T->SetVisibility(true);T->SetRelativeLocation(FVector(8,Y,Z));
        T->SetWorldSize(Size);T->SetText(FText::FromString(S));T->SetTextRenderColor(Color);
    };
    auto Button=[this](int32 I,float Y,float Z,float Width,float Height,const FString& S,float Size=4.f)
    {
        Buttons[I]->SetVisibility(true);Buttons[I]->SetCollisionEnabled(State.Solved?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
        Buttons[I]->SetRelativeLocation(FVector(5,Y,Z));Buttons[I]->SetRelativeScale3D(FVector(.04f,Width/100,Height/100));
        Labels[I]->SetVisibility(true);Labels[I]->SetRelativeLocation(FVector(8,Y,Z));Labels[I]->SetWorldSize(Size);
        Labels[I]->SetText(FText::FromString(S));Labels[I]->SetTextRenderColor(FColor::Black);
    };
    const auto& S=State.Industrial;
    if(PuzzleKind==EWiraPuzzleKind::Pressure)
    {
        Title->SetText(FText::FromString(TEXT("01  BALANCE COOLANT PRESSURE")));
        const auto P=S.Pressures(); const int Low[3]={60,50,45},High[3]={70,60,55};
        const TCHAR* Coupling[3]={TEXT("A -> gauges A + C"),TEXT("B -> gauges A + B"),TEXT("C -> gauges B + C")};
        for(int32 I=0;I<3;++I)
        {
            Text(I,70-I*70,73,FString::Printf(TEXT("%c: %d\nTarget %d-%d"),'A'+I,P[I],Low[I],High[I]),4,
                P[I]>=Low[I]&&P[I]<=High[I]?Green:Amber);
            const float Z=35-I*32;
            Text(3+I,30,Z,FString::Printf(TEXT("Valve %c = %d/4\n%s"),'A'+I,S.Valves[I],Coupling[I]),3.6f,FColor::Black);
            Button(I*2,-43,Z,28,24,TEXT("-"),7);Button(I*2+1,-82,Z,28,24,TEXT("+"),7);
        }
        Button(9,0,-70,125,24,TEXT("CONFIRM  [E]"));
    }
    else if(PuzzleKind==EWiraPuzzleKind::Timing)
    {
        Title->SetText(FText::FromString(TEXT("02  SYNCHRONIZE MACHINE SIGNALS")));
        const float Width=WiraIndustrialRules::State::Window(TimingWindowHalfWidth);
        Text(0,0,77,FString::Printf(TEXT("Press E on each channel inside %d-%d%%"),FMath::RoundToInt((.5f-Width)*100),FMath::RoundToInt((.5f+Width)*100)),3.6f,FColor::Black);
        for(int32 I=0;I<3;++I)
        {
            const bool Ready=WiraIndustrialRules::State::InWindow(S.Phases[I],Width);
            const float Z=42-I*48;
            Button(I,-65,Z,70,30,FString::Printf(TEXT("CHANNEL %c\n%s"),'A'+I,S.Locked[I]?TEXT("LOCKED"):Ready?TEXT("READY [E]"):TEXT("WAIT")),4);
            Labels[I]->SetTextRenderColor(S.Locked[I]||Ready?Green:Amber);
            FString Bar;const int Marker=FMath::Clamp(FMath::FloorToInt(S.Phases[I]*20),0,19);
            for(int J=0;J<20;++J) Bar+=J==Marker?TEXT("|"):WiraIndustrialRules::State::InWindow((J+.5f)/20.f,Width)?TEXT("="):TEXT(".");
            Text(1+I,35,Z,FString::Printf(TEXT("%s\n%d%% %s"),*Bar,FMath::RoundToInt(S.Phases[I]*100),S.Locked[I]?TEXT("LOCKED"):Ready?TEXT("READY"):TEXT("WAIT")),4,S.Locked[I]||Ready?Green:Amber);
        }
        Text(4,0,-78,TEXT("Miss? Retry this channel. Other locks stay."),3.5f,FColor::Black);
    }
    else if(PuzzleKind==EWiraPuzzleKind::Crane)
    {
        Title->SetText(FText::FromString(TEXT("03  ROUTE THE CORE CARGO")));
        Text(16,0,84,TEXT("H = hook   HC = carrying   XXX = blocked"),3.4f,FColor::Black);
        for(int I=0;I<16;++I)
        {
            const bool Hook=S.CraneCell==I;
            FString Label=Hook?(S.Carrying?TEXT("[HC]"):TEXT("[H]")):WiraIndustrialRules::State::Blocked(I)?TEXT("XXX"):
                I==0?TEXT("DOCK"):I==15&&!S.Carrying&&!S.CargoDelivered?TEXT("CORE"):TEXT("[ . ]");
            Text(I,75-(I%4)*50,62-(I/4)*26,Label,5,Hook?FColor(0,65,150):I==0?Green:FColor::Black);
        }
        const TCHAR* Directions[4]={TEXT("UP"),TEXT("RIGHT"),TEXT("DOWN"),TEXT("LEFT")};
        for(int I=0;I<4;++I)Button(I,75-I*50,-43,44,22,Directions[I]);
        Button(4,50,-73,85,23,TEXT("LIFT / DROP"));Button(5,-50,-73,80,23,TEXT("RESET"));
    }
}

void AWiraPuzzleStation::RefreshCodexPanel()
{
    const FColor Green(0,100,20), Amber(140,65,0);
    const auto& S=State.Codex;
    auto Text=[this](int32 I,float Y,float Z,const FString& Value,float Size,FColor Color)
    {
        auto* T=Ports[I].Get();T->SetVisibility(true);T->SetRelativeLocation(FVector(8,Y,Z));
        T->SetWorldSize(Size);T->SetText(FText::FromString(Value));T->SetTextRenderColor(Color);
    };
    auto Button=[this](int32 I,float Y,float Z,float Width,float Height,const FString& Value,float Size=4.f)
    {
        Buttons[I]->SetVisibility(true);Buttons[I]->SetCollisionEnabled(State.Solved?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
        Buttons[I]->SetRelativeLocation(FVector(5,Y,Z));Buttons[I]->SetRelativeScale3D(FVector(.04f,Width/100,Height/100));
        Labels[I]->SetVisibility(true);Labels[I]->SetRelativeLocation(FVector(8,Y,Z));Labels[I]->SetWorldSize(Size);
        Labels[I]->SetText(FText::FromString(Value));Labels[I]->SetTextRenderColor(FColor::Black);
    };
    if(PuzzleKind==EWiraPuzzleKind::Firewall)
    {
        Title->SetText(FText::FromString(TEXT("01  RESTORE FIREWALL NODES")));
        Text(0,0,79,TEXT("E flips this node + its up/down/left/right neighbors"),3.4f,FColor::Black);
        for(int I=0;I<9;++I)
        {
            const bool On=(S.Firewall&(1u<<I))!=0;
            Button(I,65-(I%3)*65,46-(I/3)*50,52,40,FString::Printf(TEXT("%d\n%s"),I+1,On?TEXT("ON"):TEXT("OFF")),5);
            Labels[I]->SetTextRenderColor(On?Green:Amber);
        }
        Text(1,0,-82,TEXT("Goal: all 9 ON. Press a node twice to undo."),3.5f,FColor::Black);
    }
    else if(PuzzleKind==EWiraPuzzleKind::Memory)
    {
        Title->SetText(FText::FromString(TEXT("02  REPLAY THE CODEX SIGNAL")));
        const int Lit=S.LitSignal(MemorySignalSeconds);
        Text(0,0,76,S.Playing?TEXT("WATCH - memorize five flashes"):
            S.HasSeen?FString::Printf(TEXT("YOUR TURN - progress %d / 5"),S.Matched):TEXT("Press PLAY SIGNAL to begin"),4,FColor::Black);
        for(int I=0;I<4;++I)
        {
            const bool Active=Lit==I;
            Button(I,55-(I%2)*110,37-(I/2)*60,88,46,FString::Printf(TEXT("%c\n%s"),'A'+I,Active?TEXT("FLASH!"):S.Playing?TEXT("WATCH"):TEXT("[E]")),6);
            Labels[I]->SetTextRenderColor(Active?Green:FColor::Black);
        }
        Button(4,0,-72,140,25,S.Playing?TEXT("RESTART SIGNAL"):TEXT("PLAY SIGNAL / REPLAY"),4);
    }
    else if(PuzzleKind==EWiraPuzzleKind::Integrity)
    {
        Title->SetText(FText::FromString(TEXT("03  VERIFY CODEX DATA")));
        Text(0,0,80,TEXT("Keep only: SIGNED + matching codes + CLEAN"),3.6f,FColor::Black);
        Text(1,0,66,TEXT("Expected / Actual   |   E selects or removes a record"),3.2f,FColor::Black);
        const auto& Records=WiraCodexRules::Records();
        for(int I=0;I<6;++I)
        {
            const auto& R=Records[I];const bool Selected=(S.SelectedRecords&(1u<<I))!=0;
            Button(I,0,47-I*23,200,19,FString::Printf(TEXT("[%s] %c  %s  %02d/%02d  %s"),
                Selected?TEXT("X"):TEXT(" "),'A'+I,R.Signed?TEXT("SIGNED"):TEXT("UNSIGNED"),
                R.Expected,R.Actual,R.Untampered?TEXT("CLEAN"):TEXT("ALTERED")),3.6f);
            Labels[I]->SetTextRenderColor(Selected?FColor(0,65,150):FColor::Black);
        }
        Button(9,0,-83,105,19,TEXT("VERIFY [E]"),4);
        // Leave a gap below VERIFY for the shared notice line.
        Status->SetRelativeLocation(FVector(5,0,-98));Status->SetWorldSize(3.f);
    }
}

AWiraPuzzleClue::AWiraPuzzleClue()
{
    PrimaryActorTick.bCanEverTick=false;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Board=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Board")); Board->SetupAttachment(RootComponent);
    SetupMesh(Board,LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),true);
    Board->SetRelativeScale3D(FVector(.03f,1.4f,.4f));
    Text=CreateDefaultSubobject<UTextRenderComponent>(TEXT("ClueText")); Text->SetupAttachment(RootComponent);
    SetupText(Text,4); Text->SetRelativeLocation(FVector(3,0,0));
}
void AWiraPuzzleClue::BeginPlay(){Super::BeginPlay();RefreshRoomStyle();}
void AWiraPuzzleClue::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform); ClueIndex=FMath::Clamp(ClueIndex,0,2);
    const FString Entry=IsValid(Station) && GetWorld() && GetWorld()->IsGameWorld()?Station->ClueLine(ClueIndex):TEXT("SESSION CLUE");
    Text->SetText(FText::FromString(Entry+TEXT("\n[LMB / E] Read record")));
    if(PaletteMaterial){WiraPuzzleVisuals::Skin(Board.Get(),PaletteMaterial,FLinearColor(.015f,.055f,.085f));Text->SetTextRenderColor(FColor(180,235,255));}
}
void AWiraPuzzleClue::RefreshRoomStyle(){OnConstruction(GetActorTransform());}
void AWiraPuzzleClue::SetDisplayActive(bool Active)
{
    if(Active && Station && !Display)Display=UWiraHoloDisplay::Mount(this,Station,ClueIndex);
    if(!Display)return;
    Text->SetHiddenInGame(true);
    Display->SetVisibility(Active);
    Display->SetComponentTickEnabled(Active);
    if(Active)Display->RequestRedraw();
}
FText AWiraPuzzleClue::GetInteractionPrompt_Implementation() const
{ return FText::FromString(IsValid(Station) && (Station->GuideState().Clues&(1u<<ClueIndex))?TEXT("[LMB / E] REVIEW RECORD"):TEXT("[LMB / E] READ RECORD")); }
void AWiraPuzzleClue::Interact_Implementation(AActor* Interactor)
{
    const auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode());
    if(Interactor!=UGameplayStatics::GetPlayerPawn(this,0) || !M || !M->IsGameplayActive()) return;
    if(IsValid(Station) && Station->CanReadRoomClue(Interactor)) Station->DiscoverClue(ClueIndex);
}
void AWiraExitTerminal::Configure(AActor* Console,const FVector& Face,const FVector& Out)
{
    Surface=Console;
    ScreenPoint=Face;
    // Only suppress the default cylinder on runtime adapters. Keep the authored BP screen intact.
    if(GetClass()==StaticClass())
    {
        VisualMesh->SetVisibility(false);
        VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    // The imported sloped display is recessed behind the front lip. Give it a
    // visibility-only target so interaction does not require hitting a narrow triangle.
    auto* Panel=NewObject<UBoxComponent>(this);
    AddInstanceComponent(Panel);
    Panel->SetGenerateOverlapEvents(false);
    Panel->SetCanEverAffectNavigation(false);
    Panel->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Panel->SetCollisionResponseToAllChannels(ECR_Ignore);
    Panel->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Panel->SetBoxExtent(FVector(42,68,52));
    Panel->SetWorldLocationAndRotation(Face-Out*36,Out.Rotation());
    Panel->RegisterComponent();
    StatusLamp=NewObject<UPointLightComponent>(this);
    AddInstanceComponent(StatusLamp.Get());
    StatusLamp->SetMobility(EComponentMobility::Movable);
    StatusLamp->SetCastShadows(false);
    StatusLamp->SetAttenuationRadius(210);
    StatusLamp->SetIntensity(GetClass()==StaticClass()?14000.f:2500.f);
    StatusLamp->SetWorldLocation(Face+Out*38+FVector(0,0,36));
    StatusLamp->RegisterComponent();
    StatusLabel=NewObject<UTextRenderComponent>(this);
    AddInstanceComponent(StatusLabel.Get());
    StatusLabel->SetHorizontalAlignment(EHTA_Center);
    StatusLabel->SetVerticalAlignment(EVRTA_TextCenter);
    StatusLabel->SetWorldSize(11);
    if(auto* Font=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Rooms06/M_WiraRoomText.M_WiraRoomText")))
        StatusLabel->SetTextMaterial(Font);
    StatusLabel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    StatusLabel->SetCastShadow(false);
    StatusLabel->SetWorldLocationAndRotation(Face+Out*4+FVector(0,0,36),Out.Rotation());
    StatusLabel->RegisterComponent();
}
void AWiraExitTerminal::ShowStatus(bool Visible)
{
    if(StatusLabel.IsValid())StatusLabel->SetVisibility(Visible);
}
void AWiraExitTerminal::SetUnlocked(bool Ready)
{
    bUnlocked=Ready;
    const FColor Color=Ready?FColor(45,255,125):FColor(255,55,45);
    StatusLamp->SetLightColor(FLinearColor::FromSRGBColor(Color));
    StatusLabel->SetTextRenderColor(Color);
    StatusLabel->SetText(FText::FromString(Ready?TEXT("READY"):TEXT("LOCKED")));
}
FText AWiraExitTerminal::GetInteractionPrompt_Implementation() const
{
    const auto* Mode=GetWorld()->GetAuthGameMode<AWiraGameMode>();
    if(Mode && Mode->CampaignStage()>0)
        return Mode->GetDeploymentTerminal()==this ? FText::FromString(TEXT("Access Deployment Terminal")) : FText::GetEmpty();
    return FText::FromString(TEXT("Upload evidence and proceed"));
}
void AWiraExitTerminal::Interact_Implementation(AActor* Interactor)
{
    if(Interactor!=UGameplayStatics::GetPlayerPawn(this,0)) return;
    auto* M=Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()); if(!M) return;
    if(M->CampaignStage()>0){M->AccessDeployment(this);return;}
    Super::Interact_Implementation(Interactor);
    M->TravelToNextLevel();
}
