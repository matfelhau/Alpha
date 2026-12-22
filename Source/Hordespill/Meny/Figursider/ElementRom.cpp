#include "ElementRom.h"

namespace
{
	/** Veggen staar saa langt bak figuren, og gaar i en bue ned i gulvet. */
	constexpr double WallX = 330.0;
	constexpr double Bend = 180.0;
	constexpr double FloorStart = -1200.0;
	constexpr double WallTop = 900.0;
	constexpr double HalfWidth = 2600.0;

	/** Jevnt spredte tall fra 0 til 1, like hver gang. */
	float Spread(int32 Index, int32 Channel)
	{
		uint32 Mix = static_cast<uint32>(Index * 4 + Channel + 1) * 2654435761u;
		Mix = (Mix ^ (Mix >> 15)) * 2246822519u;
		Mix = (Mix ^ (Mix >> 13)) * 3266489917u;
		// Nummeret selv sprer dem bortover, og resten er tilfeldig.
		const float Loose = static_cast<float>((Mix ^ (Mix >> 16)) & 0xFFFFu) / 65536.f;
		return Channel == 0 ? FMath::Frac(0.61803399f * (Index + 1)) : Loose;
	}

	enum class EGang : uint8 { Rise, Fall, Rain, Orbit, Drift };

	EGang GetWay(const FString& Element)
	{
		if (Element == TEXT("Water")) { return EGang::Rain; }
		if (Element == TEXT("Bloom") || Element == TEXT("Ink")) { return EGang::Fall; }
		if (Element == TEXT("Gravity")) { return EGang::Orbit; }
		if (Element == TEXT("Magnetism")) { return EGang::Drift; }
		return EGang::Rise;
	}

	TArray<FVector2f> Round(const FVector2f& Middle, float Radius, float From = 0.f, float To = 1.f, int32 Steps = 14)
	{
		TArray<FVector2f> Points;
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_TWO_PI * FMath::Lerp(From, To, static_cast<float>(Step) / Steps);
			Points.Add(Middle + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * Radius);
		}
		return Points;
	}

	/** Y peker ned, som paa skjermen. */
	TArray<TArray<FVector2f>> MakeShape(const FString& Element)
	{
		using P = FVector2f;
		if (Element == TEXT("Fire"))
		{
			return { { P(0.1f, -1.f), P(0.5f, -0.35f), P(0.68f, 0.25f), P(0.45f, 0.8f), P(0.f, 1.f), P(-0.45f, 0.8f), P(-0.66f, 0.25f), P(-0.45f, -0.2f), P(-0.2f, -0.02f), P(0.1f, -1.f) } };
		}
		if (Element == TEXT("Sound"))
		{
			return { Round(P(-0.42f, 0.68f), 0.3f), { P(-0.12f, 0.68f), P(-0.12f, -0.95f), P(0.62f, -0.6f), P(0.62f, -0.1f) } };
		}
		if (Element == TEXT("Bloom"))
		{
			TArray<P> Flower;
			for (int32 Step = 0; Step <= 40; ++Step)
			{
				const float Angle = UE_TWO_PI * Step / 40.f;
				const float Reach = 0.56f + 0.44f * FMath::Abs(FMath::Cos(2.5f * Angle));
				Flower.Add(P(FMath::Sin(Angle), -FMath::Cos(Angle)) * Reach);
			}
			return { Flower, Round(P(0.f, 0.f), 0.2f, 0.f, 1.f, 8) };
		}
		if (Element == TEXT("Water"))
		{
			return { { P(0.f, -1.f), P(0.42f, -0.1f), P(0.55f, 0.4f), P(0.36f, 0.85f), P(0.f, 1.f), P(-0.36f, 0.85f), P(-0.55f, 0.4f), P(-0.42f, -0.1f), P(0.f, -1.f) } };
		}
		if (Element == TEXT("Time")) { return { { P(-0.62f, -0.95f), P(0.62f, -0.95f) }, { P(0.55f, -0.95f), P(-0.55f, 0.95f) }, { P(-0.62f, 0.95f), P(0.62f, 0.95f) }, { P(0.55f, 0.95f), P(-0.55f, -0.95f) } }; }
		if (Element == TEXT("Gravity")) { return { Round(P(0.f, 0.f), 0.95f), Round(P(0.f, 0.f), 0.35f, 0.f, 1.f, 9) }; }
		if (Element == TEXT("Magnetism"))
		{
			TArray<P> Horseshoe = { P(-0.75f, 0.95f) };
			Horseshoe.Append(Round(P(0.f, -0.2f), 0.75f, -0.25f, 0.25f));
			Horseshoe.Append({ P(0.75f, 0.95f), P(0.32f, 0.95f) });
			Horseshoe.Append(Round(P(0.f, -0.2f), 0.32f, 0.25f, -0.25f, 9));
			Horseshoe.Append({ P(-0.32f, 0.95f), P(-0.75f, 0.95f) });
			return { Horseshoe };
		}
		// En fjaerpenn: bladet, og skaftet gjennom det.
		if (Element == TEXT("Ink")) { return { { P(0.f, 0.7f), P(-0.42f, 0.1f), P(-0.3f, -0.55f), P(0.12f, -1.f), P(0.44f, -0.45f), P(0.36f, 0.15f), P(0.f, 0.7f) }, { P(0.08f, -0.6f), P(0.f, 1.f) } }; }
		return { { P(0.f, -1.f), P(0.3f, 0.f), P(0.f, 1.f), P(-0.3f, 0.f), P(0.f, -1.f) } };
	}
}

