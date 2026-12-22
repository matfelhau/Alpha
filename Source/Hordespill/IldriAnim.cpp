#include "IldriAnim.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "Vaapengrep.h"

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
			Idle = Anim->Standing ? Anim->Standing : Anim->Idle;
			Leaving = Anim->Leaving;
			LeavingTime = Anim->LeavingTime;
			LeavingWeight = Anim->LeavingWeight;
			Run = Anim->Run;
			Fall = Anim->Fall;
			ThrowOld = Anim->CastOld;
			ThrowNew = Anim->CastNew;
			CastTwist = Anim->CastTwist;
			CastBones = Anim->CastBones;
			LegBones = Anim->LegBones;
			LegWeight = Anim->LegWeight;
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
			HoldUpper = Anim->HoldUpperArm;
			HoldLower = Anim->HoldLowerArm;
			HoldHand = Anim->HoldHand;
			HandToWeapon = Anim->HandToWeapon;
			Hold = Anim->Hold;
			bHold = Anim->bHolding && Anim->bPoseHold;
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
				if (Leaving && LeavingWeight > 0.f)
				{
					FPoseContext New(this);
					FPoseContext Old(this);
					Sample(Idle, IdleTime, true, New);
					Sample(Leaving, LeavingTime, true, Old);
					const FAnimationPoseData NewData(New);
					const FAnimationPoseData OldData(Old);
					FAnimationPoseData StandingOut(Standing);
					FAnimationRuntime::BlendTwoPosesTogether(NewData, OldData, 1.f - LeavingWeight, StandingOut);
				}
				else { Sample(Idle, IdleTime, true, Standing); }
				Sample(Run, RunTime, true, Running);
				const FAnimationPoseData StandingData(Standing);
				const FAnimationPoseData RunningData(Running);
				FAnimationPoseData OutputData(Output);
				FAnimationRuntime::BlendTwoPosesTogether(StandingData, RunningData, 1.f - RunWeight, OutputData);
				if (ThrowOld && ThrowNew && CastWeight > 0.01f) { AddThrow(Output); }

				// Haanden som holder flammen. +X er hennes venstre, +Y er framover.
				FVector Upper = FMath::Lerp(FVector(0.50, 0.42, -0.72), FVector(0.22, 0.96, 0.02), CastPose);
				FVector Lower = FMath::Lerp(FVector(0.28, 0.86, 0.42), FVector(0.02, 1.0, 0.12), CastPose);
				Upper.X *= Mirror;
				Lower.X *= Mirror;
				AimBone(Output, UpperArm, LowerArm, Upper.GetSafeNormal());
				AimBone(Output, LowerArm, Hand, Lower.GetSafeNormal());
				if (bHold) { HoldWeapon(Output); }
			}
			const FCompactPoseBoneIndex Head = FindBone(HeadName);
			if (Head.IsValid()) { Output.Pose[Head].SetScale3D(FVector(HeadScale)); }
			return true;
		}

	private:
		/** Foerer armen og haanden saa vaapenet staar riktig i hvile, loep og angrep. */
		void HoldWeapon(FPoseContext& Output)
		{
			const FCompactPoseBoneIndex Upper = FindBone(HoldUpper);
			const FCompactPoseBoneIndex Lower = FindBone(HoldLower);
			const FCompactPoseBoneIndex Wrist = FindBone(HoldHand);
			if (!Upper.IsValid() || !Lower.IsValid() || !Wrist.IsValid()) { return; }
			const Vaapengrep::FHold& Stances = Vaapengrep::Get(Hold);

			// Angrepet slipper armen til animasjonen.
			const FQuat ThrownUpper = Output.Pose[Upper].GetRotation();
			const FQuat ThrownLower = Output.Pose[Lower].GetRotation();
			AimBone(Output, HoldUpper, HoldLower, FMath::Lerp(Stances.Idle.UpperArm, Stances.Run.UpperArm, RunWeight).GetSafeNormal());
			AimBone(Output, HoldLower, HoldHand, FMath::Lerp(Stances.Idle.LowerArm, Stances.Run.LowerArm, RunWeight).GetSafeNormal());
			Output.Pose[Upper].SetRotation(FQuat::Slerp(Output.Pose[Upper].GetRotation(), ThrownUpper, CastWeight).GetNormalized());
			Output.Pose[Lower].SetRotation(FQuat::Slerp(Output.Pose[Lower].GetRotation(), ThrownLower, CastWeight).GetNormalized());

			const FQuat Carried = FQuat::Slerp(Vaapengrep::Axes(Stances.Idle.Up, Stances.Idle.Out), Vaapengrep::Axes(Stances.Run.Up, Stances.Run.Out), RunWeight);
			const FQuat Wanted = FQuat::Slerp(Carried, Vaapengrep::Axes(Stances.Attack.Up, Stances.Attack.Out), CastWeight) * HandToWeapon.Inverse();

			// Det meste av vridningen tas i underarmen, saa haandleddet ikke snurper seg sammen.
			const FQuat Arm = ComponentRotation(Output, Lower);
			const FVector Along = Output.Pose[Wrist].GetTranslation().GetSafeNormal();
			const FQuat Relaxed = Output.Pose.GetBoneContainer().GetRefPoseTransform(Wrist).GetRotation();
			FQuat Swing;
			FQuat Twist;
			(Arm.Inverse() * Wanted * Relaxed.Inverse()).GetNormalized().ToSwingTwist(Along, Swing, Twist);
			Output.Pose[Lower].SetRotation((Output.Pose[Lower].GetRotation() * FQuat::Slerp(FQuat::Identity, Twist, 0.7f)).GetNormalized());
			Output.Pose[Wrist].SetRotation((ComponentRotation(Output, Lower).Inverse() * Wanted).GetNormalized());
		}

		static FQuat ComponentRotation(FPoseContext& Context, FCompactPoseBoneIndex Bone)
		{
			FQuat Rotation = FQuat::Identity;
			for (FCompactPoseBoneIndex Index = Bone; Index.IsValid(); Index = Context.Pose.GetParentBoneIndex(Index))
			{
				Rotation = Context.Pose[Index].GetRotation() * Rotation;
			}
			return Rotation;
		}

		void AddThrow(FPoseContext& Output)
		{
			FPoseContext After(this);
			FPoseContext Before(this);
			Sample(ThrowOld, CastAfter, false, After);
			Sample(ThrowNew, CastBefore, false, Before);
			auto Take = [&](const TArray<FName>& Bones, float Weight)
			{
				for (const FName Name : Bones)
				{
					const FCompactPoseBoneIndex Bone = FindBone(Name);
					if (!Bone.IsValid()) { continue; }
					const FQuat Thrown = FQuat::Slerp(After.Pose[Bone].GetRotation(), Before.Pose[Bone].GetRotation(), CastMix);
					Output.Pose[Bone].SetRotation(FQuat::Slerp(Output.Pose[Bone].GetRotation(), Thrown, Weight).GetNormalized());
				}
			};
			Take(CastBones, CastWeight);
			const bool bLegs = LegWeight > 0.01f && LegBones.Num() > 0;
			if (bLegs)
			{
				Take(LegBones, LegWeight);
				// Hofta flytter seg litt, ellers glir foten hun staar paa.
				const FCompactPoseBoneIndex Hips = FindBone(LegBones[0]);
				if (Hips.IsValid())
				{
					const FVector Moved = FMath::Lerp(After.Pose[Hips].GetTranslation(), Before.Pose[Hips].GetTranslation(), static_cast<double>(CastMix));
					Output.Pose[Hips].SetTranslation(FMath::Lerp(Output.Pose[Hips].GetTranslation(), Moved, static_cast<double>(LegWeight)));
				}
				Turn(Output, LegBones[0], CastTwist * LegWeight);
			}
			// Overkroppen arver det hofta alt har vridd seg.
			if (CastBones.Num() > 0) { Turn(Output, CastBones[0], CastTwist * (bLegs ? CastWeight - LegWeight : CastWeight)); }
		}

		/** Vrir benet, og alt under, rundt loddlinjen. */
		void Turn(FPoseContext& Output, FName Name, float Degrees)
		{
			const FCompactPoseBoneIndex Bone = FindBone(Name);
			if (!Bone.IsValid() || FMath::IsNearlyZero(Degrees)) { return; }
			const FQuat Now = ComponentRotation(Output, Bone);
			const FQuat Turned = FQuat(FVector::UpVector, FMath::DegreesToRadians(Degrees)) * Now;
			Output.Pose[Bone].SetRotation((Output.Pose[Bone].GetRotation() * Now.Inverse() * Turned).GetNormalized());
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
		const UAnimSequence* Leaving = nullptr;
		double LeavingTime = 0.0;
		float LeavingWeight = 0.f;
		const UAnimSequence* Run = nullptr;
		const UAnimSequence* Fall = nullptr;
		const UAnimSequence* ThrowOld = nullptr;
		const UAnimSequence* ThrowNew = nullptr;
		float CastTwist = 0.f;
		TArray<FName> CastBones;
		float CastAfter = 0.f;
		float CastBefore = 0.f;
		float CastMix = 0.f;
		float CastWeight = 0.f;
		TArray<FName> LegBones;
		float LegWeight = 0.f;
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
		FName HoldUpper;
		FName HoldLower;
		FName HoldHand;
		FQuat HandToWeapon = FQuat::Identity;
		EHordeHold Hold = EHordeHold::OneHand;
		bool bHold = false;
	};
}

FAnimInstanceProxy* UIldriAnim::CreateAnimInstanceProxy()
{
	return new FIldriAnimProxy(this);
}
