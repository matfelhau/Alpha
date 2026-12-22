#include "KrystallForm.h"

namespace KrystallForm
{
	namespace
	{
		constexpr int32 Sides = 6;

		struct FRod
		{
			FVector Foot = FVector(0.0, 0.0, 0.0);
			double Radius = 15.0;
			double Height = 80.0;
			double Turn = 0.0;
			/** Hvor langt toppen heller bort fra foten, som andel av hoeyden. */
			double LeanX = 0.0;
			double LeanY = 0.0;
		};

		/** Ovenfra, litt fra venstre og fra kameraet, som sola i enga. */
		const FVector Light(-0.52, -0.42, 0.745);

		int32 GetTone(ETier Tier, const FVector& Normal)
		{
			const double Bright = FVector::DotProduct(Normal, Light);
			const bool bSmall = Tier == ETier::Small;
			return Bright > (bSmall ? 0.90 : 0.80) ? 0 : Bright > (bSmall ? 0.70 : 0.55) ? 1 : Bright > 0.30 ? 2 : Bright > -0.10 ? 3 : 4;
		}

		/** Hjoernene: toppen, to ringer med seks, og bunnen. */
		TArray<FVector> GetCorners(const FRod& Rod, double Grow)
		{
			constexpr double Shoulder = 0.56;
			constexpr double Waist = 0.42;
			constexpr double Narrow = 0.93;
			// I spissene moetes flatene i en skarp vinkel, saa streken maa lenger ut der for aa bli like tykk.
			const double Top = Grow * FMath::Sqrt(1.0 + FMath::Square((1.0 - Shoulder) * Rod.Height / Rod.Radius));
			const double Bottom = Grow * FMath::Sqrt(1.0 + FMath::Square(Waist * Rod.Height / (Narrow * Rod.Radius)));
			const double Side = Grow / FMath::Cos(UE_DOUBLE_PI / Sides);
			TArray<FVector> Corners;
			auto Add = [&](double X, double Y, double Z)
			{
				Corners.Add(FVector(Rod.Foot.X + X + Rod.LeanX * Z, Rod.Foot.Y + Y + Rod.LeanY * Z, Rod.Foot.Z + Z));
			};
			Add(0.0, 0.0, Rod.Height + Top);
			for (int32 Ring = 0; Ring < 2; ++Ring)
			{
				const double Radius = Rod.Radius * (Ring == 0 ? 1.0 : Narrow) + Side;
				for (int32 Index = 0; Index < Sides; ++Index)
				{
					const double Angle = Rod.Turn + UE_DOUBLE_TWO_PI * Index / Sides;
					Add(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Rod.Height * (Ring == 0 ? Shoulder : Waist));
				}
			}
			Add(0.0, 0.0, -Bottom);
			return Corners;
		}

		void AddRod(FShape& Shape, ETier Tier, const FRod& Rod)
		{
			const TArray<FVector> Corners = GetCorners(Rod, 0.0);
			const TArray<FVector> Outer = GetCorners(Rod, Outline);
			const FVector Middle(Rod.Foot.X + Rod.LeanX * Rod.Height * 0.5, Rod.Foot.Y + Rod.LeanY * Rod.Height * 0.5, Rod.Foot.Z + Rod.Height * 0.5);
			auto Add = [&](int32 A, int32 B, int32 C)
			{
				FVector Normal = FVector::CrossProduct(Corners[C] - Corners[A], Corners[B] - Corners[A]).GetSafeNormal();
				if (FVector::DotProduct(Normal, Corners[A] - Middle) < 0.0)
				{
					Swap(B, C);
					Normal = Normal * -1.0;
				}
				Shape.Faces.Add({ { Corners[A], Corners[B], Corners[C] }, GetTone(Tier, Normal) });
				Shape.Line.Add({ { Outer[A], Outer[C], Outer[B] }, LineTone });
			};
			constexpr int32 Upper = 1;
			constexpr int32 Lower = 1 + Sides;
			constexpr int32 Bottom = 1 + 2 * Sides;
			for (int32 Index = 0; Index < Sides; ++Index)
			{
				const int32 Next = (Index + 1) % Sides;
				Add(0, Upper + Index, Upper + Next);
				Add(Upper + Index, Lower + Index, Lower + Next);
				Add(Upper + Index, Lower + Next, Upper + Next);
				Add(Lower + Index, Bottom, Lower + Next);
			}
		}

		/** En mindre som heller ut fra den store. Angle er 0 bort fra kameraet. */
		FRod MakeSide(double Angle, double Radius, double Height, double Away, double Lean)
		{
			FRod Rod;
			Rod.Foot = FVector(FMath::Cos(Angle) * Away, FMath::Sin(Angle) * Away, 10.0);
			Rod.Radius = Radius;
			Rod.Height = Height;
			Rod.Turn = Angle;
			Rod.LeanX = FMath::Cos(Angle) * Lean;
			Rod.LeanY = FMath::Sin(Angle) * Lean;
			return Rod;
		}
	}

	ETier GetTier(int32 Value)
	{
		return Value >= LargeFrom ? ETier::Large : Value >= MediumFrom ? ETier::Medium : ETier::Small;
	}

	FShape Make(ETier Tier)
	{
		FShape Shape;
		FRod Main;
		// En kant litt til siden for kameraet, saa to flater med ulik farge moetes foran.
		Main.Turn = 0.35;
		if (Tier == ETier::Medium)
		{
			Main.Radius = 18.5;
			Main.Height = 104.0;
			AddRod(Shape, Tier, MakeSide(-1.9, 10.5, 50.0, 20.0, 0.32));
		}
		else if (Tier == ETier::Large)
		{
			Main.Radius = 22.0;
			Main.Height = 128.0;
			AddRod(Shape, Tier, MakeSide(-0.9, 14.2, 70.0, 24.0, 0.34));
			AddRod(Shape, Tier, MakeSide(1.5, 12.8, 60.0, 24.0, 0.34));
			AddRod(Shape, Tier, MakeSide(-2.6, 11.5, 50.0, 24.0, 0.34));
		}
		AddRod(Shape, Tier, Main);
		return Shape;
	}

	FColor GetColor(ETier Tier, int32 Tone)
	{
		static const FColor Colors[NumTiers][NumTones + 1] = {
			{ FColor(0xFF, 0xFF, 0xFF), FColor(0xBF, 0xE6, 0xFF), FColor(0x5F, 0xB0, 0xFF), FColor(0x24, 0x70, 0xF0), FColor(0x17, 0x46, 0xB4), FColor(0x0D, 0x1F, 0x5E) },
			{ FColor(0xFF, 0xFF, 0xFF), FColor(0xC9, 0xD6, 0xFF), FColor(0x7D, 0x92, 0xFF), FColor(0x45, 0x50, 0xF0), FColor(0x2F, 0x2F, 0xB0), FColor(0x16, 0x15, 0x54) },
			{ FColor(0xFF, 0xFF, 0xFF), FColor(0xF3, 0xDC, 0xFF), FColor(0xCF, 0x9B, 0xFF), FColor(0xA0, 0x4D, 0xFF), FColor(0x7A, 0x2B, 0xE0), FColor(0x2A, 0x0C, 0x5C) },
		};
		return Colors[static_cast<int32>(Tier)][FMath::Clamp(Tone, 0, LineTone)];
	}
}
