#pragma once
#if WITH_DEV_AUTOMATION_TESTS
#include "Components/SkeletalMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

// Actual evaluated bone transforms from the isolated play tests. Editor import is a separate, opt-in step.
struct FWiraPoseCapture
{
    FString Clip,Data;
    float Begin=0;
    int32 Frames=0;
    void Flush()
    {
        if(Frames>=5)
        {
            const FString Folder=FPaths::ProjectSavedDir()/(FParse::Param(FCommandLine::Get(),TEXT("WiraCleanTakes"))?TEXT("CombatArt/Continuous"):TEXT("CombatArt/Validated"));
            IFileManager::Get().MakeDirectory(*Folder,true);
            const FString File=Folder/(Clip+TEXT(".txt"));
            if(!IFileManager::Get().FileExists(*File) && FFileHelper::SaveStringToFile(Data,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
                UE_LOG(LogTemp,Display,TEXT("RIG_TAKE %s frames=%d"),*Clip,Frames);
        }
        Frames=0;Clip.Empty();Data.Empty();
    }
    void Sample(USkeletalMeshComponent* Mesh,FString Name)
    {
        if(!FParse::Param(FCommandLine::Get(),TEXT("WiraCaptureTakes")))return;
        if(Clip!=Name)Flush();
        if(Name.IsEmpty() || !Mesh || !Mesh->GetSkeletalMeshAsset())return;
        const float T=Mesh->GetWorld()->GetTimeSeconds();
        const auto& Ref=Mesh->GetSkeletalMeshAsset()->GetRefSkeleton();
        const auto Local=Mesh->GetBoneSpaceTransforms();
        if(Local.Num()!=Ref.GetNum() || Local.Num()<20)return;
        if(Frames==0)
        {
            Begin=T;Clip=Name;Data=Mesh->GetSkeletalMeshAsset()->GetPathName()+TEXT("\n");
            for(int32 I=0;I<Local.Num();++I)Data+=Ref.GetBoneName(I).ToString()+TEXT(" ");
            Data+=TEXT("\n");
        }
        Data+=FString::Printf(TEXT("%.6f"),T-Begin);
        for(auto& Transform:Local)
        {
            const FVector V=Transform.GetTranslation();const auto Rot=Transform.GetRotation();
            const FVector Scale=Transform.GetScale3D();
            Data+=FString::Printf(TEXT(" %.5f %.5f %.5f %.7f %.7f %.7f %.7f %.6f %.6f %.6f"),V.X,V.Y,V.Z,Rot.X,Rot.Y,Rot.Z,Rot.W,Scale.X,Scale.Y,Scale.Z);
        }
        Data+=TEXT("\n");++Frames;
    }
};
#endif
