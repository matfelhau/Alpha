#include "IldriAnim.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"

namespace
{
	/** Kjoerer paa arbeidstraad, saa alt som trengs kopieres i PreUpdate. */
	struct FIldriAnimProxy : public FAnimInstanceProxy
	{
		explicit FIldriAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

		virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
		{
			FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
			const UIldriAnim* Anim = CastChecked<UIldriAnim>(Instance);
			Idle = Anim->Idle;
			Run = Anim->Run;
			Fall = Anim->Fall;
			Throw = Anim->Cast;
			CastBones = Anim->CastBones;
			CastAfter = Anim->CastAfter;
			CastBefore = Anim->CastBefore;
			CastMix = Anim->CastMix;
			CastWeight = Anim->CastWeight;
			RunWeight = Anim->RunWeight;
			CastPose = Anim->CastPose;
			DeathTime = Anim->DeathTime;
			IdleTime = Anim->IdleTime;
			RunTime = Anim->RunTime;
			UpperArm = Anim->UpperArmBone;
			LowerArm = Anim->LowerArmBone;
			Hand = Anim->HandBone;
			HeadName = Anim->HeadBone;
			HeadScale = Anim->HeadScale;
			Mirror = Anim->bRightHand ? -1.0 : 1.0;
		}

		virtual bool Evaluate(FPoseContext& Output) override
		{
			if (DeathTime >= 0.f && Fall)
			{
				Sample(Fall, FMath::Min<double>(DeathTime, Fall->GetPlayLength() - 0.01), false, Output);
			}
			else
			{
				FPoseContext Standing(this);
				FPoseContext Running(this);
				Sample(Idle, IdleTime, true, Standing);
				Sample(Run, RunTime, true, Running);
				const FAnimationPoseData StandingData(Standing);
				const FAnimationPoseData RunningData(Running);
				FAnimationPoseData OutputData(Output);
				FAnimationRuntime::BlendTwoPosesTogether(StandingData, RunningData, 1.f - RunWeight, OutputData);
				if (Throw && CastWeight > 0.01f) { AddThrow(Output); }

				// Haanden som holder flammen. +X er hennes venstre, +Y er framover.
				FVector Upper = FMath::Lerp(FVector(0.50, 0.42, -0.72), FVector(0.22, 0.96, 0.02), CastPose);
				FVector Lower = FMath::Lerp(FVector(0.28, 0.86, 0.42), FVector(0.02, 1.0, 0.12), CastPose);
				Upper.X *= Mirror;
				Lower.X *= Mirror;
				AimBone(Output, UpperArm, LowerArm, Upper.GetSafeNormal());
				AimBone(Output, LowerArm, Hand, Lower.GetSafeNormal());
			}
			const FCompactPoseBoneIndex Head = FindBone(HeadName);
			if (Head.IsValid()) { Output.Pose[Head].SetScale3D(FVector(HeadScale)); }
			return true;
		}

	private:
		void AddThrow(FPoseContext& Output)
		{
			FPoseContext After(this);
			FPoseContext Before(this);
			Sample(Throw, CastAfter, false, After);
			Sample(Throw, CastBefore, false, Before);
			for (const FName Name : CastBones)
			{
				const FCompactPoseBoneIndex Bone = FindBone(Name);
				if (!Bone.IsValid()) { continue; }
				const FQuat Arm = FQuat::Slerp(After.Pose[Bone].GetRotation(), Before.Pose[Bone].GetRotation(), CastMix);
				Output.Pose[Bone].SetRotation(FQuat::Slerp(Output.Pose[Bone].GetRotation(), Arm, CastWeight).GetNormalized());
			}
		}

		static void Sample(const UAnimSequence* Sequence, double Time, bool bLoop, FPoseContext& Context)
		{
			if (!Sequence) { Context.ResetToRefPose(); return; }
			FAnimationPoseData Data(Context);
			Sequence->GetAnimationPose(Data, FAnimExtractContext(Time, false, {}, bLoop));
		}

		FCompactPoseBoneIndex FindBone(FName Name)
		{
			const FBoneContainer& Bones = GetRequiredBones();
			const int32 Index = Bones.GetPoseBoneIndexForBoneName(Name);
			return Index == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
		}

		/** Vrir Bone saa linjen til Child peker i Direction (komponentrom). */
		void AimBone(FPoseContext& Context, FName BoneName, FName ChildName, const FVector& Direction)
		{
			const FCompactPoseBoneIndex Bone = FindBone(BoneName);
			const FCompactPoseBoneIndex Child = FindBone(ChildName);
			if (!Bone.IsValid() || !Child.IsValid()) { return; }
			FQuat Parent = FQuat::Identity;
			for (FCompactPoseBoneIndex Index = Context.Pose.GetParentBoneIndex(Bone); Index.IsValid(); Index = Context.Pose.GetParentBoneIndex(Index))
			{
				Parent = Context.Pose[Index].GetRotation() * Parent;
			}
			const FQuat Current = Parent * Context.Pose[Bone].GetRotation();
			const FVector Now = Current.RotateVector(Context.Pose[Child].GetTranslation()).GetSafeNormal();
			const FQuat Wanted = FQuat::FindBetweenNormals(Now, Direction) * Current;
			Context.Pose[Bone].SetRotation((Parent.Inverse() * Wanted).GetNormalized());
		}

		const UAnimSequence* Idle = nullptr;
		const UAnimSequence* Run = nullptr;
		const UAnimSequence* Fall = nullptr;
		const UAnimSequence* Throw = nullptr;
		TArray<FName> CastBones;
		float CastAfter = 0.f;
		float CastBefore = 0.f;
		float CastMix = 0.f;
		float CastWeight = 0.f;
		float RunWeight = 0.f;
		float CastPose = 0.f;
		float DeathTime = -1.f;
		double IdleTime = 0.0;
		double RunTime = 0.0;
		FName UpperArm;
		FName LowerArm;
		FName Hand;
		FName HeadName;
		float HeadScale = 1.f;
		double Mirror = 1.0;
	};
}

FAnimInstanceProxy* UIldriAnim::CreateAnimInstanceProxy()
{
	return new FIldriAnimProxy(this);
}
