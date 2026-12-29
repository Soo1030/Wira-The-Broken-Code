#include "Combat/WiraPoseInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "Misc/PackageName.h"
#include "Animation/AnimationPoseData.h"
#include "Rigs/FKControlRig.h"
#include "ControlRigObjectBinding.h"
#include "Components/SkeletalMeshComponent.h"
#include "AI/WiraEnemyCharacter.h"
#include "Characters/WiraCharacter.h"
#include "Combat/WiraCombatComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Characters/WiraVRCharacter.h"

namespace WiraPose
{
using S=EWiraEnemyState;
using M=EWiraMove;
static float Ramp(float A,float B,float T){return FMath::SmoothStep(A,B,T);}
static FRigElementKey Bone(FName N){return FRigElementKey(N,ERigElementType::Bone);}
struct FSolver
{
    URigHierarchy* H;
    FVector Point(FName N)const{return H->GetGlobalTransform(Bone(N)).GetLocation();}
    void Rotate(FName N,FQuat Q)
    {
        auto T=H->GetGlobalTransform(Bone(N));T.SetRotation((Q*T.GetRotation()).GetNormalized());
        H->SetGlobalTransform(Bone(N),T);
    }
    void Aim(FName A,FName B,FVector Dir)
    {
        Rotate(A,FQuat::FindBetweenNormals((Point(B)-Point(A)).GetSafeNormal(),Dir.GetSafeNormal()));
    }
    // Two-link solve in mesh space. Clamp reach, never scale a bone.
    void Reach(FName A,FName B,FName C,FVector Target,FVector Pole)
    {
        const FVector Start=Point(A);
        const double L1=(Point(B)-Start).Length(),L2=(Point(C)-Point(B)).Length();
        const FVector Axis=(Target-Start).GetSafeNormal();
        const double D=FMath::Clamp((Target-Start).Length(),FMath::Abs(L1-L2)+.05,L1+L2-.08);
        const double X=(L1*L1-L2*L2+D*D)/(2*D);
        const FVector Out=(Pole-Axis*FVector::DotProduct(Pole,Axis)).GetSafeNormal();
        Aim(A,B,Axis*X+Out*FMath::Sqrt(FMath::Max(0.,L1*L1-X*X)));
        Aim(B,C,Start+Axis*D-Point(B));
    }
};
struct FProxy final : FAnimInstanceProxy
{
    explicit FProxy(UAnimInstance* A):FAnimInstanceProxy(A){}
    TArray<FTransform> Locals;
    float Phase=0,Blend=0;
    UAnimSequence* Clip=nullptr;
    float ClipAt=0;
    // A single primary track is selected on the game thread. The animation worker only
    // reads the pinned asset and copied timing. No FK reset follows a successful take.
    // Grip targets are captured on the game thread. Preserve the authored wrist roll,
    // clavicle motion and finger pose. Only the two links that reach each grip change.
    struct FGrip
    {
        int32 Bones[3]={INDEX_NONE,INDEX_NONE,INDEX_NONE};
        FVector Target=FVector::ZeroVector;
        void Apply(FCompactPose& Pose,float Side)const
        {
            if(Bones[0]==INDEX_NONE || Bones[1]==INDEX_NONE || Bones[2]==INDEX_NONE)return;
            const auto& Container=Pose.GetBoneContainer();
            auto Id=[&](int32 I){return Container.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bones[I]));};
            const auto A=Id(0),B=Id(1),C=Id(2);
            if(A.GetInt()<0 || B.GetInt()<0 || C.GetInt()<0)return;
            FTransform Parent=FTransform::Identity;
            for(auto I=Container.GetParentBoneIndex(A);I.GetInt()!=INDEX_NONE;I=Container.GetParentBoneIndex(I))Parent=Parent*Pose[I];
            auto Upper=Pose[A]*Parent,Lower=Pose[B]*Upper;
            const FQuat GripFrame=(Pose[C]*Lower).GetRotation();
            const auto Start=Upper.GetLocation();
            const double U=Pose[B].GetTranslation().Size(),V=Pose[C].GetTranslation().Size();
            auto Axis=Target-Start;
            const double D=FMath::Clamp(Axis.Size(),FMath::Abs(U-V)+.05,U+V-.05);
            if(!Axis.Normalize())return;
            const double Distance=(D*D+U*U-V*V)/(2*D);
            const FVector Pole(Side*.68,-.8,-1);
            const FVector Elbow=Axis*Distance+(Pole-Axis*(Pole|Axis)).GetSafeNormal()*FMath::Sqrt(FMath::Max(0.,U*U-Distance*Distance));
            const auto Rotate=[&](FCompactPoseBoneIndex Bone,const FTransform& Base,FVector Before,FVector After)
            {
                const auto Delta=FQuat::FindBetweenNormals(Before.GetSafeNormal(),After.GetSafeNormal());
                const auto Q=Base.GetRotation();
                Pose[Bone].SetRotation((Q.Inverse()*Delta*Q*Pose[Bone].GetRotation()).GetNormalized());
            };
            Rotate(A,Parent,Lower.GetLocation()-Start,Elbow);
            Upper=Pose[A]*Parent;
            Lower=Pose[B]*Upper;
            const auto Wrist=Pose[C]*Lower;
            Rotate(B,Upper,Wrist.GetLocation()-Lower.GetLocation(),Axis*D-Elbow);
            Pose[C].SetRotation(((Pose[B]*Upper).GetRotation().Inverse()*GripFrame).GetNormalized());
        }
    };
    FGrip Grip[2];
    bool AlignHands=false;
    bool ReportedFallback=false;
    void UpdateGrips(USkeletalMeshComponent* Skel,bool Rifle)
    {
        TInlineComponentArray<UStaticMeshComponent*> Parts;
        Skel->GetOwner()->GetComponents(Parts);
        for(auto* Part:Parts)
        {
            if(Rifle?(!Part->ComponentHasTag(TEXT("WiraBullpup")) || !Part->DoesSocketExist(TEXT("Grip")) || !Part->DoesSocketExist(TEXT("Support"))):
                !Part->ComponentHasTag(TEXT("WiraStunProp")))continue;
            for(int I=0;I<2;++I)
            {
                const FString Side=I?TEXT("Left"):TEXT("Right");
                Grip[I].Bones[0]=Skel->GetBoneIndex(FName(*(Side+TEXT("Arm"))));
                Grip[I].Bones[1]=Skel->GetBoneIndex(FName(*(Side+TEXT("ForeArm"))));
                Grip[I].Bones[2]=Skel->GetBoneIndex(FName(*(Side+TEXT("Hand"))));
                const FVector Target=Rifle?Part->GetSocketLocation(I?TEXT("Support"):TEXT("Grip")):Part->GetComponentLocation();
                const FVector Offset=Rifle?(I?FVector(5,-8,-5):FVector(-3,-9,-3)):
                    (I?FVector(5,-6,-7):FVector(-3,-10,-6));
                Grip[I].Target=Skel->GetComponentTransform().InverseTransformPosition(Target)+Offset;
            }
            AlignHands=true;
            break;
        }
    }
    UAnimSequence* Primary=nullptr;
    TArray<FTransform> LastPose,Transition;
    float TakeClock=0,FadeIn=0,SampleTime=0;
    FName LastTake;
    int32 ReactiveSpine=INDEX_NONE;
    FQuat Deflection=FQuat::Identity;
    bool PlayTake(UWiraPoseInstance* Anim,USkeletalMeshComponent* Skel,AWiraEnemyCharacter* E,
                  AWiraCharacter* P,UWiraCombatComponent* C,bool FP,float DT)
    {
        const auto State=E?E->GetEnemyState():S::Idle;
        const auto Move=E?E->Move:M::Strike;
        const float Age=E?E->PoseClock():0;
        const float Speed=Skel->GetOwner()->GetVelocity().Size2D();
        const TCHAR* ActionName=TEXT("Rest");
        float At=-1;
        float Rate=1;
        const bool Wind=State==S::Windup;
        const bool Follow=State==S::Recovering;
        bool NativeGait=false;
        bool Custom=false;
        if(C)
        {
            if(P->GetHealth()<=0)ActionName=TEXT("Fall");
            else if(C->Locked())ActionName=TEXT("Shock");
            else if(C->Action>=0 && C->Action<=5)
            {
                const TCHAR* Keys[]={TEXT("Left"),TEXT("Right"),TEXT("KickL"),TEXT("KickR"),TEXT("Fire"),TEXT("Cuff")};
                ActionName=Keys[C->Action];
                At=C->Cycle();
                if(C->Action<4 && !P->IsA<AWiraVRCharacter>())
                {
                    const float Mark=C->Action<2?.4f:.43f;
                    if(At<Mark)At=Mark*FMath::Pow(At/Mark,C->Action<2?1.18f:1.11f);
                }
                if(C->Action<4 && !P->IsA<AWiraVRCharacter>() && C->bActionContact &&
                    !FParse::Param(FCommandLine::Get(),TEXT("WiraNoImpactHold")))
                {
                    const float Contact=C->Action<2?.4f:.43f;
                    if(At>Contact)
                    {
                        const float Release=Contact+.04f/FMath::Max(.24f,C->Duration);
                        At=FMath::GetMappedRangeValueClamped(FVector2D(Release,1),FVector2D(Contact,1),At);
                    }
                }
            }
            else if(C->EquipMotion()>0){ActionName=TEXT("Ready");At=1-C->EquipMotion();}
            else if(C->Flinch>.03f){ActionName=TEXT("Hurt");At=1-C->Flinch/.32f;}
            else if(!FP && Speed>30){ActionName=TEXT("Walk"); Rate=FMath::Clamp(Speed/160.f,.84f,2.4f);}
            else ActionName=C->GetCurrentWeapon()==EWiraWeaponType::Unarmed?TEXT("Guard"):
                C->Aiming?TEXT("Aim"):C->GetCurrentWeapon()==EWiraWeaponType::PulseRifle?TEXT("Rifle"):TEXT("Stun");
        }
        else if(E)
        {
            if(E->EnemyKind==EWiraEnemyKind::Training)
            {
                // SK_Hero has no suspect kneel or restraint tracks. Keep those existing FK states.
                if(State==S::Arrested || State==S::Downed || State==S::Knockdown || Wind)return false;
                if(State==S::Stunned)ActionName=TEXT("Shock");
                else if(E->Reaction()>.02f){ActionName=TEXT("Hurt");At=1-E->Reaction();}
                else ActionName=Speed>15?TEXT("Walk"):TEXT("Guard");
            }
            else if(State==S::Collapse){ActionName=TEXT("Fall");At=Age/2.18f;}
            else if(State==S::Arrested){ActionName=TEXT("Cuffed");At=Age/.82f;}
            else if(State==S::Downed || State==S::Knockdown){ActionName=TEXT("Kneel");At=State==S::Downed?1:Age/.68f;}
            else if(State==S::Stunned)ActionName=TEXT("Shock");
            else if(State==S::Stagger){ActionName=TEXT("Impact");At=Age/.46f;}
            else if(State==S::PhaseShift){ActionName=TEXT("Brace");At=Age/1.25f;}
            else if(State==S::Hide)ActionName=TEXT("Hide");
            else if(E->IsRiding())
            {
                ActionName=State==S::Braking?TEXT("Brake"):State==S::Rushing?TEXT("Rush"):TEXT("Ride");
                if(State==S::Braking)At=Age/.57f;
            }
            else if((Wind || Follow) && Move!=M::Rush)
            {
                const float Lead=FMath::Max(.1f,Age+E->Deadline()-E->GetWorld()->GetTimeSeconds());
                ActionName=Move==M::Device?TEXT("Throw"):Move==M::Palm?TEXT("Palm"):
                    (Move==M::Voltage || Move==M::Burst)?TEXT("Charge"):E->RightSwing()?TEXT("Right"):TEXT("Left");
                // Hold at the contact pose for the actual hit window, then recover.
                At=Wind?FMath::Min(.4f,.4f*Age/Lead):.4f+.6f*Age/.55f;
                if(Wind && Move==M::Device)At=Age/1.075f;
                if(Follow && Move==M::Device)At=1;
                Custom=Wind && Move!=M::Strike && E->Special.OverrideAnimation &&
                    E->Special.OverrideAnimation->GetSkeleton()==Skel->GetSkeletalMeshAsset()->GetSkeleton();
                if(Custom)At=Age/Lead;
            }
            else if(E->Reaction()>.02f){ActionName=TEXT("Hurt");At=1-E->Reaction();}
            else if(Wind && Move==M::Rush){ActionName=TEXT("Brace");At=Age/.87f;}
            else if(State==S::Retreat && Speed>15)
            {
                ActionName=FVector::DotProduct(E->GetVelocity(),E->GetActorForwardVector())<0?TEXT("Retreat"):TEXT("Walk");
                Rate=FMath::Clamp(Speed/300.f,.72f,1.6f);
            }
            else if(Anim->Gait)NativeGait=true;
            else if(Speed>15){ActionName=TEXT("Walk");Rate=FMath::Clamp(Speed/157.f,.7f,2.25f);}
        }
        if(FP && C && C->GetCurrentWeapon()==EWiraWeaponType::StunGun && Skel->GetSkeletalMeshAsset()->GetName()==TEXT("SK_Visor"))
        {
            if(C->Action==4 && FCString::Strcmp(ActionName,TEXT("Fire"))==0)ActionName=TEXT("StunFire");
            else if(FCString::Strcmp(ActionName,TEXT("Aim"))==0)ActionName=TEXT("StunAim");
        }
        UAnimSequence* Next=Custom?E->Special.OverrideAnimation.Get():NativeGait?Anim->Gait.Get():nullptr;
        const FName Take(ActionName);
        if(!Next)
        {
            auto& Track=Anim->Performances.FindOrAdd(Take);
            if(!Track && !Anim->Missing.Contains(Take))
            {
                const FString RigName=Skel->GetSkeletalMeshAsset()->GetName().RightChop(3);
                const FString Stem=TEXT("/Game/Wira/Campaign/Combat/Takes/");
                const FString Suffix=RigName+TEXT("_")+ActionName;
                const FString Visual=TEXT("M_A_Vis_")+Suffix;
                const FString Authored=FPackageName::DoesPackageExist(Stem+Visual)?Visual:TEXT("M_A_Lib_")+Suffix;
                if(!FParse::Param(FCommandLine::Get(),TEXT("WiraLegacyTakes")) && FPackageName::DoesPackageExist(Stem+Authored))
                    Track=LoadObject<UAnimMontage>(nullptr,*(Stem+Authored+TEXT(".")+Authored));
                if(!Track || Track->GetSkeleton()!=Skel->GetSkeletalMeshAsset()->GetSkeleton())
                {
                    const FString Base=Take==TEXT("Retreat")?RigName+TEXT("_Walk"):Suffix;
                    const FString N=TEXT("M_A_Fin_")+Base;
                    Track=LoadObject<UAnimMontage>(nullptr,*(Stem+N+TEXT(".")+N));
                }
                if(!Track)Anim->Missing.Add(Take);
            }
            if(Track && Track->SlotAnimTracks.Num() && Track->SlotAnimTracks[0].AnimTrack.AnimSegments.Num())
                Next=Cast<UAnimSequence>(Track->SlotAnimTracks[0].AnimTrack.AnimSegments[0].GetAnimReference().Get());
        }
        if(!Next || Next->GetSkeleton()!=Skel->GetSkeletalMeshAsset()->GetSkeleton())return false;
        const bool Changed=LastTake!=Next->GetFName();
        if(Changed)
        {
#if WITH_EDITOR
            // First use after importing a take can precede its asynchronous compression.
            // Do not sample a temporary reference pose in PIE or editor -game.
            Next->WaitOnExistingCompression();
#endif
            TakeClock=FadeIn=0;
            Transition=LastPose;
            LastTake=Next->GetFName();
            UE_LOG(LogTemp,Display,TEXT("FIN_CLIP %s len=%.3f"),*Next->GetName(),Next->GetPlayLength());
        }
        // Sample the hit position on the game thread. Only pose data reaches the animation worker.
        if(E && (Take==TEXT("Hurt") || Take==TEXT("Impact") || Take==TEXT("Shock")) &&
            E->Reaction()>.01f && !E->IsRiding() && !E->Shielded())
        {
            const auto Away=Skel->GetComponentTransform().InverseTransformVectorNoScale(E->ImpactDirection).GetSafeNormal2D();
            const float X=1-E->Reaction();
            const float Amount=FMath::Sin(PI*FMath::Sqrt(X))*(E->bHeavyReaction?.22f:.125f);
            ReactiveSpine=Skel->GetBoneIndex(TEXT("Spine"));
            if(!Away.IsNearlyZero())Deflection=FQuat(FVector::CrossProduct(FVector::UpVector,Away),Amount);
        }
        Primary=Next;
        if(FP && C && P->GetHealth()>0 && C->GetCurrentWeapon()!=EWiraWeaponType::Unarmed && !C->Locked() &&
           (C->Action<0 || C->Action==4) && C->EquipMotion()<=0)UpdateGrips(Skel,C->GetCurrentWeapon()==EWiraWeaponType::PulseRifle);
        TakeClock+=DT*Rate;
        const float BlendRate=C && C->Action>=0?15.f:E && E->IsRiding()?6.6f:9.f;
        FadeIn=FMath::Min(1.f,FadeIn+DT*BlendRate);
        const float Length=FMath::Max(.001f,Next->GetPlayLength());
        SampleTime=At>=0?FMath::Clamp(At,0.f,1.f)*Length:(C && P->GetHealth()<=0)?
            FMath::Min(Length,TakeClock):FMath::Fmod(TakeClock,Length);
        return true;
    }
    bool SamplePrimary(FPoseContext& Output)
    {
        FAnimationPoseData Data(Output);
        FAnimExtractContext Extract(double(SampleTime),false);
        Primary->GetAnimationPose(Data,Extract);
        if(ReactiveSpine!=INDEX_NONE)
        {
            const auto& Bones=Output.Pose.GetBoneContainer();
            const auto BoneIndex=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(ReactiveSpine));
            if(BoneIndex.GetInt()!=INDEX_NONE)
            {
                auto Parent=FQuat::Identity;
                for(auto I=Bones.GetParentBoneIndex(BoneIndex);I.GetInt()!=INDEX_NONE;I=Bones.GetParentBoneIndex(I))
                    Parent=Output.Pose[I].GetRotation()*Parent;
                auto& BonePose=Output.Pose[BoneIndex];
                BonePose.SetRotation((Parent.Inverse()*Deflection*Parent*BonePose.GetRotation()).GetNormalized());
            }
        }
        if(AlignHands){Grip[0].Apply(Output.Pose,-1);Grip[1].Apply(Output.Pose,1);}
        LastPose.SetNum(Output.Pose.GetNumBones());
        for(auto I:Output.Pose.ForEachBoneIndex())
        {
            const int32 Id=I.GetInt();
            if(FadeIn<1 && Transition.Num()==LastPose.Num())
                Output.Pose[I].BlendWith(Transition[Id],1-FMath::SmoothStep(0.f,1.f,FadeIn));
            LastPose[Id]=Output.Pose[I];
        }
        return true;
    }
    virtual bool Evaluate(FPoseContext& Output) override
    {
        Output.ResetToRefPose();
        if(Primary)return SamplePrimary(Output);
        if(Clip && Blend>0)
        {
            FAnimationPoseData Data(Output);
            FAnimExtractContext Extract(double(ClipAt),false);
            Clip->GetAnimationPose(Data,Extract);
        }
        const auto& BC=Output.Pose.GetBoneContainer();
        for(auto I:Output.Pose.ForEachBoneIndex())
        {
            const int32 Index=BC.MakeMeshPoseIndex(I).GetInt();
            if(!Locals.IsValidIndex(Index))continue;
            if(Blend>0 && Clip)Output.Pose[I].BlendWith(Locals[Index],1-Blend);
            else Output.Pose[I]=Locals[Index];
        }
        return true;
    }
    virtual void PreUpdate(UAnimInstance* Instance,float DT) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,DT);
        AlignHands=false;
        Deflection=FQuat::Identity;ReactiveSpine=INDEX_NONE;
        Primary=nullptr;
        auto* Anim=CastChecked<UWiraPoseInstance>(Instance);
        auto* Skel=Anim->GetSkelMeshComponent();
        if(!Skel || !Skel->GetSkeletalMeshAsset())return;
        auto* E=Cast<AWiraEnemyCharacter>(Skel->GetOwner());
        auto* P=Cast<AWiraCharacter>(Skel->GetOwner());
        if(!E && !P)return;
        auto* C=P?P->GetCombatComponent():nullptr;
        const bool FP=P && Skel!=P->GetMesh();
        if(PlayTake(Anim,Skel,E,P,C,FP,DT)){ReportedFallback=false;return;}
        if(!ReportedFallback)
        {
            UE_LOG(LogTemp,Display,TEXT("WIRA_POSE_FALLBACK %s"),*Skel->GetSkeletalMeshAsset()->GetName());
            ReportedFallback=true;
        }
        LastTake=NAME_None;
        const FReferenceSkeleton& Ref=Skel->GetSkeletalMeshAsset()->GetRefSkeleton();
        if(!Anim->Rig)
        {
            Anim->Rig=NewObject<UFKControlRig>(Anim);
            auto Binding=MakeShared<FControlRigObjectBinding>();
            Binding->BindToObject(Skel);Anim->Rig->SetObjectBinding(Binding);Anim->Rig->Initialize();
            UE_LOG(LogTemp,Display,TEXT("WIRA_FK mesh=%s bones=%d controls=%d"),*Skel->GetSkeletalMeshAsset()->GetName(),Ref.GetNum(),Anim->Rig->GetControlNames().Num());
        }
        auto* H=Anim->Rig->GetHierarchy();
        if(!H || !H->Contains(Bone(TEXT("Hips"))) || !H->Contains(Bone(TEXT("LeftArm"))))return;
        H->ResetPoseToInitial(ERigElementType::Bone);
        FSolver Solve{H};
        const auto State=E?E->GetEnemyState():S::Idle;
        const auto Move=E?E->Move:M::Strike;
        const float Age=E?E->PoseClock():0;
        const bool Wind=State==S::Windup;
        const bool Follow=State==S::Recovering;
        const bool Down=State==S::Knockdown || State==S::Downed || State==S::Arrested || State==S::Collapse || (P && P->GetHealth()<=0);
        const bool Rider=E && E->IsRiding(),Heavy=E && E->EnemyKind==EWiraEnemyKind::BossVIP;
        const float Fall=Down?(State==S::Knockdown || State==S::Collapse?Ramp(0,Heavy?1.48f:.7f,Age):1.f):0;
        const float Stun=State==S::Stunned || (C && C->Locked())?1.f:0;
        const float Hit=E?E->Reaction():C?C->Flinch*3:0;
        const float Speed=Skel->GetOwner()->GetVelocity().Size2D();
        const float Walk=FMath::Clamp(Speed/210,0.f,1.f);
        Phase+=DT*FMath::Max(1.9f,Speed*.050f);
        const float Wave=FMath::Sin(Phase);
        const bool Free=State==S::Idle || State==S::Chasing || State==S::Investigate;
        const int Action=C?C->Action:-1;
        const float Cycle=C?C->Cycle():0;
        const float Timing=Wind?Age/FMath::Max(.1f,Age+E->Deadline()-E->GetWorld()->GetTimeSeconds()):0;
        const bool Throw=Move==M::Device;
        const float U=E?(Throw?Age/.43f:Timing):Cycle/(Action>=2?.43f:.4f);
        const float Strike=E?(Wind?Ramp(.69f,.96f,U)*(Throw?1-Ramp(1.34f,2,U):1):Follow && !Throw && Move!=M::Rush?1-Ramp(.06f,.49f,Age):0):
            Action>=0 && Action<4?Ramp(.28f,.89f,U)*(1-Ramp(.49f,.98f,Cycle)):0;
        const float Prep=(Wind || (Action>=0 && Action<4))?Ramp(0,.6f,U)*(1-Ramp(.66f,1,U)):0;
        const bool Right=E?(Move==M::Strike?E->RightSwing():true):Action==1 || Action==3;
        const float Sign=Right?-1:1;
        const bool Gun=C && C->GetCurrentWeapon()!=EWiraWeaponType::Unarmed && (Action<0 || Action==4);
        const float Equip=C?FMath::Sin(PI*C->EquipMotion()):0;
        const float Kick=Action==2 || Action==3?Strike:0;
        const float Size=Heavy?1.14f:1.f;
        const float Crouch=State==S::Hide?24:State==S::Stagger?14:State==S::PhaseShift?10:0;
        const float Lean=Rider?(State==S::Rushing?34.f:State==S::Braking?8.f:22.f):Fall*25+Stun*20+Strike*(Heavy?21:12)-Prep*8-Hit*16-Kick*27;
        const float Twist=Sign*(Strike*32-Prep*20);
        auto Hip=H->GetGlobalTransform(Bone(TEXT("Hips")));
        const double FloorHip=Hip.GetTranslation().Z;
        Hip.AddToTranslation(FVector(-Sign*4*Strike,Rider?-11:Strike*7-Prep*4,
            Rider?78-FloorHip:Fall*(21-FloorHip)-4-3*Prep-Crouch+1.2*FMath::Sin(Phase*2)*Walk+.85*Wave-Stun*5));
        H->SetGlobalTransform(Bone(TEXT("Hips")),Hip);
        Solve.Rotate(TEXT("Spine"),FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-double(Lean)*.65)));
        Solve.Rotate(TEXT("Spine2"),FRotator(-Stun*FMath::Sin(55*Age)*6,Twist,Lean*.34).Quaternion());
        Solve.Rotate(TEXT("Neck"),FRotator(0,-Twist*.65f,-Hit*20).Quaternion());
        for(int Side:{-1,1})
        {
            const FString Base=Side>0?TEXT("Left"):TEXT("Right");
            auto Name=[&](const TCHAR* Part){return FName(*(Base+Part));};
            const bool Active=Side==Sign;
            const bool Striking=Active && !Kick;
            const double Sway=Side*Wave*Walk;
            const FName Arm=Name(TEXT("Arm")),Elbow=Name(TEXT("ForeArm")),Hand=Name(TEXT("Hand"));
            const FName Thigh=Name(TEXT("UpLeg")),Knee=Name(TEXT("Leg")),Foot=Name(TEXT("Foot"));
            const FName Toe=Name(TEXT("ToeBase"));
            const float Shin=H->GetInitialGlobalTransform(Bone(Foot)).GetLocation().Z;
            FVector Sole(Side*(Heavy?26:16),Side*10+Sway*29,Shin+FMath::Max(0.,Side*FMath::Cos(Phase)*Walk)*13);
            if(Rider)Sole=FVector(Side*23,-5,40);
            if(Fall>0)Sole=FMath::Lerp(Sole,FVector(Side*23,Side>0?74:61,Shin+2),Fall);
            if(Kick>0 && Active)Sole=FMath::Lerp(Sole,FVector(Side*10,83,FP?140:103),Kick);
            if(Active && (Action==2 || Action==3))Sole.Z+=Prep*57;
            Solve.Reach(Thigh,Knee,Foot,Sole,FVector(Side*.23,1,.18));
            Solve.Aim(Foot,Toe,FVector(Side*.12,1,-.58+Kick*1.24));
            FVector Wrist(Side*21,34-Sway*9,139+Side*4+Wave);
            if(FP)Wrist=FVector(Side*23,42,147+Wave*.62);
            if(Free && E && !Heavy)Wrist=FVector(Side*28,9-Sway*20,96+Walk*12);
            if(Gun)Wrist=FVector(Side>0?-11:-17,Side>0?46:34,(Side>0?139:135)+Wave*.45-Equip*44);
            if(Gun && C->Aiming){Wrist.X+=12;Wrist.Z+=7;}
            if(Action==4)Wrist.Y-=FMath::Sin(PI*Cycle)*7;
            if(Action==5)Wrist=FMath::Lerp(Wrist,FVector(Side*7,55,127),FMath::Sin(PI*Cycle));
            if(Striking)
            {
                const bool Palm=E && Move==M::Palm;
                const FVector Load=Throw?FVector(Side*26,-14,186):Palm?FVector(Side*78,-13,150):FVector(Side*35,6,129);
                Wrist=FMath::Lerp(Wrist,Load,Prep);
                Wrist=FMath::Lerp(Wrist,FVector(Side*6,Heavy?100:84,FP?157:132),Strike);
            }
            if(E && Wind && (Move==M::Voltage || Move==M::Burst))Wrist=FVector(Side*29,32,136+Timing*45);
            if(Stun>0)Wrist=FVector(Side*30,23,111+FMath::Sin(Phase*31)*4);
            if(Hit>0 && !Rider)Wrist.Y-=Hit*14;
            if(State==S::PhaseShift)Wrist=FVector(Side*8,38,150);
            if(Fall>0)Wrist=FMath::Lerp(Wrist,FVector(Side*(State==S::Arrested?8:31),State==S::Arrested?37:26,38),Fall);
            if(Rider)Wrist=FVector(Side*26,35,94);
            Solve.Reach(Arm,Elbow,Hand,Wrist*Size,FVector(Side*.64,-.76,-1.1));
            // Preserve forearm roll. Hands align to the fist or open palm at contact.
            if(Heavy && Move==M::Palm && Active && Strike>0)
                Solve.Rotate(Hand,FQuat(FVector::ForwardVector,.83*Strike));
        }
        Clip=Anim->Gait;
        bool Custom=false;
        if(Wind && E->Special.OverrideAnimation && Move!=M::Strike &&
            E->Special.OverrideAnimation->GetSkeleton()==Skel->GetSkeletalMeshAsset()->GetSkeleton())
        {Clip=E->Special.OverrideAnimation;Custom=true;}
        if(Clip)ClipAt=Custom?FMath::Clamp(Timing,0.f,1.f)*Clip->GetPlayLength():
            FMath::Fmod(ClipAt+DT,FMath::Max(.001f,Clip->GetPlayLength()));
        Blend=FMath::FInterpConstantTo(Blend,Clip && (Free || Custom)?1.f:0.f,DT,9.f);
        const bool First=Locals.Num()!=Ref.GetNum();
        if(First)Locals=Ref.GetRefBonePose();
        const float Alpha=First?1.f:1.f-FMath::Exp(-DT*(Strike>.2f?69.f:23.f));
        for(int32 i=0;i<Ref.GetNum();++i)
        {
            auto Key=Bone(Ref.GetBoneName(i));
            if(H->Contains(Key))Locals[i].BlendWith(H->GetLocalTransform(Key),Alpha);
        }
    }
};
}
FAnimInstanceProxy* UWiraPoseInstance::CreateAnimInstanceProxy(){return new WiraPose::FProxy(this);}
void UWiraPoseInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<WiraPose::FProxy*>(Proxy);}
