#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Game/WiraMedia.h"
#include "Kismet/KismetMathLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Particles/ParticleSystemComponent.h"
#include "Particles/ParticleSystem.h"
#include "TimerManager.h"
#include "Components/PointLightComponent.h"

namespace WiraFX
{
template<class T> T* Asset(const FString& Name)
{
    static TMap<FString,TWeakObjectPtr<T>> Cache;
    auto& Entry=Cache.FindOrAdd(Name);
    if(!Entry.IsValid())Entry=LoadObject<T>(nullptr,*(TEXT("/Game/Wira/Campaign/Combat/")+Name+TEXT(".")+Name));
    return Entry.Get();
}
inline UAudioComponent* Play(AActor* A,const TCHAR* Name,float Pitch=1.f,USoundBase* Override=nullptr,float Level=.6f,bool Follow=false)
{
    return WiraMedia::At(A,Override?Override:Asset<USoundWave>(Name),A->GetActorLocation(),Level,Pitch,Follow);
}
// Small, direct-only practical. No world exposure or shadow-map changes.
inline UPointLightComponent* LocalKey(AActor* Owner,USceneComponent* Parent,float Radius)
{
    if(Owner->GetNetMode()==NM_DedicatedServer || FParse::Param(FCommandLine::Get(),TEXT("WiraNoCombatLights")))return nullptr;
    auto* Light=NewObject<UPointLightComponent>(Owner);
    Light->SetupAttachment(Parent);
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetCastShadows(false);
    Light->SetVolumetricScatteringIntensity(0.f);
    Light->SetIndirectLightingIntensity(0.f);
    Light->SetUseInverseSquaredFalloff(false);
    Light->SetLightFalloffExponent(2.f);
    Light->SetAttenuationRadius(Radius);
    Light->SetIntensity(0);
    Light->SetVisibility(false);
    Light->RegisterComponent();
    return Light;
}
inline UStaticMeshComponent* Part(AActor* Owner,USceneComponent* Parent,const FString& Mesh,const TCHAR* Surface=nullptr)
{
    auto* C=NewObject<UStaticMeshComponent>(Owner);
    C->SetupAttachment(Parent);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCanEverAffectNavigation(false);
    C->SetCastShadow(false);
    C->SetStaticMesh(Mesh.StartsWith(TEXT("SM_"))?Asset<UStaticMesh>(Mesh):
        LoadObject<UStaticMesh>(nullptr,*(TEXT("/Engine/BasicShapes/")+Mesh+TEXT(".")+Mesh)));
    if(Surface)C->SetMaterial(0,Asset<UMaterialInterface>(Surface));
    C->SetHiddenInGame(true);
    C->RegisterComponent();
    return C;
}
inline UMaterialInstanceDynamic* Style(UStaticMeshComponent* C,FLinearColor Hue,float Advance=1)
{
    auto* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0));
    if(!M)M=C->CreateDynamicMaterialInstance(0);
    if(M)
    {
        M->SetVectorParameterValue(TEXT("Tint"),Hue);
        M->SetScalarParameterValue(TEXT("Advance"),Advance);
    }
    return M;
}
inline void Ribbon(UStaticMeshComponent* C,FVector A,FVector B,float Width)
{
    const auto* PC=UGameplayStatics::GetPlayerCameraManager(C,0);
    const FVector Middle=(A+B)*.5;
    const FVector N=PC?PC->GetCameraLocation()-Middle:FVector::UpVector;
    C->SetWorldLocationAndRotation(Middle,UKismetMathLibrary::MakeRotFromXZ(B-A,N));
    C->SetWorldScale3D(FVector(FVector::Distance(A,B)*.01,Width*.01,1));
    C->SetHiddenInGame(false);
}
inline UParticleSystem* Pattern(const TCHAR* Path)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("WiraNoLibraryFX")))return nullptr;
    static TMap<FString,TWeakObjectPtr<UParticleSystem>> Effects;
    auto& Entry=Effects.FindOrAdd(Path);
    if(!Entry.IsValid())Entry=LoadObject<UParticleSystem>(nullptr,Path);
    return Entry.Get();
}
// Owner-independent life cap also handles looping sub-emitters after interruption.
inline void Burst(AActor* Owner,UParticleSystem* Template,FVector Position,float Scale,float Limit=.85f)
{
    if(!Template || Owner->GetNetMode()==NM_DedicatedServer || Owner->IsHidden())return;
    if(FParse::Param(FCommandLine::Get(),TEXT("WiraLowFX")))Scale*=.57f;
    auto* FX=UGameplayStatics::SpawnEmitterAtLocation(Owner->GetWorld(),Template,Position,Owner->GetActorRotation(),FVector(Scale),true);
    if(!FX)return;
    FTimerHandle Expire;
    Owner->GetWorldTimerManager().SetTimer(Expire,FTimerDelegate::CreateWeakLambda(FX,[FX](){FX->DestroyComponent();}),Limit,false);
    UE_LOG(LogTemp,Display,TEXT("WIRA_FX %s loop=%d"),*Template->GetName(),Template->IsLooping());
}
inline void Ray(UStaticMeshComponent* C,FVector A,FVector B,float Width)
{
    C->SetHiddenInGame(false);
    C->SetWorldLocationAndRotation((A+B)*.5,(B-A).Rotation());
    C->SetWorldScale3D(FVector(FVector::Distance(A,B),Width,Width)*.01);
}
}
