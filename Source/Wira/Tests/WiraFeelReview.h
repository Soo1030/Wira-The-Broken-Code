#pragma once
#if WITH_DEV_AUTOMATION_TESTS
#include "AudioDevice.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

// Restricted to isolated automation processes. Clock is wall time, never simulated frame count.
struct FWiraFeelReview
{
    bool bActive=false,bDone=false;
    double StartTime=0,NextPhoto=0,MixStart=0;
    int32 FrameNumber=0;
    FString Out;
    void Sample(UWorld* World)
    {
        if(bDone || !FParse::Param(FCommandLine::Get(),TEXT("WiraReviewAudio")) ||
           !FParse::Param(FCommandLine::Get(),TEXT("WiraRouteTest")))return;
        if(!bActive)
        {
            auto* Device=World->GetAudioDeviceRaw();
            if(!Device)return;
            Out=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Feel"));
            IFileManager::Get().MakeDirectory(*Out,true);
            Device->StartRecording(nullptr,55.f);
            StartTime=FPlatformTime::Seconds();MixStart=Device->GetAudioClock();
            bActive=true;
        }
        const double Time=FPlatformTime::Seconds()-StartTime;
        if(Time>=NextPhoto && FrameNumber<580 && !FScreenshotRequest::IsScreenshotRequested() &&
           FParse::Param(FCommandLine::Get(),TEXT("WiraReviewFrames")))
        {
            const FString File=FString::Printf(TEXT("Feel_%04d"),FrameNumber++);
            FScreenshotRequest::RequestScreenshot(Out/(File+TEXT(".png")),true,false);
            UE_LOG(LogTemp,Display,TEXT("FEEL_FRAME %s %.5f %.5f"),*File,Time,World->GetAudioDeviceRaw()->GetAudioClock()-MixStart);
            NextPhoto=Time+.068;
        }
    }
    void Finish(UWorld* World)
    {
        if(!bActive)return;
        bActive=false;bDone=true;
        auto* Device=World->GetAudioDeviceRaw();
        if(!Device)return;
        const double Duration=FPlatformTime::Seconds()-StartTime;
        float Channels=0,Rate=0;
        const auto& Buffer=Device->StopRecording(nullptr,Channels,Rate);
        if(!Buffer.Num())return;
        const TArrayView<const uint8> Bytes(reinterpret_cast<const uint8*>(Buffer.GetData()),Buffer.Num()*sizeof(float));
        if(FFileHelper::SaveArrayToFile(Bytes,*(Out/TEXT("mix.f32"))))
            UE_LOG(LogTemp,Display,TEXT("FEEL_MASTER %d %d %.5f %.5f"),int32(Channels),int32(Rate),Duration,Device->GetAudioClock()-MixStart);
    }
};
#endif
