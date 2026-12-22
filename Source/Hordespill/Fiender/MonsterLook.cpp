#include "MonsterLook.h"

#include "MonsterSim.h"

namespace MonsterLookPriv
{
	using MonsterLook::FPartLook;

	const FColor Ivory(0xE4, 0xD8, 0xBE);
	const FColor IvoryLight(0xF6, 0xEF, 0xDD);
	const FColor Hollow(0x1C, 0x12, 0x22);

	const FPartLook GloamlingParts[] = {
		{ TEXT("GloamlingKropp"), false, 1, FColor(0x2B, 0x20, 0x31), FColor(0x4A, 0x2A, 0x52), 0.f, 0.f, true },
		{ TEXT("GloamlingHorn"), true, 2, FColor(0x8A, 0x7E, 0x92), FColor(0xB4, 0xA8, 0xB6), 0.f, 0.f, true },
		// Oeynene blinker ikke, saa blikket holder seg lesbart.
		{ TEXT("GloamlingOyne"), false, 2, FColor(0x2C, 0xF5, 0xC4), FColor(0x35, 0xE0, 0xE8), 2.5f, 0.f, false },
	};
	const FPartLook SkitterParts[] = {
		{ TEXT("SkitterKropp"), false, 1, FColor(0x38, 0x22, 0x44), FColor(0x58, 0x2C, 0x5A), 0.f, 0.f, true },
		{ TEXT("SkitterMaske"), false, 1, Ivory, IvoryLight, 0.f, 0.f, true },
		{ TEXT("SkitterOyne"), false, 2, Hollow, Hollow, 0.f, 0.f, false },
		{ TEXT("SkitterOrer"), true, 2, FColor(0xFF, 0x4F, 0xA0), FColor(0xFF, 0x4F, 0xA0), 1.8f, 0.f, false },
	};
	const FPartLook ThornbackParts[] = {
		{ TEXT("ThornbackKropp"), false, 1, FColor(0x2A, 0x20, 0x30), FColor(0x3E, 0x2A, 0x44), 0.f, 0.f, true },
		{ TEXT("ThornbackMaske"), false, 1, Ivory, IvoryLight, 0.f, 0.f, true },
		{ TEXT("ThornbackTorner"), true, 9, Ivory, IvoryLight, 0.f, 0.f, true },
		{ TEXT("ThornbackGlo"), false, 4, FColor(0xFF, 0xA8, 0x22), FColor(0xFF, 0xB8, 0x3A), 2.4f, 0.f, false },
	};
	const FPartLook LancerParts[] = {
		{ TEXT("LancerKropp"), false, 2, FColor(0x38, 0x1E, 0x30), FColor(0x54, 0x28, 0x40), 0.f, 0.f, true },
		{ TEXT("LancerMaske"), false, 1, Ivory, IvoryLight, 0.f, 0.f, true },
		{ TEXT("LancerOyne"), false, 2, Hollow, Hollow, 0.f, 0.f, false },
		{ TEXT("LancerHorn"), true, 1, FColor(0xFF, 0x4A, 0x1C), FColor(0xFF, 0x4A, 0x1C), 0.7f, 5.f, false },
	};
	const FPartLook LampwispParts[] = {
		{ TEXT("LampwispKropp"), false, 2, FColor(0x34, 0x26, 0x58), FColor(0x4C, 0x34, 0x78), 0.f, 0.f, true },
		{ TEXT("LampwispMaske"), false, 1, Ivory, IvoryLight, 0.f, 0.f, true },
		{ TEXT("LampwispOyne"), false, 2, Hollow, Hollow, 0.f, 0.f, false },
		{ TEXT("LampwispKule"), false, 1, FColor(0xA6, 0x3C, 0xFF), FColor(0xA6, 0x3C, 0xFF), 1.8f, 3.f, false },
	};

	const MonsterLook::FModelLook Models[MonsterLook::NumKinds] = {
		// Den vanlige i horden er en stoerre og roligere Skitter. De smaa og raske er sin egen type.
		{ TEXT("/Game/Monstre/Skitter/SM_Skitter"), 1.2f, 0.f, 0.f },
		// Samme modell, saa de raske er lyse og blaalilla. Rosa, roed og kremhvit er opptatt av elementene.
		{ TEXT("/Game/Monstre/Skitter/SM_Skitter"), 1.f, 0.f, 0.f, FLinearColor(0.5f, 0.42f, 1.f) },
		{ TEXT("/Game/Monstre/Thornback/SM_Thornback"), 1.f, 0.f, 0.f },
		{ TEXT("/Game/Monstre/Lancer/SM_Lancer"), 1.f, 0.f, 0.f },
		{ TEXT("/Game/Monstre/Lampwisp/SM_Lampwisp"), 1.f, 0.f, 0.f },
	};

