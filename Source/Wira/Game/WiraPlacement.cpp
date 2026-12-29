#include "Game/WiraPlacement.h"
#include "Interaction/WiraFieldNode.h"
#include "Interaction/WiraPuzzleGateway.h"
#include "Interaction/WiraPuzzleStation.h"
#include "Interaction/WiraInteractables.h"
#include "Characters/WiraCharacter.h"
#include "Engine/TargetPoint.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Components/PointLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace WiraPlacement
{
namespace
{
const TCHAR* const Roles[]={TEXT("EvidenceMarker"),TEXT("GatewayMarker"),TEXT("ReturnMarker"),TEXT("RewardMarker"),TEXT("RestorationTarget")};
struct FPose
{
    FVector At;
    double Heading;
    explicit FPose(const AActor* Source):At(Source?Source->GetActorLocation():FVector::ZeroVector),
        Heading(Source?Source->GetActorRotation().Yaw:0){}
};
bool Clear(UWorld* W,FVector Floor,float Radius,float HalfHeight,const FCollisionQueryParams& Q)
{
    return !W->OverlapBlockingTestByChannel(Floor+FVector(0,0,HalfHeight+2),FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeCapsule(Radius,HalfHeight),Q)
        && !W->OverlapBlockingTestByChannel(Floor+FVector(0,0,178),FQuat::Identity,ECC_Camera,
        FCollisionShape::MakeSphere(14),Q);
}
bool Safe(UWorld* W,const FPose& Pose,int32 Role,const FCollisionQueryParams& Q,FVector& Approach)
{
    const auto* Capsule=GetDefault<AWiraCharacter>()->GetCapsuleComponent();
    const float H=Capsule->GetUnscaledCapsuleHalfHeight(),R=Capsule->GetUnscaledCapsuleRadius();
    const bool Ground=Role==1 || Role==2;
    const bool Evidence=Role==0;
    const FVector Target=Pose.At;
    for(int32 Attempt=0;Attempt<(Ground?1:Evidence?3:8);++Attempt)
    {
        const double Yaw=Pose.Heading+(Evidence?(Attempt==1?30:Attempt==2?-30:0):Attempt*45);
        const FVector Offset=Ground?FVector::ZeroVector:FRotator(0,Yaw,0).Vector()*85;
        FHitResult Floor;
        if(!W->LineTraceSingleByChannel(Floor,Target+Offset+FVector(0,0,Ground?28:35),
            Target+Offset-FVector(0,0,Ground?25:220),ECC_Pawn,Q) || Floor.ImpactNormal.Z<.72)continue;
        if(Ground && (Target.Z-Floor.ImpactPoint.Z< -1 || Target.Z-Floor.ImpactPoint.Z>12))continue;
        const FVector Base=Ground?Target:Floor.ImpactPoint;
        if(!Clear(W,Base,R,H,Q))continue;
        if(!Ground && (FVector::Dist(Base+FVector(0,0,H),Target)>150 ||
            W->LineTraceTestByChannel(Base+FVector(0,0,155),Target,ECC_Visibility,Q)))continue;
        Approach=Base;return true;
    }
    return false;
}
void CheckNav(AWiraFieldNode* Node,TArray<FVector> Points)
{
    UWorld* W=Node->GetWorld();
    auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(W);
    bool OK=Nav!=nullptr;
    for(auto Point:Points)
    {
        FNavLocation Projected;
        if(!Nav || !Nav->ProjectPointToNavigation(Point,Projected,FVector(65,65,100)))OK=false;
    }
    UE_LOG(LogTemp,Display,TEXT("WIRA_PLACEMENT id=%s navProjection=%s n=%d"),
        *Node->File.EvidenceID.ToString(),OK?TEXT("OK"):TEXT("REVIEW"),Points.Num());
}
}
void Apply(AWiraFieldNode* Node,UPointLightComponent* LocalLight,int32 Stage,int32 Index)
{
    auto* W=Node->GetWorld();
    auto* Door=Node->Gateway.Get();
    const bool Patrol=Stage==0 && Index==0;
    if(!Patrol && (!Door || !Door->Station || !Door->ReturnPoint || Door->Station->SessionGateway!=Door ||
        int32(Door->Station->PuzzleKind)!=Node->File.PuzzleIndex))return;
    auto* Item=Door?Door->Station->Reward.Get():nullptr;
    if(Stage==0 && !Patrol)
        for(TActorIterator<AWiraEvidencePickup> It(W);It;++It)
            if(It->GetCodexID()==TEXT("Training_01"))Item=*It;
    if(!Patrol && !IsValid(Item))return;
    if(!LocalLight)LocalLight=Cast<UPointLightComponent>(Node->GetDefaultSubobjectByName(TEXT("LocalIndicator")));
    if(!LocalLight)return;
    const auto& File=Node->File;
    const FString Name=FString::Printf(TEXT("WiraPlacement.%d.%d.%s.%s.%s.%d"),Stage,Index,*File.EvidenceID.ToString(),
        Item?*Item->GetCodexID().ToString():TEXT("Inspect"),*File.EnvironmentGroup.ToString(),File.PuzzleIndex);
    const FName Key(*Name);
    AActor* Actors[]={Node,Door,Door?Door->ReturnPoint.Get():nullptr,Item};
    FPose P[]={FPose(Node),FPose(Door),FPose(Actors[2]),FPose(Item),FPose(nullptr)};
    P[4].At=LocalLight->GetComponentLocation();
    ATargetPoint* Handles[5]={};
    ATargetPoint* Group=nullptr;
    bool Bad=false;
    for(TActorIterator<ATargetPoint> It(W);It;++It)
    {
        if(!It->ActorHasTag(Key))continue;
        if(It->ActorHasTag(TEXT("WiraGroup"))){Bad|=Group!=nullptr;Group=*It;continue;}
        int Matches=0;
        for(int I=0;I<5;++I)if(It->ActorHasTag(FName(Roles[I])))
        {
            ++Matches;
            Bad|=Handles[I]!=nullptr;
            Handles[I]=*It;
        }
        Bad|=Matches!=1;
    }
    const bool Has=Group || Handles[0] || Handles[1] || Handles[2] || Handles[3] || Handles[4];
    bool Audit=false;
#if WITH_DEV_AUTOMATION_TESTS
    Audit=FParse::Param(FCommandLine::Get(),TEXT("WiraPlacementAudit"));
    if(Audit)
    {
        FString Lines;
        for(int I=0;I<5;++I)if(I==4 || Actors[I])
            Lines+=FString::Printf(TEXT("%s\t%s\t%.5f\t%.5f\t%.5f\t%.5f\n"),*Name,Roles[I],P[I].At.X,P[I].At.Y,P[I].At.Z,P[I].Heading);
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("PlacementAudit");
        IFileManager::Get().MakeDirectory(*Dir,true);
        const FString Dest=Dir/FString::Printf(TEXT("%d.tsv"),Stage);
        if(!FFileHelper::SaveStringToFile(Lines,*Dest,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
            &IFileManager::Get(),Index?FILEWRITE_Append:0)){UE_LOG(LogTemp,Warning,TEXT("WIRA_PLACEMENT cannot export %s"),*Dest);}
    }
#endif
    if(!Has && !Audit)return;
    if(Has)
    {
        for(int I=0;I<5;++I)
        {
            if(I!=4 && !Actors[I]){Bad|=Handles[I]!=nullptr;continue;}
            if(!Group || !Handles[I] || Handles[I]->GetAttachParentActor()!=Group){Bad=true;continue;}
            P[I]=FPose(Handles[I]);
            Bad|=P[I].At.ContainsNaN();
        }
        if(Bad){UE_LOG(LogTemp,Warning,TEXT("WIRA_PLACEMENT incomplete/duplicate %s, retaining defaults"),*Name);return;}
    }
    FCollisionQueryParams Q(SCENE_QUERY_STAT(WiraMarker),false,Node);
    for(auto* A:Actors)if(A)Q.AddIgnoredActor(A);
    if(auto* PC=W->GetFirstPlayerController();PC && PC->GetPawn())Q.AddIgnoredActor(PC->GetPawn());
    TArray<FVector> Approaches;
    for(int I=0;I<4;++I)
    {
        if(!Actors[I])continue;
        FVector Stand;
        const bool OK=Safe(W,P[I],I,Q,Stand);
        if(OK)Approaches.Add(Stand);
        const bool Edited=!P[I].At.Equals(Actors[I]->GetActorLocation(),.1) ||
            !FMath::IsNearlyZero(FRotator::NormalizeAxis(P[I].Heading-Actors[I]->GetActorRotation().Yaw),.01);
        if(!OK && Edited)Bad=true;
        UE_LOG(LogTemp,Display,TEXT("WIRA_PLACEMENT %s %s clearance=%s edit=%d"),*Name,Roles[I],OK?TEXT("OK"):TEXT("REVIEW"),int(Edited));
    }
    if(!Patrol && FVector::Dist2D(P[1].At,P[2].At)<190 &&
        (!P[1].At.Equals(Door->GetActorLocation(),.1) || !P[2].At.Equals(Actors[2]->GetActorLocation(),.1)))Bad=true;
    if(Bad){UE_LOG(LogTemp,Warning,TEXT("WIRA_PLACEMENT unsafe group %s, retaining defaults"),*Name);return;}
    if(Has)
    {
        for(int I=0;I<4;++I)if(Actors[I])
        {
            auto* A=Actors[I];
            auto R=A->GetActorRotation();R.Yaw=P[I].Heading;
            if(!P[I].At.Equals(A->GetActorLocation(),.1) || !R.Equals(A->GetActorRotation(),.01))
                A->SetActorLocationAndRotation(P[I].At,R);
        }
        LocalLight->SetWorldLocation(P[4].At);
        UE_LOG(LogTemp,Display,TEXT("WIRA_PLACEMENT bound %s"),*Name);
    }
    FTimerHandle Later;
    W->GetTimerManager().SetTimer(Later,FTimerDelegate::CreateWeakLambda(Node,[Node,Approaches](){CheckNav(Node,Approaches);}),3.f,false);
}
}
