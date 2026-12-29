#if WITH_EDITOR
#include "CoreMinimal.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

namespace WiraTakes
{
static bool Bake(const FString& File)
{
    const FString Name=FPaths::GetBaseFilename(File);
    const FString PackageName=TEXT("/Game/Wira/Campaign/Combat/Takes/")+Name;
    if(!Name.StartsWith(TEXT("A_")) || !FPackageName::IsValidLongPackageName(PackageName))return false;
    const bool Update=FPackageName::DoesPackageExist(PackageName);
    const bool VisualRefresh=Name.StartsWith(TEXT("A_Vis_")) && FParse::Param(FCommandLine::Get(),TEXT("WiraVisual")) && FParse::Param(FCommandLine::Get(),TEXT("WiraRefineKeys"));
    if(Update && !VisualRefresh && !(Name.StartsWith(TEXT("A_Lib_")) && FParse::Param(FCommandLine::Get(),TEXT("WiraLibrary"))
        && FParse::Param(FCommandLine::Get(),TEXT("WiraRefineKeys"))))return true;
    TArray<FString> Rows,Names;
    if(!FFileHelper::LoadFileToStringArray(Rows,*File) || Rows.Num()<7 || !Rows[0].StartsWith(TEXT("/Game/Wira/Campaign/")))return false;
    USkeletalMesh* Body=LoadObject<USkeletalMesh>(nullptr,*Rows[0]);
    if(!Body || !Body->GetSkeleton())return false;
    const auto& Ref=Body->GetRefSkeleton();
    Rows[1].ParseIntoArrayWS(Names);
    if(Names.Num()!=Ref.GetNum())return false;
    for(int32 I=0;I<Names.Num();++I)if(Ref.GetBoneName(I)!=FName(*Names[I]))return false;
    TArray<float> Times;
    TArray<TArray<FTransform>> Poses;
    for(int32 J=2;J<Rows.Num();++J)
    {
        TArray<FString> Values;Rows[J].ParseIntoArrayWS(Values);
        if(Values.Num()!=Names.Num()*10+1)return false;
        auto V=[&](int32 I){return FCString::Atod(*Values[I]);};
        if(!Times.IsEmpty() && V(0)<=Times.Last())continue;
        Times.Add(V(0));auto& Pose=Poses.AddDefaulted_GetRef();
        for(int32 I=1;I<Values.Num();I+=10)
        {
            FTransform Key(FQuat(V(I+3),V(I+4),V(I+5),V(I+6)).GetNormalized(),FVector(V(I),V(I+1),V(I+2)),FVector(V(I+7),V(I+8),V(I+9)));
            if(Key.ContainsNaN())return false;
            Pose.Add(Key);
        }
    }
    if(Times.Num()<5 || Times.Last()<.12f)return false;
    bool Changed=false;
    for(auto& Pose:Poses)for(int I=0;I<Names.Num();++I)if(!Pose[I].Equals(Poses[0][I],.02f))Changed=true;
    if(!Changed)return false;
    const int32 Frames=FMath::Max(4,FMath::RoundToInt(Times.Last()*30));
    UAnimSequence* Sequence=Update?LoadObject<UAnimSequence>(nullptr,*(PackageName+TEXT(".")+Name)):
        NewObject<UAnimSequence>(CreatePackage(*PackageName),FName(*Name),RF_Public|RF_Standalone);
    if(!Sequence)return false;
    UPackage* Package=Sequence->GetOutermost();
    if(Update)
    {
        if(Sequence->GetSkeleton()!=Body->GetSkeleton() || FMath::Abs(Sequence->GetPlayLength()-Frames/30.f)>.001f)return false;
        Sequence->WaitOnExistingCompression();
    }
    else Sequence->SetSkeleton(Body->GetSkeleton());
    auto& Edit=Sequence->GetController();
    if(!Update)
    {
        Edit.InitializeModel();
        Sequence->SetPreviewMesh(Body);
    }
    Edit.OpenBracket(FText::FromString(TEXT("Wira FK performance")),false);
    if(!Update)
    {
        Edit.SetFrameRate(FFrameRate(30,1),false);
        Edit.SetNumberOfFrames(FFrameNumber(Frames),false);
    }
    bool Valid=true;
    for(int I=0;I<Names.Num();++I)
    {
        TArray<FVector3f> Positions,Scales;TArray<FQuat4f> Rotations;
        int B=1;
        for(int K=0;K<=Frames;++K)
        {
            const float T=Times.Last()*K/Frames;
            while(B<Times.Num()-1 && Times[B]<T)++B;
            FTransform Value;
            Value.Blend(Poses[B-1][I],Poses[B][I],FMath::Clamp((T-Times[B-1])/(Times[B]-Times[B-1]),0.f,1.f));
            Positions.Add(FVector3f(Value.GetLocation()));Scales.Add(FVector3f(Value.GetScale3D()));Rotations.Add(FQuat4f(Value.GetRotation()));
        }
        if(!Update && !Edit.AddBoneCurve(Ref.GetBoneName(I),false)){Valid=false;break;}
        Valid&=Edit.SetBoneTrackKeys(Ref.GetBoneName(I),Positions,Rotations,Scales,false);
    }
    if(!Update)Edit.NotifyPopulated();
    Edit.CloseBracket(false);
    if(!Valid || Sequence->GetPlayLength()<=0)return false;
    const FString Path=FPackageName::LongPackageNameToFilename(PackageName,FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;Args.TopLevelFlags=RF_Public|RF_Standalone;
    const bool Saved=UPackage::SavePackage(Package,Sequence,*Path,Args);
    if(Saved)UE_LOG(LogTemp,Display,TEXT("RIG_BAKE %s frames=%d seconds=%.3f"),*Name,Frames,Sequence->GetPlayLength());
    return Saved;
}
static void ExportRigs()
{
    const bool Visual=FParse::Param(FCommandLine::Get(),TEXT("WiraVisual"));
    const FString Folder=FPaths::ProjectSavedDir()/(Visual?TEXT("Visual/Rigs"):TEXT("Finale/Rigs"));
    IFileManager::Get().MakeDirectory(*Folder,true);
    for(const FString Tag:{TEXT("Hero"),TEXT("Guard"),TEXT("Cable"),TEXT("Rover"),TEXT("VIP"),TEXT("MatRempit"),TEXT("Visor")})
    {
        if(Visual != (Tag==TEXT("Visor")))continue;
        FString Stem=Tag==TEXT("MatRempit")?TEXT("Characters/MatRempit/"):TEXT("Combat/");
        const FString Path=FString(TEXT("/Game/Wira/Campaign/"))+Stem+TEXT("SK_")+Tag+TEXT(".SK_")+Tag;
        auto* Body=LoadObject<USkeletalMesh>(nullptr,*Path);
        if(!Body){UE_LOG(LogTemp,Error,TEXT("Missing %s"),*Path);continue;}
        const auto& R=Body->GetRefSkeleton();
        FString Out=Path+TEXT("\n");
        for(int32 I=0;I<R.GetNum();++I)
        {
            const auto& T=R.GetRefBonePose()[I];
            const auto L=T.GetLocation(),S=T.GetScale3D();
            const auto Q=T.GetRotation();
            Out+=FString::Printf(TEXT("%s %d %.8f %.8f %.8f %.9f %.9f %.9f %.9f %.8f %.8f %.8f\n"),*R.GetBoneName(I).ToString(),R.GetParentIndex(I),L.X,L.Y,L.Z,Q.X,Q.Y,Q.Z,Q.W,S.X,S.Y,S.Z);
        }
        FFileHelper::SaveStringToFile(Out,*(Folder/(Tag+TEXT(".txt"))),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UE_LOG(LogTemp,Display,TEXT("RIG_EXPORT %s %d"),*Tag,R.GetNum());
    }
}
static void BakePerformances()
{
    TArray<FString> Files;
    const bool Visual=FParse::Param(FCommandLine::Get(),TEXT("WiraVisual"));
    const bool Library=FParse::Param(FCommandLine::Get(),TEXT("WiraLibrary"));
    const bool Refine=Library && FParse::Param(FCommandLine::Get(),TEXT("WiraRefineKeys"));
    const FString Folder=FPaths::ProjectSavedDir()/(Visual?TEXT("Visual/Keys"):Refine?TEXT("Library/Refine"):Library?TEXT("Library/Keys"):TEXT("Finale/Keys"));
    IFileManager::Get().FindFiles(Files,*(Folder/(Visual?TEXT("A_Vis_*.txt"):Library?TEXT("A_Lib_*.txt"):TEXT("A_Fin_*.txt"))),true,false);
    if(Files.IsEmpty()){UE_LOG(LogTemp,Error,TEXT("No takes under %s"),*Folder);return;}
    for(const FString& File:Files)
    {
        if(!Bake(Folder/File)){UE_LOG(LogTemp,Error,TEXT("Rejected %s"),*File);return;}
        const FString Name=FPaths::GetBaseFilename(File);
        const FString Stem=TEXT("/Game/Wira/Campaign/Combat/Takes/");
        const FString PackageName=Stem+TEXT("M_")+Name;
        if(FPackageName::DoesPackageExist(PackageName))continue;
        auto* Sequence=LoadObject<UAnimSequence>(nullptr,*(Stem+Name+TEXT(".")+Name));
        if(!Sequence || Sequence->GetPlayLength()<=0){UE_LOG(LogTemp,Error,TEXT("Sequence %s"),*Name);return;}
        auto* Dynamic=UAnimMontage::CreateSlotAnimationAsDynamicMontage(Sequence,TEXT("DefaultSlot"),.08f,.12f);
        if(!Dynamic){UE_LOG(LogTemp,Error,TEXT("Invalid slot %s"),*Name);return;}
        auto* Package=CreatePackage(*PackageName);
        auto* Take=DuplicateObject<UAnimMontage>(Dynamic,Package,FName(*(TEXT("M_")+Name)));
        Take->ClearFlags(RF_Transient);Take->SetFlags(RF_Public|RF_Standalone);
        FSavePackageArgs Args;Args.TopLevelFlags=RF_Public|RF_Standalone;
        const FString Path=FPackageName::LongPackageNameToFilename(PackageName,FPackageName::GetAssetPackageExtension());
        if(!UPackage::SavePackage(Package,Take,*Path,Args)){UE_LOG(LogTemp,Error,TEXT("Cannot save %s"),*Name);return;}
    }
    UE_LOG(LogTemp,Display,TEXT("FINALE_BAKED %d"),Files.Num());
}
static FAutoConsoleCommand Rigs(TEXT("Wira.ExportRigs"),TEXT("Read target bones"),FConsoleCommandDelegate::CreateStatic(&ExportRigs));
static FAutoConsoleCommand Performances(TEXT("Wira.BakePerformances"),TEXT("Build new authored takes"),FConsoleCommandDelegate::CreateStatic(&BakePerformances));
static void BakeAll()
{
    TArray<FString> Files;
    const FString Dir=FPaths::ProjectSavedDir()/TEXT("CombatArt/Continuous");
    IFileManager::Get().FindFiles(Files,*(Dir/TEXT("A_*.txt")),true,false);
    Files.Sort();
    for(const FString& Name:Files)
    {
        if(Bake(Dir/Name))continue;
        UE_LOG(LogTemp,Error,TEXT("RIG_REJECT %s"),*Name);
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("RIG_DONE inputs=%d"),Files.Num());
}
static FAutoConsoleCommand Tool(TEXT("Wira.BakeCombatTakes"),TEXT("Create missing combat sequences from local QA takes"),FConsoleCommandDelegate::CreateStatic(&BakeAll));
}
#endif
