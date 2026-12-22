#include "VaapenRute.h"

namespace VaapenRutePriv
{
	const FLinearColor Gold(FColor(242, 208, 138));
	const FLinearColor Top(FColor(48, 34, 74));
	const FLinearColor Bottom(FColor(21, 23, 43));
	/** Maalene i tegningen er i piksler, der ruten er 324 fra midten til spissen. */
	constexpr double Pixel = VaapenRute::Tall / 324.0;

	FLinearColor Mix(const FLinearColor& From, const FLinearColor& To, double Share)
	{
		return FMath::Lerp(From, To, static_cast<float>(FMath::Clamp(Share, 0.0, 1.0))).CopyWithNewOpacity(1.f);
	}

	/** Side og Up er -1..1 av halve bredden og halve hoeyden. Lyst i fargen til elementet litt under midten. */
	FLinearColor GetFill(double Side, double Up, const FLinearColor& Tint)
	{
		const double Far = FMath::Sqrt(FMath::Square(Side * VaapenRute::Slim * 324.0 / 250.0) + FMath::Square((Up * 324.0 + 40.0) / 290.0));
		const double Glow = 0.22 * FMath::Pow(FMath::Max(0.0, 1.0 - Far), 1.5);
		return Mix(Mix(Top, Bottom, 0.5 - 0.5 * Up), Tint, Glow);
	}

	void AddQuad(ElementRom::FFlate& Out, const FVector (&Corners)[4], const FLinearColor (&Colors)[4])
	{
		const int32 First = Out.Places.Num();
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			Out.Places.Add(Corners[Corner]);
			Out.Colors.Add(Colors[Corner]);
		}
		Out.Triangles.Append({ First, First + 1, First + 2, First, First + 2, First + 3 });
	}

	/** Spissene, med klokka fra toppen. */
	FVector GetTip(int32 Corner, double Radius, double Width, double Depth)
	{
		const FVector2D Way[] = { FVector2D(0.0, 1.0), FVector2D(1.0, 0.0), FVector2D(0.0, -1.0), FVector2D(-1.0, 0.0) };
		return FVector(Depth, Way[Corner % 4].X * Radius * Width, Way[Corner % 4].Y * Radius);
	}

	/** Rammen rundt en rute. Radius og Thick er i piksler. */
	void AddFrame(ElementRom::FFlate& Out, double Radius, double Thick, double Depth, const FLinearColor& Color)
	{
		// Kanten er paa skraa, saa streken er smalere enn forskjellen mellom de to rutene.
		const double Half = 0.5 * Thick * FMath::Sqrt(1.0 + FMath::Square(VaapenRute::Slim)) / VaapenRute::Slim;
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const double Outer = (Radius + Half) * Pixel;
			const double Inner = (Radius - Half) * Pixel;
			AddQuad(Out, { GetTip(Side, Outer, VaapenRute::Slim, Depth), GetTip(Side + 1, Outer, VaapenRute::Slim, Depth), GetTip(Side + 1, Inner, VaapenRute::Slim, Depth), GetTip(Side, Inner, VaapenRute::Slim, Depth) },
				{ Color, Color, Color, Color });
		}
	}
}

void VaapenRute::Build(ElementRom::FFlate& Out, const FLinearColor& Tint)
{
	using namespace VaapenRutePriv;
	Out.Reset();
	// Smaa ruter, saa lyset i midten blir jevnt.
	constexpr int32 Steps = 24;
	auto Place = [](int32 A, int32 B) { return FVector2D(static_cast<double>(A - B) / Steps, static_cast<double>(A + B) / Steps - 1.0); };
	for (int32 A = 0; A < Steps; ++A)
	{
		for (int32 B = 0; B < Steps; ++B)
		{
			const FVector2D Spots[] = { Place(A, B), Place(A + 1, B), Place(A + 1, B + 1), Place(A, B + 1) };
			FVector Corners[4];
			FLinearColor Colors[4];
			for (int32 Corner = 0; Corner < 4; ++Corner)
			{
				Corners[Corner] = FVector(0.0, Spots[Corner].X * Tall * Slim, Spots[Corner].Y * Tall);
				Colors[Corner] = GetFill(Spots[Corner].X, Spots[Corner].Y, Tint);
			}
			AddQuad(Out, Corners, Colors);
		}
	}
	// Hvert lag er litt naermere kameraet enn det forrige.
	const FLinearColor Middle = GetFill(0.0, 0.0, Tint);
	AddFrame(Out, 250.0, 1.8, -0.5, Mix(Middle, Tint, 0.06));
	AddFrame(Out, 170.0, 1.8, -0.5, Mix(Middle, Tint, 0.05));
	AddFrame(Out, 312.0, 1.6, -0.5, Mix(Bottom, Gold, 0.22));
	AddFrame(Out, 341.0, 1.6, -0.5, Mix(Bottom, Gold, 0.45));
	AddFrame(Out, 324.0, 3.6, -1.0, Gold);
	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		const FVector Tip = GetTip(Corner, Tall, Slim, 0.0);
		auto AddStud = [&Out, &Tip](double Size, double Depth, const FLinearColor& Color)
		{
			AddQuad(Out, { Tip + GetTip(0, Size * Pixel, 1.0, Depth), Tip + GetTip(1, Size * Pixel, 1.0, Depth), Tip + GetTip(2, Size * Pixel, 1.0, Depth), Tip + GetTip(3, Size * Pixel, 1.0, Depth) }, { Color, Color, Color, Color });
		};
		AddStud(17.0, -1.5, Bottom);
		AddStud(12.0, -2.0, Gold);
	}
}