	/** Hvor hoeyt bunnen av Lampwisp svever. */
	constexpr float Hover = 42.f;

	/** Fordeler deler rundt en fiende. Maalene gjelder en fiende med radiusen fra EnemyKinds.h. Grunnformene er 100 cm. */
	struct FPlacer
	{
		FQuat Turn;
		FVector Base;
		FVector Stretch;
		double Size;

		FPlacer(EHordeKind Kind, const FMonsterPose& Pose)
		{
			Size = Pose.Radius / EnemyKinds::Get(Kind).Radius * Pose.Grow;
			const double Tall = 1.0 + Pose.Squash;
			const double Wide = 1.0 - Pose.Squash * 0.5;
			Stretch = FVector(Size * Wide, Size * Wide, Size * Tall);
			const double Yaw = FMath::Atan2(static_cast<double>(Pose.Facing.Y), static_cast<double>(Pose.Facing.X));
			Turn = FQuat(FVector::UpVector, Yaw) * FQuat(FVector::ForwardVector, Pose.Roll) * FQuat(FVector::RightVector, Pose.Lean);
			Base = FVector(Pose.Position.X, Pose.Position.Y, Pose.Lift);
		}
		FTransform At(const FVector& Place, const FVector& Diameter, const FQuat& Rotation = FQuat(0.0, 0.0, 0.0, 1.0)) const
		{
			return FTransform(Turn * Rotation, Base + Turn.RotateVector(Place * Stretch), Diameter * Stretch / 100.0);
		}
		/** Kjegle fra Foot i retningen den er dreid. Beholder formen selv om kroppen klemmes. */
		FTransform Spike(const FVector& Foot, double Thick, double Length, const FQuat& Rotation) const
		{
			const FVector Middle = Rotation.RotateVector(FVector(0.0, 0.0, Length * 0.5 * Size));
			return FTransform(Turn * Rotation, Base + Turn.RotateVector(Foot * Stretch + Middle), FVector(Thick, Thick, Length) * Size / 100.0);
		}
	};

	/** Hopp: 70 % av tiden i lufta, resten flatklemt mot bakken. Phase er 0..1. */
	void Hop(FMonsterPose& Pose, float Phase, float Height, float Stretch)
	{
		constexpr float AirPart = 0.7f;
		if (Phase < AirPart)
		{
			const float Air = Phase / AirPart;
			const float Arc = 4.f * Air * (1.f - Air);
			Pose.Lift = Arc * Height;
			Pose.Squash = Stretch * Arc;
		}
		else
		{
			Pose.Lift = 0.f;
			Pose.Squash = -0.2f * FMath::Sin((Phase - AirPart) / (1.f - AirPart) * UE_PI);
		}
	}

