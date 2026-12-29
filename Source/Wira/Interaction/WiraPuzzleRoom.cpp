#include "Interaction/WiraPuzzleRoom.h"
#include "Interaction/WiraFoundry.h"
#include "UI/WiraAssistDisplay.h"
#include "Components/WidgetComponent.h"
#include "Components/PointLightComponent.h"
#include "Game/WiraMedia.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Interaction/WiraPuzzleVisuals.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
AWiraPuzzleRoom::AWiraPuzzleRoom()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    int32 Index=0;
    auto Box=[this,Cube,&Index](FVector Location,FVector Size,bool Trim,bool Solid)
    {
        auto* C=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Shell%d"),Index++));C->SetupAttachment(RootComponent);
        C->SetStaticMesh(Cube);C->SetRelativeLocation(Location);C->SetRelativeScale3D(Size/100.f);
        C->SetCollisionEnabled(Solid?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
        C->SetCollisionResponseToAllChannels(ECR_Block);C->SetCanEverAffectNavigation(false);C->SetCastShadow(false);
        if(Trim)Trims.Add(C);else Surfaces.Add(C);
    };
    Box(FVector(0,0,-15),FVector(1300,1400,30),false,true);
    Box(FVector(0,0,500),FVector(1300,1400,30),false,true);
    Box(FVector(640,0,250),FVector(30,1400,500),false,true);
    Box(FVector(-640,0,250),FVector(30,1400,500),false,true);
    Box(FVector(0,690,250),FVector(1300,30,500),false,true);
    Box(FVector(0,-690,250),FVector(1300,30,500),false,true);
    for(int Side:{-1,1})
    {
        Box(FVector(0,Side*600,2),FVector(1180,5,3),true,false);
        Box(FVector(Side*580,0,2),FVector(5,1200,3),true,false);
        Box(FVector(0,Side*670,420),FVector(1200,4,5),true,false);
        for(int X:{-500,-250,0,250,500})
        {
            Box(FVector(X,Side*670,220),FVector(6,8,300),true,false);
            Box(FVector(X,Side*675,220),FVector(180,8,260),false,false);
        }
    }
    Box(FVector(345,0,8),FVector(150,330,16),false,true);
    Box(FVector(265,0,10),FVector(5,330,5),true,false);
    Heading=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Heading"));Heading->SetupAttachment(RootComponent);
    WiraPuzzleVisuals::Text(Heading,20);Heading->SetRelativeLocation(FVector(610,0,370));Heading->SetRelativeRotation(FRotator(0,180,0));
    Footer=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Footer"));Footer->SetupAttachment(RootComponent);
    WiraPuzzleVisuals::Text(Footer,9);Footer->SetRelativeLocation(FVector(605,0,310));Footer->SetRelativeRotation(FRotator(0,180,0));
    Footer->SetText(FText::FromString(TEXT("WIRA / SECURE SIMULATION\n[LMB / E] OPERATE   -   [Q] RETURN TO CITY")));
}
void AWiraPuzzleRoom::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);Heading->SetText(RoomTitle);
    for(int I=0;I<Surfaces.Num();++I)WiraPuzzleVisuals::Skin(Surfaces[I].Get(),PaletteMaterial,I==0?FLinearColor(.032f,.052f,.08f):FLinearColor(.012f,.022f,.042f));
    for(auto& C:Trims)WiraPuzzleVisuals::Skin(C.Get(),PaletteMaterial,WiraPuzzleVisuals::Accent(CollectionStage)*1.8f);
}
void AWiraPuzzleRoom::BeginPlay(){Super::BeginPlay();OnConstruction(GetActorTransform());SetVisitVisible(false);}
void AWiraPuzzleRoom::SetVisitVisible(bool Visible)
{
    if(Visible && bUseChamberKit && IsValid(Station) && !AssistWall)InstallKit();
    if(AssistWall)
    {
        AssistWall->SetVisibility(Visible);
        AssistWall->SetComponentTickEnabled(Visible);
        if(Visible)
        {
            CurrentTier=GreenCount=0;
            Restored=false;
            Diagram->Present(Station,0);
            AssistWall->RequestRedraw();
        }
    }
    SetActorHiddenInGame(!Visible);SetActorEnableCollision(Visible);
    if(IsValid(Station)){Station->SetDisplayActive(Visible);Station->SetActorHiddenInGame(!Visible);Station->SetActorEnableCollision(Visible);}
    for(auto& Clue:Clues)if(IsValid(Clue)){Clue->SetDisplayActive(Visible);Clue->SetActorHiddenInGame(!Visible);Clue->SetActorEnableCollision(Visible);}
}
void AWiraPuzzleRoom::InstallKit()
{
    const int32 Kind=int32(Station->PuzzleKind);
    auto* Wall=WiraFoundry::Mesh(TEXT("Bulkhead"));
    auto* Rib=WiraFoundry::Mesh(TEXT("LoadRib"));
    auto* Trunk=WiraFoundry::Mesh(TEXT("ServiceTrunk"));
    auto* Deck=WiraFoundry::Mesh(TEXT("DeckPlate"));
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    const FLinearColor Ice(.026,.56,.78), Amber(.94,.34,.04);
    // Everything here rides the local room basis. Collision remains on Shell and the station.
    auto Fit=[&](UStaticMesh* M,FVector At,float Yaw,FVector Scale=FVector::OneVector)
    {
        return WiraFoundry::Attach(this,RootComponent,M,At,FRotator(0,Yaw,0),Scale);
    };
    auto Rail=[&](FVector At,FVector Size,float Yaw,FLinearColor Tint)
    {
        auto* C=Fit(Cube,At,Yaw,Size/100.);
        WiraPuzzleVisuals::Skin(C,PaletteMaterial,Tint);
        return C;
    };
    for(auto& Old:Trims)Old->SetVisibility(false);
    for(int Side=0;Side<4;++Side)
    {
        const float Angle=Side*90.f;
        const FRotator Face(0,Angle,0);
        const float Depth=(Side%2)?661.f:612.f;
        const double Scale=(Side%2)?1.:1.08;
        auto Local=[&](double X,double Y,double Z){return Face.RotateVector(FVector(X-Depth,Y*Scale,Z));};
        for(int I=-2;I<=2;++I)
        {
            const float Y=240*I;
            Fit(Wall,Local(0,Y,0),Angle,FVector(1,Scale,1));
            Fit(Trunk,Local(11,Y,412),Angle,FVector(1,Scale,1));
            Rail(Local(16,Y,92),{5,158*Scale,2.5},Angle,Ice*.53f);
            Rail(Local(8,Y,383),{8,164*Scale,6},Angle,Ice);
            if(I!=2)Fit(Rib,Local(8,Y+120,0),Angle);
        }
    }
    for(int I=-2;I<=2;++I)for(int J=-2;J<=2;++J)
    {
        Fit(Deck,FVector(242*I,265*J,-1.2),0,FVector(1.025,1.11,1));
        auto* Ceiling=Fit(Deck,FVector(242*I,265*J,474),0,FVector(1.025,1.11,1));
        Ceiling->SetRelativeRotation(FRotator(0,0,180));
    }
    auto* Yoke=Fit(WiraFoundry::Mesh(TEXT("ConsoleYoke")),GetActorTransform().InverseTransformPosition(Station->GetActorLocation()),
        Station->GetActorRotation().Yaw-GetActorRotation().Yaw);
    Yoke->SetCastShadow(false);
    const bool Plant=Kind==3 || Kind==5;
    auto* Rack=WiraFoundry::Mesh(Plant?TEXT("Manifold"):TEXT("ArchiveRack"));
    for(int S:{-1,1})
    {
        Fit(Rack,FVector(560,S*356,164),180);
        Rail({558,S*356.,303},{16,151,6},180,Amber);
        Rail({0,S*260.,458},{953,38,13},0,FLinearColor(.02,.036,.046));
        for(int X:{-370,-185,0,185,370})
        {
            Rail({double(X),S*260.,450},{162,18,3},0,FLinearColor(.64,.87,1.12));
            Rail({double(X),S*251.,1.9},{110,3,1},0,Ice*.55f);
        }
        Fit(Rack,{-380.,S*595.,159},-S*90);
        // Local fill for the bevels. Hidden with the room, no shadows.
        auto* Light=NewObject<UPointLightComponent>(this);
        AddInstanceComponent(Light);
        Light->SetupAttachment(RootComponent);
        Light->SetRelativeLocation({115,S*263.,337});
        Light->SetCastShadows(false);
        Light->SetAttenuationRadius(799);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetIntensity(720);
        Light->SetLightColor(S<0?FLinearColor(1,.66,.4):FLinearColor(.55,.82,1));
        Light->RegisterComponent();
    }
    // A row of relays carries power from the station into the bay after validation.
    for(int I=0;I<16;++I)
        Indicators.Add(Rail({575.,(I-7.5)*28.,296.},{6,23,8},0,I==0?Amber:Ice*.24f));
    Heading->SetRelativeLocation({572,0,365});
    Heading->SetText(RoomTitle);
    Footer->SetRelativeLocation({573,0,323});
    Footer->SetText(FText::FromString(FString(UWiraAssistDisplay::SectionName(Kind))+TEXT("   /   [H] RIGHT WALL")));
    Footer->SetTextRenderColor(FColor(255,181,74));
    Fit(WiraFoundry::Mesh(TEXT("AssistFrame")),AssistLocation,-90);
    Rail(AssistLocation+FVector(0,8,0),{5,560,256},-90,FLinearColor(.003,.009,.015));
    AssistWall=NewObject<UWidgetComponent>(this);
    AddInstanceComponent(AssistWall);
    AssistWall->SetupAttachment(RootComponent);
    AssistWall->SetRelativeLocationAndRotation(AssistLocation+FVector(0,-4,0),FRotator(0,-90,0));
    AssistWall->SetRelativeScale3D(FVector(.45));
    AssistWall->SetWidgetSpace(EWidgetSpace::World);
    AssistWall->SetDrawSize(FVector2D(1200,540));
    AssistWall->SetRedrawTime(.05f);
    // Prepare the first frame before the officer turns. SetVisitVisible stops ticks on exit.
    AssistWall->SetTickWhenOffscreen(true);
    AssistWall->SetWindowFocusable(false);
    AssistWall->SetGenerateOverlapEvents(false);
    AssistWall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    AssistWall->SetCanEverAffectNavigation(false);
    AssistWall->SetCastShadow(false);
    AssistWall->SetBlendMode(EWidgetBlendMode::Opaque);
    // Use the room's exposure convention without changing city post-processing.
    if(auto* Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Wira/Campaign/Foundry/M_AssistGlass.M_AssistGlass")))
        AssistWall->SetMaterial(0,Glass);
    Diagram=CreateWidget<UWiraAssistDisplay>(GetWorld(),UWiraAssistDisplay::StaticClass());
    AssistWall->SetWidget(Diagram);
    AssistWall->RegisterComponent();
}
void AWiraPuzzleRoom::SetAssistTier(int32 Tier,bool Manual)
{
    if(!Diagram || Restored || !Station || IsHidden())return;
    if(CurrentTier==Tier && !Manual)return;
    CurrentTier=Tier;
    Diagram->Present(Station,Tier);
    AssistWall->RequestRedraw();
    if(Manual)WiraMedia::Play(this,Tier==1?TEXT("sfx_ui_pause_open"):TEXT("sfx_ui_click"),CueVolume);
}
void AWiraPuzzleRoom::RestoreDisplay(float Elapsed)
{
    if(!Diagram || !Station)return;
    const FLinearColor Green(.045,1,.43);
    if(!Restored)
    {
        Restored=true;
        Footer->SetText(FText::FromString(UWiraAssistDisplay::ResultName(int32(Station->PuzzleKind))));
        Footer->SetTextRenderColor(FColor(55,255,151));
        Heading->SetTextRenderColor(FColor(116,255,187));
        Diagram->Present(Station,4);
        AssistWall->RequestRedraw();
        WiraMedia::Play(this,TEXT("sfx_arrest_chime"),CueVolume*.74f);
    }
    while(GreenCount<Indicators.Num() && Elapsed>=GreenCount*.065f)
        WiraPuzzleVisuals::Skin(Indicators[GreenCount++],PaletteMaterial,Green);
}
bool AWiraPuzzleRoom::IsBuildAreaClear() const
{
    if(!GetWorld())return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WiraRoomClear),false,this);
    return !GetWorld()->OverlapBlockingTestByChannel(GetActorTransform().TransformPosition(FVector(0,0,250)),GetActorQuat(),ECC_Pawn,FCollisionShape::MakeBox(FVector(680,730,270)),Params);
}
FVector AWiraPuzzleRoom::SpawnLocation(float HalfHeight) const
{return GetActorTransform().TransformPosition(FVector(80,0,HalfHeight+5));}

void AWiraPuzzleRoom::RefreshAppearance(){OnConstruction(GetActorTransform());}
void AWiraPuzzleRoom::SetPersistentActor(AActor* Actor,bool Persistent)
{
#if WITH_EDITOR
    if(IsValid(Actor))Actor->SetIsSpatiallyLoaded(!Persistent);
#endif
}
bool AWiraPuzzleRoom::IsPartitionedWorld() const{return GetWorld()&&GetWorld()->GetWorldPartition();}