void ElementRom::FFlate::Reset()
{
	Places.Reset();
	Colors.Reset();
	Triangles.Reset();
}

FLinearColor ElementRom::GetShade(const FLinearColor& Tint, float Light, double Side, double Height)
{
	const FLinearColor Dark(0.012f, 0.011f, 0.024f);
	// Lysest bak figuren, moerkere oppover og ut mot sidene.
	const float Up = FMath::SmoothStep(120.f, 520.f, static_cast<float>(Height));
	const float Away = static_cast<float>(FMath::Sqrt(FMath::Square(Side) + FMath::Square(Height - 130.0))) / 380.f;
	const float Halo = FMath::Exp(-Away * Away);
	const float Strength = FMath::Lerp(0.14f, 0.03f, Up) + 0.16f * Halo;
	return FMath::Lerp(Dark, Tint * Strength + Dark * 0.6f, FMath::Clamp(Light, 0.f, 1.f)).CopyWithNewOpacity(1.f);
}

void ElementRom::BuildSheet(FFlate& Out, const FLinearColor& Tint, float Light)
{
	Out.Reset();
	// X og Z nedover arket: gulvet, buen og veggen.
	TArray<FVector2D> Profile = { FVector2D(FloorStart, 0.0), FVector2D(-300.0, 0.0), FVector2D(WallX - Bend, 0.0) };
	constexpr int32 BendSteps = 8;
	for (int32 Step = 1; Step <= BendSteps; ++Step)
	{
		const double Angle = UE_DOUBLE_HALF_PI * Step / BendSteps;
		Profile.Add(FVector2D(WallX - Bend + Bend * FMath::Sin(Angle), Bend * (1.0 - FMath::Cos(Angle))));
	}
	constexpr int32 WallSteps = 14;
	for (int32 Step = 1; Step <= WallSteps; ++Step) { Profile.Add(FVector2D(WallX, FMath::Lerp(Bend, WallTop, static_cast<double>(Step) / WallSteps))); }

	constexpr int32 Columns = 40;
	for (int32 Row = 0; Row < Profile.Num(); ++Row)
	{
		for (int32 Column = 0; Column <= Columns; ++Column)
		{
			// Tettest i midten, der lyset skifter mest.
			const double Share = 2.0 * Column / Columns - 1.0;
			const double Side = HalfWidth * Share * FMath::Abs(Share);
			Out.Places.Add(FVector(Profile[Row].X, Side, Profile[Row].Y));
			Out.Colors.Add(GetShade(Tint, Light, Side, Profile[Row].Y));
			if (Row == 0 || Column == 0) { continue; }
			const int32 Here = Row * (Columns + 1) + Column;
			const int32 Below = Here - (Columns + 1);
			Out.Triangles.Append({ Below - 1, Here - 1, Here, Below - 1, Here, Below });
		}
	}
}