	void WriteGloamling(const FMonsterPose& Pose, FTransform* const* Out)
	{
		const double Size = Pose.Radius / Hordespill::EnemyRadius * Pose.Grow;
		const double Tall = 1.0 + Pose.Squash;
		const double Wide = 1.0 - Pose.Squash * 0.5;
		const FVector Stretch(Size * Wide, Size * Wide, Size * Tall);

		const double Swing = FMath::Sin(Pose.Phase * UE_TWO_PI);
		const double Yaw = FMath::Atan2(static_cast<double>(Pose.Facing.Y), static_cast<double>(Pose.Facing.X));
		const FQuat Turn = FQuat(FVector::UpVector, Yaw) * FQuat(FVector::ForwardVector, Swing * 0.09) * FQuat(FVector::RightVector, Swing * 0.07);
		const FVector Base(Pose.Position.X, Pose.Position.Y, Pose.Lift);

		// Lav og rund kropp.
		Out[0][0] = FTransform(Turn, Base + Turn.RotateVector(FVector(0.0, 0.0, 32.0) * Stretch), FVector(0.92, 0.90, 0.68) * Stretch);

		// Skjeve horn: det venstre er langt og bakoverboeyd, det hoeyre kort og stikker mer ut.
		static const FQuat LongHorn = FQuat(FVector::RightVector, -0.45) * FQuat(FVector::ForwardVector, 0.35);
		static const FQuat ShortHorn = FQuat(FVector::RightVector, -0.15) * FQuat(FVector::ForwardVector, -0.75);
		FTransform* HornPair = Out[1];
		HornPair[0] = FTransform(Turn * LongHorn, Base + Turn.RotateVector(FVector(-8.0, -23.0, 73.0) * Stretch), FVector(0.22, 0.22, 0.48) * Size);
		HornPair[1] = FTransform(Turn * ShortHorn, Base + Turn.RotateVector(FVector(-2.0, 33.0, 63.0) * Stretch), FVector(0.24, 0.24, 0.32) * Size);

		// Store, skraastilte oeyne hoeyt paa kroppen, saa de synes fra kameraet over.
		static const FQuat LeftEye = FQuat(FVector::ForwardVector, 0.35);
		static const FQuat RightEye = FQuat(FVector::ForwardVector, -0.35);
		FTransform* EyePair = Out[2];
		EyePair[0] = FTransform(Turn * LeftEye, Base + Turn.RotateVector(FVector(34.0, -16.0, 48.0) * Stretch), FVector(0.17, 0.17, 0.25) * Stretch);
		EyePair[1] = FTransform(Turn * RightEye, Base + Turn.RotateVector(FVector(34.0, 16.0, 48.0) * Stretch), FVector(0.17, 0.17, 0.25) * Stretch);
	}

	/** Liten og langstrakt, med lange oerer som flagrer bakover. */
	void WriteSkitter(const FPlacer& At, const FMonsterPose& Pose, FTransform* const* Out)
	{
		Out[0][0] = At.At(FVector(-4.0, 0.0, 24.0), FVector(70.0, 48.0, 42.0));
		Out[1][0] = At.At(FVector(24.0, 0.0, 32.0), FVector(26.0, 36.0, 34.0), FQuat(FVector::RightVector, -0.5));
		const double Flap = 0.18 * FMath::Sin(Pose.Phase * UE_TWO_PI * 2.f);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Way = Side == 0 ? -1.0 : 1.0;
			Out[2][Side] = At.At(FVector(31.0, Way * 8.0, 40.0), FVector(11.0, 9.0, 13.0));
			Out[3][Side] = At.Spike(FVector(8.0, Way * 12.0, 38.0), 21.0, 84.0, FQuat(FVector::RightVector, -1.0 + Flap) * FQuat(FVector::ForwardVector, Way * -0.4));
		}
	}

	/** En kampestein med torner. */
	void WriteThornback(const FPlacer& At, FTransform* const* Out)
	{
		Out[0][0] = At.At(FVector(-4.0, 0.0, 58.0), FVector(188.0, 182.0, 136.0));
		Out[1][0] = At.At(FVector(76.0, 0.0, 62.0), FVector(48.0, 86.0, 66.0), FQuat(FVector::RightVector, -0.4));
		// En paa toppen, saa en indre og en ytre ring. Aapent foran, saa masken synes.
		Out[2][0] = At.Spike(FVector(-12.0, 0.0, 112.0), 40.0, 82.0, FQuat(FVector::RightVector, -0.2));
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const bool bInner = Index % 2 == 0;
			const double Angle = 0.85 + (UE_DOUBLE_TWO_PI - 1.7) * Index / 7.0;
			const FVector Way(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
			const FVector Foot = Way * (bInner ? 52.0 : 74.0) + FVector(-6.0, 0.0, bInner ? 98.0 : 70.0);
			Out[2][Index + 1] = At.Spike(Foot, bInner ? 36.0 : 32.0, bInner ? 70.0 : 60.0, FQuat(FVector(-Way.Y, Way.X, 0.0), bInner ? 0.6 : 1.1));
		}
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Way = Side == 0 ? -1.0 : 1.0;
			Out[3][Side] = At.At(FVector(92.0, Way * 19.0, 74.0), FVector(17.0, 21.0, 15.0), FQuat(FVector::ForwardVector, Way * 0.5));
			// Gloeden synes i sprekkene mellom tornene.
			Out[3][Side + 2] = At.At(FVector(8.0, Way * 48.0, 108.0), FVector(64.0, 15.0, 18.0), FQuat(FVector::UpVector, Way * 0.35) * FQuat(FVector::ForwardVector, Way * -0.7));
		}
	}

	/** Lang og lav, med et horn like langt som kroppen. */
	void WriteLancer(const FPlacer& At, FTransform* const* Out)
	{
		Out[0][0] = At.At(FVector(2.0, 0.0, 46.0), FVector(136.0, 58.0, 54.0), FQuat(FVector::RightVector, -0.12));
		Out[0][1] = At.At(FVector(-40.0, 0.0, 44.0), FVector(78.0, 86.0, 70.0));
		Out[1][0] = At.At(FVector(60.0, 0.0, 58.0), FVector(42.0, 46.0, 48.0), FQuat(FVector::RightVector, -0.3));
		Out[3][0] = At.Spike(FVector(62.0, 0.0, 70.0), 25.0, 128.0, FQuat(FVector::RightVector, 1.32));
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Way = Side == 0 ? -1.0 : 1.0;
			Out[2][Side] = At.At(FVector(72.0, Way * 13.0, 68.0), FVector(18.0, 10.0, 13.0), FQuat(FVector::ForwardVector, Way * 0.6));
		}
	}

	/** En svevende klokke. Kula henger under, og stiger fram foran masken naar den lader. */
	void WriteLampwisp(const FPlacer& At, const FMonsterPose& Pose, FTransform* const* Out)
	{
		Out[0][0] = At.At(FVector(0.0, 0.0, 50.0), FVector(66.0, 66.0, 88.0));
		Out[0][1] = At.At(FVector(0.0, 0.0, 18.0), FVector(112.0, 112.0, 28.0));
		Out[1][0] = At.At(FVector(26.0, 0.0, 56.0), FVector(26.0, 40.0, 46.0), FQuat(FVector::RightVector, -0.35));
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Out[2][Side] = At.At(FVector(35.0, Side == 0 ? -8.0 : 8.0, 62.0), FVector(11.0, 9.0, 17.0));
		}
		const double Orb = 30.0 + 34.0 * Pose.Charge;
		Out[3][0] = At.At(FMath::Lerp(FVector(6.0, 0.0, 2.0), FVector(62.0, 0.0, 30.0), static_cast<double>(FMath::Min(1.f, Pose.Charge * 2.f))), FVector(Orb));
	}
}

