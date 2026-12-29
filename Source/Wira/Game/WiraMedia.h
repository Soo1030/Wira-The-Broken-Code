#pragma once
#include "CoreMinimal.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimInstance.h"

namespace WiraMedia
{
inline USoundWave* Sound(const FString& Key)
{
    static TMap<FString,TWeakObjectPtr<USoundWave>> Clips;
    auto& Entry=Clips.FindOrAdd(Key);
    if(!Entry.IsValid())Entry=LoadObject<USoundWave>(nullptr,*(TEXT("/Game/Wira/Campaign/Audio/")+Key+TEXT(".")+Key));
    return Entry.Get();
}
inline void Play(const UObject* Context,const FString& Key,float Level=.55f)
{
    if(auto* S=Sound(Key)) UGameplayStatics::PlaySound2D(Context,S,Level);
}
// Game-thread only. Active components pin the profile. A collected profile can
// be recreated after travel without keeping the previous world alive.
inline USoundAttenuation* Nearby()
{
    static TWeakObjectPtr<USoundAttenuation> Cached;
    if(!Cached.IsValid())
    {
        auto* Profile=NewObject<USoundAttenuation>(GetTransientPackage());
        auto& Settings=Profile->Attenuation;
        Settings.AttenuationShapeExtents=FVector(200.f,0,0);
        Settings.FalloffDistance=1400.f;
        Settings.bAttenuate=true;
        Settings.bSpatialize=true;
        Cached=Profile;
    }
    return Cached.Get();
}
inline UAudioComponent* At(AActor* Actor,USoundBase* Wave,FVector Point,float Volume,float Pitch=1,bool Follow=false)
{
    if(!Actor || !Wave || Actor->GetNetMode()==NM_DedicatedServer)return nullptr;
    auto* Attenuation=Nearby();
    auto* Player=Follow?
        UGameplayStatics::SpawnSoundAttached(Wave,Actor->GetRootComponent(),NAME_None,FVector::ZeroVector,
            EAttachLocation::KeepRelativeOffset,true,Volume,Pitch,0,Attenuation):
        UGameplayStatics::SpawnSoundAtLocation(Actor,Wave,Point,FRotator::ZeroRotator,Volume,Pitch,0,Attenuation);
#if WITH_DEV_AUTOMATION_TESTS
    if(Player && FParse::Param(FCommandLine::Get(),TEXT("WiraRouteTest")))
        UE_LOG(LogTemp,Display,TEXT("FEEL_SOUND %s gain=%.2f pitch=%.2f follow=%d pos=%s"),*Wave->GetName(),Volume,Pitch,int(Follow),*Point.ToString());
#endif
    return Player;
}
inline void Spatial(AActor* Actor,const FString& Key,float Level=.55f,float Pitch=1.f)
{
    At(Actor,Sound(Key),Actor->GetActorLocation(),Level,Pitch);
}
inline void Mannequin(USkeletalMeshComponent* Body,float Height)
{
    if(!Body || Body->GetSkeletalMeshAsset())return;
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
    auto* Anim=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));
    if(!Mesh || !Anim)return;
    Body->SetSkeletalMesh(Mesh);
    Body->SetRelativeLocationAndRotation(FVector(0,0,-Height),FRotator(0,-90,0));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetAnimInstanceClass(Anim);
}
}
