#include "UI/WiraRoomHUD.h"
#include "Characters/WiraVRCharacter.h"
#include "UI/WiraAssistDisplay.h"
#include "Interaction/WiraPuzzleGateway.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Interaction/WiraPuzzleRoom.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"
#include "Game/WiraGameMode.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
void UWiraRoomHUD::SetGateway(AWiraPuzzleGateway* Value){Gateway=Value;}
TSharedRef<SWidget> UWiraRoomHUD::RebuildWidget()
{
    if(!WidgetTree)WidgetTree=NewObject<UWidgetTree>(this,TEXT("WidgetTree"));
    SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Root=WidgetTree->ConstructWidget<UOverlay>();WidgetTree->RootWidget=Root;
    auto Text=[this](const FString& Value,int Size,FLinearColor Color)
    {
        auto* T=WidgetTree->ConstructWidget<UTextBlock>();T->SetText(FText::FromString(Value));
        FSlateFontInfo Font=T->GetFont();Font.Size=Size;T->SetFont(Font);T->SetColorAndOpacity(FSlateColor(Color));
        T->SetJustification(ETextJustify::Center);return T;
    };
    auto* Header=WidgetTree->ConstructWidget<UBorder>();Header->SetBrushColor(FLinearColor(.008f,.016f,.035f,.94f));Header->SetPadding(FMargin(20,7));
    auto* HeaderOverlaySlot=Root->AddChildToOverlay(Header);HeaderOverlaySlot->SetHorizontalAlignment(HAlign_Center);HeaderOverlaySlot->SetVerticalAlignment(VAlign_Top);HeaderOverlaySlot->SetPadding(FMargin(16,7));
    auto* Column=WidgetTree->ConstructWidget<UVerticalBox>();Header->SetContent(Column);
    Title=Text(TEXT("MISSION CHAMBER"),21,FLinearColor(.9f,.95f,1.f));Column->AddChildToVerticalBox(Title.Get());
    GoalLine=Text(TEXT(""),16,FLinearColor(.2f,.9f,1.f));GoalLine->SetAutoWrapText(true);
    auto* GoalWidth=WidgetTree->ConstructWidget<USizeBox>();GoalWidth->SetWidthOverride(760);GoalWidth->SetContent(GoalLine.Get());Column->AddChildToVerticalBox(GoalWidth);
    MechanicLine=Text(TEXT(""),13,FLinearColor(.82f,.88f,.95f));MechanicLine->SetAutoWrapText(true);
    auto* MechanicWidth=WidgetTree->ConstructWidget<USizeBox>();MechanicWidth->SetWidthOverride(760);MechanicWidth->SetContent(MechanicLine.Get());Column->AddChildToVerticalBox(MechanicWidth);
    Status=Text(TEXT(""),14,FLinearColor(.82f,.88f,.95f));Status->SetAutoWrapText(true);
    auto* StatusWidth=WidgetTree->ConstructWidget<USizeBox>();StatusWidth->SetWidthOverride(760);StatusWidth->SetContent(Status.Get());Column->AddChildToVerticalBox(StatusWidth);
    auto* Cross=Text(TEXT("+"),20,FLinearColor(.25f,.9f,1));auto* CrossSlot=Root->AddChildToOverlay(Cross);CrossSlot->SetHorizontalAlignment(HAlign_Center);CrossSlot->SetVerticalAlignment(VAlign_Center);
    auto* Footer=WidgetTree->ConstructWidget<UBorder>();Footer->SetBrushColor(FLinearColor(.008f,.016f,.035f,.94f));Footer->SetPadding(FMargin(28,12));
    auto* Lower=WidgetTree->ConstructWidget<UVerticalBox>();Footer->SetContent(Lower);
    HintLine=Text(TEXT(""),14,FLinearColor(1.f,.76f,.25f));HintLine->SetAutoWrapText(true);
    auto* HintWidth=WidgetTree->ConstructWidget<USizeBox>();HintWidth->SetWidthOverride(760);HintWidth->SetContent(HintLine.Get());Lower->AddChildToVerticalBox(HintWidth);
    const bool XR=Cast<AWiraVRCharacter>(GetOwningPlayerPawn())!=nullptr;
    if(XR)Cross->SetVisibility(ESlateVisibility::Collapsed);
    Lower->AddChildToVerticalBox(Text(XR?TEXT("RIGHT TRIGGER   SELECT     /     X  HINT     /     B  RETURN"):TEXT("WASD MOVE    MOUSE AIM    LMB / E USE    H HINT  /  RIGHT WALL    Q RETURN"),14,FLinearColor(.8f,.92f,1)));
    auto* Bottom=Root->AddChildToOverlay(Footer);Bottom->SetHorizontalAlignment(HAlign_Center);Bottom->SetVerticalAlignment(VAlign_Bottom);Bottom->SetPadding(FMargin(16,8));
    return Super::RebuildWidget();
}
void UWiraRoomHUD::NativeTick(const FGeometry& Geometry,float Delta)
{
    Super::NativeTick(Geometry,Delta);
    auto* M=GetWorld()?Cast<AWiraGameMode>(GetWorld()->GetAuthGameMode()):nullptr;
    SetRenderOpacity(M&&M->IsGameplayActive()?1.f:0.f);
    if(!M||!M->IsGameplayActive()||UGameplayStatics::IsGamePaused(this)||!Gateway.IsValid()||!Title||!Status||!GoalLine||!MechanicLine||!HintLine) return;
    if(!Gateway->IsInsideFor(GetOwningPlayerPawn())) return;

    AWiraPuzzleStation* ConsoleActor=Gateway->Station.Get();
    if(!IsValid(ConsoleActor)) return;
    const WiraPuzzleRules::State& Snapshot=ConsoleActor->GuideState();
    const bool Focused=ConsoleActor->HasDisplay() && (ConsoleActor->FocusedKey()!=INDEX_NONE || ConsoleActor->FocusedSign!=INDEX_NONE);
    const bool bChanged=!bStarted||SeenRevision!=ConsoleActor->GuideRevision();
    if(bChanged)
    {
        Title->SetText(Gateway->GetVisitTitle());
        Guide=WiraGuidance::Read(static_cast<int>(ConsoleActor->PuzzleKind),Snapshot);
        GoalLine->SetText(FText::FromString(Snapshot.Solved ?
            FString(UWiraAssistDisplay::ResultName(int32(ConsoleActor->PuzzleKind))) : FString(UTF8_TO_TCHAR(Guide.Goal.c_str()))));
        MechanicLine->SetText(FText::FromString(UTF8_TO_TCHAR(WiraGuidance::Mechanic(static_cast<int>(ConsoleActor->PuzzleKind)).c_str())));
        MechanicLine->SetVisibility(Snapshot.Solved?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
        SeenRevision=ConsoleActor->GuideRevision();
        FeedbackLeft=bStarted?3.f:0.f;
        Status->SetText(bStarted?Gateway->GetVisitStatus():FText::FromString(TEXT("Move around the room and aim at the highlighted controls.")));
        bStarted=true;
    }

    if(!Snapshot.Solved&&!Snapshot.Codex.Playing&&Delta>0.f) GuideClock.Advance(Guide.Score,Delta);
    const bool Requested=bHelp&&!Snapshot.Solved&&!Snapshot.Codex.Playing;
    if(Requested) GuideClock.Help();
    bHelp=false;

    FeedbackLeft-=Delta;
    DirectionDelay-=Delta;
    if(!Snapshot.Solved&&FeedbackLeft<=0.f&&(bChanged||DirectionDelay<=0.f))
    {
        DirectionDelay=.15f;
        AActor* Destination=ConsoleActor;
        const TCHAR* TargetLabel=TEXT("CONSOLE");
        if(ConsoleActor->PuzzleKind==EWiraPuzzleKind::CodeLock&&Snapshot.Clues!=7&&IsValid(Gateway->Room.Get()))
        {
            const int Wanted=!(Snapshot.Clues&1)?0:!(Snapshot.Clues&2)?1:2;
            Destination=nullptr;
            for(const auto& Sign:Gateway->Room->Clues)
            {
                if(IsValid(Sign.Get())&&Sign->ClueIndex==Wanted)
                {
                    Destination=Sign.Get();
                    TargetLabel=Wanted==0?TEXT("STALL SIGN"):Wanted==1?TEXT("STAFF SIGN"):TEXT("CRATES SIGN");
                    break;
                }
            }
        }
        auto* OwnerPC=GetOwningPlayer();
        if(OwnerPC&&Destination)
        {
            FVector Eye;FRotator View;
            OwnerPC->GetPlayerViewPoint(Eye,View);
            const FVector Offset=Destination->GetActorLocation()-Eye;
            const double Angle=FRotator::NormalizeAxis(Offset.Rotation().Yaw-View.Yaw);
            const double Metres=Offset.Size2D()/100.0;
            const TCHAR* Turn=FMath::Abs(Angle)>140.0?TEXT("Turn around"):
                Angle>24.0?TEXT("Turn right"):Angle< -24.0?TEXT("Turn left"):
                Metres>1.3?TEXT("Move closer"):TEXT("Aim and press LMB or E");
            if(Destination==ConsoleActor&&Metres<1.3&&FMath::Abs(Angle)<80.0) Turn=TEXT("Move closer or aim at a control");
            Status->SetText(FText::FromString(FString::Printf(TEXT("%s  /  %.1f m  /  %s"),TargetLabel,Metres,Turn)));
        }
        else Status->SetText(FText::FromString(TEXT("Unread clue sign is not linked. Check around the room or return to the console.")));
    }

    const int32 Tier=Snapshot.Solved||Snapshot.Codex.Playing?0:GuideClock.Tier();
    if(!Snapshot.Solved && (Tier!=LastTier || Requested) && IsValid(Gateway->Room))
        Gateway->Room->SetAssistTier(Tier,Requested);
    if(Focused && !Snapshot.Solved)
    {
        Status->SetText(FText::FromString(FeedbackLeft>1.85f?
            ConsoleActor->GetRoomNotice().ToString():ConsoleActor->ControlVerb()));
        DirectionDelay=0.f;
    }
    MechanicLine->SetVisibility(Focused || Snapshot.Solved?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
    Status->SetColorAndOpacity(FSlateColor(FeedbackLeft>1.85f && ConsoleActor->bStrokeRejected?
        FLinearColor(1.f,.25f,.18f):FLinearColor(.8f,.92f,1.f)));
    if(bChanged||Tier!=LastTier)
    {
        LastTier=Tier;
        FString Line;
        if(Tier==1) Line=FString(TEXT("HINT  /  "))+UTF8_TO_TCHAR(Guide.Tip.c_str());
        else if(Tier==2) Line=FString(TEXT("NEXT  /  "))+UTF8_TO_TCHAR(Guide.Step.c_str());
        else if(Tier==3)
        {
            Line=FString(TEXT("MORE  /  "))+UTF8_TO_TCHAR(Guide.Step.c_str());
            Line+=TEXT("\n");
            Line+=UTF8_TO_TCHAR(WiraGuidance::AdditionalHelp(static_cast<int>(ConsoleActor->PuzzleKind),Snapshot).c_str());
        }
        HintLine->SetText(FText::FromString(Line));
        HintLine->SetVisibility(Tier?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
        if(Snapshot.Solved) Status->SetText(FText::FromString(Gateway->Station && Gateway->Station->IsTrainingExercise()?TEXT("UPLINK RESTORED  /  Returning to training  /  [Q] Skip"):TEXT("Returning to the city  /  [Q] Skip  /  Collect the reward beside the pad.")));
    }
    if(Cast<AWiraVRCharacter>(GetOwningPlayerPawn()))
        for(auto* Line:{GoalLine.Get(),MechanicLine.Get(),HintLine.Get(),Status.Get()})
        {
            const auto Old=Line->GetText().ToString();
            auto New=AWiraVRCharacter::Instructions(Old);
            if(Old!=New)Line->SetText(FText::FromString(New));
        }
}