void ElementRom::BuildShadow(FFlate& Out, const FLinearColor& Tint, float Light)
{
	Out.Reset();
	constexpr int32 Steps = 32;
	constexpr int32 Rings = 4;
	auto GetColor = [&](float Share, double Side)
	{
		const FLinearColor Floor = GetShade(Tint, Light, Side, 0.0);
		return (Floor * FMath::Lerp(0.3f, 1.f, FMath::SmoothStep(0.f, 1.f, Share))).CopyWithNewOpacity(1.f);
	};
	Out.Places.Add(FVector(0.0, 0.0, 0.6));
	Out.Colors.Add(GetColor(0.f, 0.0));
	for (int32 Ring = 1; Ring <= Rings; ++Ring)
	{
		const float Share = static_cast<float>(Ring) / Rings;
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Step / Steps;
			const double Side = 78.0 * Share * FMath::Cos(Angle);
			Out.Places.Add(FVector(66.0 * Share * FMath::Sin(Angle), Side, 0.6));
			Out.Colors.Add(GetColor(Share, Side));
			const int32 Here = 1 + (Ring - 1) * Steps + Step;
			const int32 Next = 1 + (Ring - 1) * Steps + (Step + 1) % Steps;
			if (Ring == 1) { Out.Triangles.Append({ 0, Here, Next }); }
			else { Out.Triangles.Append({ Here - Steps, Here, Next, Here - Steps, Next, Next - Steps }); }
		}
	}
}

void ElementRom::BuildRays(FFlate& Out, const FLinearColor& Tint)
{
	Out.Reset();
	constexpr int32 NumRays = 14;
	constexpr double Reach = 1500.0;
	constexpr double Inner = 420.0;
	const FLinearColor Dark(0.0105f, 0.0098f, 0.021f);
	const FLinearColor Near = (Tint * 0.2f + Dark).CopyWithNewOpacity(1.f);
	auto Add = [&Out](double Radius, double Angle, const FLinearColor& Color)
	{
		Out.Places.Add(FVector(0.0, Radius * FMath::Sin(Angle), Radius * FMath::Cos(Angle)));
		Out.Colors.Add(Color);
	};
	// Annenhver kile lyser. Kantene deles ikke, saa straalene er skarpe.
	for (int32 Wedge = 0; Wedge < 2 * NumRays; ++Wedge)
	{
		const bool bRay = Wedge % 2 == 0;
		// Straalene er smalere enn moerket mellom dem.
		const double Start = UE_DOUBLE_TWO_PI * (Wedge / 2 + (bRay ? 0.0 : 0.36)) / NumRays;
		const double End = UE_DOUBLE_TWO_PI * (Wedge / 2 + (bRay ? 0.36 : 1.0)) / NumRays;
		const int32 First = Out.Places.Num();
		const FLinearColor Color = bRay ? Near : Dark;
		Add(0.0, Start, Color);
		Add(Inner, Start, Dark);
		Add(Inner, End, Dark);
		Add(Reach, Start, Dark);
		Add(Reach, End, Dark);
		Out.Triangles.Append({ First, First + 1, First + 2, First + 1, First + 3, First + 4, First + 1, First + 4, First + 2 });
	}
}

