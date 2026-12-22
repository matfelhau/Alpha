#include "FiendeRamme.h"

namespace
{
	/** Halve synsfeltet til kameraet i menyen, se MenyActorPriv::Fov. */
	constexpr double HalfFov = 20.0;
	constexpr double HalfScreen = 960.0;
	constexpr double HalfTall = 540.0;
}

double FiendeRamme::GetPixels(double Depth)
{
	return HalfScreen / ((Shot.X + Depth) * FMath::Tan(FMath::DegreesToRadians(HalfFov)));
}

double FiendeRamme::GetWidest(const FVector& Size)
{
	const double Widest = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Size.X, Size.Y)), Turn - Swing, Turn + Swing);
	const double Angle = FMath::DegreesToRadians(Widest);
	return Size.X * FMath::Sin(Angle) + Size.Y * FMath::Cos(Angle);
}

double FiendeRamme::GetScale(const FVector& Size)
{
	return FMath::Min3(MaxHeight / FMath::Max(Size.Z, 1.0), MaxWidth / FMath::Max(GetWidest(Size), 1.0), MaxLength / FMath::Max3(Size.X, Size.Y, 1.0));
}

FVector FiendeRamme::GetPlace(const FVector2D& Pixel, double Depth)
{
	// Kameraet staar til siden for fienden, og ser rett fram.
	const double Beside = -Shot.Y * HalfScreen / GetPixels(0.0);
	const double Pixels = GetPixels(Depth);
	return FVector(Depth, Beside + (Pixel.X - HalfScreen) / Pixels, Shot.Z + (HalfTall - Pixel.Y) / Pixels);
}

void FiendeRamme::Build(ElementRom::FFlate& Out, const FLinearColor& Tint)
{
	Out.Reset();
	const FVector2D Center(HalfScreen * (1.0 + Shot.Y), CenterY);
	auto Add = [&Out, &Tint, &Center](double Reach, double Thickness)
	{
		// Fire hjoerner ytterst og fire innerst, med to trekanter langs hver side.
		const int32 First = Out.Places.Num();
		for (const double Each : { Reach, Reach - Thickness })
		{
			for (const FVector2D& Corner : { FVector2D(0.0, -1.0), FVector2D(1.0, 0.0), FVector2D(0.0, 1.0), FVector2D(-1.0, 0.0) })
			{
				Out.Places.Add(GetPlace(Center + Corner * Each, Behind));
				Out.Colors.Add(Tint);
			}
		}
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const int32 Next = (Side + 1) % 4;
			Out.Triangles.Append({ First + Side, First + Next, First + 4 + Side, First + Next, First + 4 + Next, First + 4 + Side });
		}
	};
	Add(Radius, 5.0);
	Add(InnerRadius, 2.5);
}