const MonsterLook::FPartLook* MonsterLook::GetParts(EHordeKind Kind, int32& OutCount)
{
	using namespace MonsterLookPriv;
	OutCount = MaxParts;
	switch (Kind)
	{
	case EHordeKind::Skitter: return SkitterParts;
	case EHordeKind::Thornback: return ThornbackParts;
	case EHordeKind::Lancer: return LancerParts;
	case EHordeKind::Lampwisp: return LampwispParts;
	default: break;
	}
	OutCount = UE_ARRAY_COUNT(GloamlingParts);
	return GloamlingParts;
}

const MonsterLook::FModelLook& MonsterLook::GetModel(EHordeKind Kind)
{
	return MonsterLookPriv::Models[static_cast<int32>(Kind)];
}

FMonsterPose MonsterLook::MakePose(const FHordeSim& Sim, int32 Index)
{
	const FHordeEnemyState& State = Sim.GetState(Index);
	const float Pace = FMath::Min(1.f, Sim.GetVelocity(Index).Size() / EnemyKinds::Get(State.Kind).Speed);
	const bool bRooted = Sim.GetEffects(Index).Root > 0.f;
	FMonsterPose Pose;
	Pose.Position = Sim.GetPosition(Index);
	Pose.Facing = State.Facing;
	Pose.Radius = Sim.GetRadius(Index);
	Pose.Phase = State.Phase;
	Pose.Grow = FMath::Min(1.f, 0.2f + State.Age * 4.f);
	Pose.Charge = FMonsterSim::GetCharge(State);
	switch (State.Kind)
	{
	case EHordeKind::Skitter:
		// To raske bykst per runde, og nesa ned i fart.
		MonsterLookPriv::Hop(Pose, FMath::Frac(State.Phase * 2.f), 8.f + 18.f * Pace, 0.2f);
		Pose.Lean = 0.22f * Pace;
		break;
	case EHordeKind::Thornback:
		// Tung: vugger fra side til side i sin egen, langsomme takt.
		Pose.Roll = 0.07f * FMath::Sin(State.Age * 4.5f + State.Variation * 6.f) * (0.3f + 0.7f * Pace);
		Pose.Squash = 0.03f * FMath::Sin(State.Age * 9.f);
		break;
	case EHordeKind::Lancer:
		if (FMonsterSim::IsAiming(State))
		{
			// Kryper sammen med hornet i vaeret, og skjelver til slutt.
			Pose.Squash = -0.26f * Pose.Charge;
			Pose.Lean = -0.16f * Pose.Charge;
			Pose.Roll = Pose.Charge > 0.65f ? 0.05f * FMath::Sin(State.Age * 70.f) : 0.f;
		}
		else if (FMonsterSim::IsStorming(State))
		{
			Pose.Lean = 0.16f;
			Pose.Lift = 6.f;
			Pose.Squash = -0.1f;
		}
		else if (FMonsterSim::IsTired(State))
		{
			// Henger med hodet og peser.
			Pose.Lean = 0.18f;
			Pose.Squash = -0.12f + 0.07f * FMath::Sin(State.Age * 11.f);
		}
		else
		{
			MonsterLookPriv::Hop(Pose, State.Phase, 12.f * Pace, 0.08f);
			Pose.Lean = 0.08f * FMath::Sin(State.Phase * UE_TWO_PI) * Pace;
		}
		break;
	case EHordeKind::Lampwisp:
		Pose.Lift = MonsterLookPriv::Hover + 9.f * FMath::Sin(State.Age * 2.4f + State.Variation * 6.f);
		Pose.Lean = 0.26f * Pace;
		Pose.Squash = 0.05f * FMath::Sin(State.Age * 4.8f) + 0.12f * Pose.Charge;
		break;
	default:
		MonsterLookPriv::Hop(Pose, State.Phase, 20.f * (0.35f + 0.65f * Pace), 0.14f);
		// Bare til modellen. Grunnformene svaier av seg selv, ogsaa mens de doer.
		Pose.Roll = 0.09f * FMath::Sin(State.Phase * UE_TWO_PI);
		Pose.Lean = 0.07f * FMath::Sin(State.Phase * UE_TWO_PI);
		break;
	}
	if (bRooted)
	{
		// Fastholdt: nede paa bakken, og den strever litt.
		Pose.Lift = State.Kind == EHordeKind::Lampwisp ? 10.f : 0.f;
		Pose.Lean = 0.f;
		Pose.Squash = 0.06f * FMath::Sin(State.Age * 24.f);
	}
	Pose.Squash -= 0.3f * State.Flash;
	return Pose;
}