ElementRom::FSvev ElementRom::GetMote(const FString& Element, int32 Index, float Time)
{
	const EGang Way = GetWay(Element);
	const float Side = 2.f * Spread(Index, 0) - 1.f;
	const float Deep = Spread(Index, 1);
	const float Start = Spread(Index, 2);
	const float Own = Spread(Index, 3);
	const float Speed = (Way == EGang::Rain ? 0.42f : Way == EGang::Orbit ? 0.03f : 0.075f) * (0.7f + 0.6f * Own);
	const float Run = Start + Speed * Time;
	const float Share = FMath::Frac(Run);

	FSvev Mote;
	// Hver fjerde er foran figuren, men bare paa sidene. De som driver tvers over, er alltid bak.
	const bool bFront = Index % 4 == 0 && Way != EGang::Drift;
	Mote.Place.X = bFront ? FMath::Lerp(-260.0, -60.0, static_cast<double>(Deep)) : FMath::Lerp(70.0, 290.0, static_cast<double>(Deep));
	// Det kameraet ser i den dybden, og litt til.
	const double Reach = (840.0 + Mote.Place.X) * 0.4;
	constexpr double MostSway = 34.0;
	Mote.Place.Y = bFront ? FMath::Sign(Side) * FMath::Lerp(ClearWidth + MostSway, Reach, static_cast<double>(FMath::Abs(Side))) : Reach * Side;
	Mote.Size = FMath::Lerp(4.5f, 11.f, Own) * (bFront ? 0.7f : 1.f);
	const double Top = 112.0 + (840.0 + Mote.Place.X) * 0.22;
	const float Sway = FMath::Sin(Time * (0.5f + 0.6f * Own) + 6.f * Start);
	switch (Way)
	{
	case EGang::Rise:
		Mote.Place.Z = FMath::Lerp(8.0, Top, static_cast<double>(Share));
		Mote.Place.Y += 14.0 * Sway;
		Mote.Angle = (Element == TEXT("Time") ? 40.f * Time * (Own - 0.5f) : 0.f) + 14.f * Sway;
		break;
	case EGang::Fall:
		Mote.Place.Z = FMath::Lerp(Top, 8.0, static_cast<double>(Share));
		Mote.Place.Y += MostSway * Sway;
		Mote.Angle = 360.f * Start + 50.f * Time * (Own - 0.5f) + 30.f * Sway;
		break;
	case EGang::Rain:
		Mote.Place.Z = FMath::Lerp(Top, 8.0, static_cast<double>(Share));
		break;
	case EGang::Orbit:
	{
		const double Angle = UE_DOUBLE_TWO_PI * Run;
		Mote.Place = FVector(200.0 + 110.0 * FMath::Sin(Angle), (150.0 + 300.0 * Own) * FMath::Cos(Angle), FMath::Lerp(20.0, 300.0, static_cast<double>(Deep)) + 8.0 * Sway);
		break;
	}
	case EGang::Drift:
		// Alt trekkes samme vei.
		Mote.Place.Y = FMath::Lerp(-Reach, Reach, static_cast<double>(Share));
		Mote.Place.Z = FMath::Lerp(15.0, Top, static_cast<double>(Spread(Index, 0))) + 10.0 * Sway;
		Mote.Angle = 90.f + 10.f * Sway;
		break;
	}
	// Vokser fram og krymper bort, saa ingen dukker opp fra intet. De i ring gaar rundt og rundt.
	if (Way != EGang::Orbit) { Mote.Size *= FMath::SmoothStep(0.f, 0.14f, FMath::Min(Share, 1.f - Share)); }
	return Mote;
}

const TArray<TArray<FVector2f>>& ElementRom::GetShape(const FString& Element)
{
	static TMap<FString, TArray<TArray<FVector2f>>> Shapes;
	if (const TArray<TArray<FVector2f>>* Known = Shapes.Find(Element)) { return *Known; }
	return Shapes.Add(Element, MakeShape(Element));
}

void ElementRom::BuildMotes(FFlate& Out, const FString& Element, const FLinearColor& Tint, float Light, float Grow, float Time)
{
	Out.Reset();
	const TArray<TArray<FVector2f>>& Shape = GetShape(Element);
	for (int32 Index = 0; Index < NumMotes; ++Index)
	{
		const FSvev Mote = GetMote(Element, Index, Time);
		const double Size = Mote.Size * Grow;
		// De bakerste gaar mer i ett med veggen.
		const float Clear = FMath::Lerp(0.8f, 0.42f, FMath::Clamp((static_cast<float>(Mote.Place.X) + 100.f) / 400.f, 0.f, 1.f));
		const FLinearColor Color = FMath::Lerp(GetShade(Tint, Light, Mote.Place.Y, Mote.Place.Z), FMath::Lerp(Tint, FLinearColor::White, 0.15f), Clear * Light).CopyWithNewOpacity(1.f);
		const double Turn = FMath::DegreesToRadians(static_cast<double>(Mote.Angle));
		const double Cos = FMath::Cos(Turn);
		const double Sin = FMath::Sin(Turn);
		for (const TArray<FVector2f>& Line : Shape)
		{
			for (int32 Point = 0; Point < Line.Num(); ++Point)
			{
				// Tvers paa streken i dette punktet.
				const FVector2f Before = Line[FMath::Max(0, Point - 1)];
				const FVector2f After = Line[FMath::Min(Line.Num() - 1, Point + 1)];
				const FVector2f Along = (After - Before).GetSafeNormal();
				const FVector2f Across = FVector2f(-Along.Y, Along.X) * 0.075f;
				for (const float Way : { -1.f, 1.f })
				{
					const FVector2f Place = Line[Point] + Across * Way;
					Out.Places.Add(Mote.Place + FVector(0.0, Place.X * Cos - Place.Y * Sin, -(Place.X * Sin + Place.Y * Cos)) * Size);
					Out.Colors.Add(Color);
				}
				if (Point == 0) { continue; }
				const int32 Here = Out.Places.Num() - 2;
				Out.Triangles.Append({ Here - 2, Here, Here + 1, Here - 2, Here + 1, Here - 1 });
			}
		}
	}
}