FMonsterPose MonsterLook::MakePose(const FHordeDying& Dead)
{
	// Popp opp, og krymp mot slutten.
	const float Time = FMath::Clamp(Dead.Age / FHordeSim::DeathDuration, 0.f, 1.f);
	const float Pop = FMath::Sin(FMath::Min(1.f, Time * 2.5f) * UE_HALF_PI);
	FMonsterPose Pose;
	Pose.Position = Dead.Position;
	Pose.Facing = Dead.Facing;
	Pose.Radius = Dead.Radius;
	Pose.Phase = Dead.Phase;
	Pose.Grow = (1.f + 0.3f * Pop) * (1.f - Time * Time * Time);
	Pose.Squash = 0.3f * Pop;
	Pose.Lift = 45.f * Pop + (Dead.Kind == EHordeKind::Lampwisp ? MonsterLookPriv::Hover : 0.f);
	return Pose;
}

void MonsterLook::WriteShapes(EHordeKind Kind, const FMonsterPose& Pose, FTransform* const* Out)
{
	using namespace MonsterLookPriv;
	switch (Kind)
	{
	case EHordeKind::Skitter: WriteSkitter(FPlacer(Kind, Pose), Pose, Out); break;
	case EHordeKind::Thornback: WriteThornback(FPlacer(Kind, Pose), Out); break;
	case EHordeKind::Lancer: WriteLancer(FPlacer(Kind, Pose), Out); break;
	case EHordeKind::Lampwisp: WriteLampwisp(FPlacer(Kind, Pose), Pose, Out); break;
	default: WriteGloamling(Pose, Out); break;
	}
}

FTransform MonsterLook::WriteModel(EHordeKind Kind, const FMonsterPose& Pose)
{
	const FModelLook& Look = GetModel(Kind);
	const MonsterLookPriv::FPlacer At(Kind, Pose);
	return FTransform(At.Turn * FQuat(FVector::UpVector, FMath::DegreesToRadians(static_cast<double>(Look.Yaw))), At.Base + FVector(0.0, 0.0, Look.Lift * At.Size), At.Stretch * static_cast<double>(Look.Scale));
}
