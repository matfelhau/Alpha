#include "EffektForm.h"

#include "../AbilitySim.h"
#include "../ElementEffects.h"
#include "../Meadow/MeadowSim.h"
#include "EffektMesh.h"
#include "Math/RandomStream.h"

namespace EffektFormPriv
{
	/** Over gresset, som ellers stikker gjennom. */
	constexpr double Ground = 30.0;
	/** Avstanden mellom lagene i en form, mot kameraet. */
	constexpr double Step = 1.6;
	/** Rekkevidden formene er tegnet for. */
	constexpr double DrawnRadius = 420.0;

	/** Fargene i skissene, moerkest foerst. */
	const FColor Fire[] = { FEffektMesh::Paint(FColor(0xB8, 0x1C, 0x10)), FEffektMesh::Paint(FColor(0xFF, 0x4D, 0x12)), FEffektMesh::Paint(FColor(0xFF, 0xA5, 0x1F)), FEffektMesh::Paint(FColor(0xFF, 0xF2, 0xB0)) };
	const FColor Vine[] = { FEffektMesh::Paint(FColor(0x14, 0x53, 0x2B)), FEffektMesh::Paint(FColor(0x5F, 0xC5, 0x2E)), FEffektMesh::Paint(FColor(0xD8, 0xFF, 0x7A)) };
	const FColor Petal[] = { FEffektMesh::Paint(FColor(0xA3, 0x19, 0x5B)), FEffektMesh::Paint(FColor(0xFF, 0x5F, 0x9E)), FEffektMesh::Paint(FColor(0xFF, 0x9C, 0xC4)), FEffektMesh::Paint(FColor(0xFF, 0xF0, 0xF4)) };
	const FColor Leaf[] = { FEffektMesh::Paint(FColor(0x14, 0x53, 0x2B)), FEffektMesh::Paint(FColor(0x3F, 0xA0, 0x32)), FEffektMesh::Paint(FColor(0x86, 0xDC, 0x3C)), FEffektMesh::Paint(FColor(0xE2, 0xFF, 0x94)) };
	const FColor PetalRoot = FEffektMesh::Paint(FColor(0xFF, 0xF6, 0xC9));
	const FColor Pollen = FEffektMesh::Paint(FColor(0xFF, 0xD2, 0x3C));
	const FColor PollenLight = FEffektMesh::Paint(FColor(0xFF, 0xFB, 0xE0));
	/** Strek, magenta og nesten hvit kjerne. */
	const FColor Sound[] = { FEffektMesh::Paint(FColor(0x3D, 0x0A, 0x45)), FEffektMesh::Paint(FColor(0xF0, 0x16, 0xB6)), FEffektMesh::Paint(FColor(0xFF, 0xF3, 0xFD)) };
	const FColor SoundLow = FEffektMesh::Paint(FColor(0xC4, 0x0A, 0x9F));
	const FColor SoundHigh = FEffektMesh::Paint(FColor(0xFF, 0x3F, 0xD9));
	const FColor Shock[] = { FEffektMesh::Paint(FColor(0x3B, 0x0D, 0x78)), FEffektMesh::Paint(FColor(0xFF, 0x2A, 0xA6)), FEffektMesh::Paint(FColor(0xFF, 0xE3, 0xF5)), FEffektMesh::Paint(FColor(0xFF, 0x62, 0xBF)) };
	const FColor White = FEffektMesh::Paint(FColor(0xFF, 0xFF, 0xFF));
	/** Gress som er svidd, og gloer fra varm til kald. */
	const FColor Scorched = FEffektMesh::Paint(FColor(0x55, 0x4E, 0x22));
	const FColor EmberEdge = FEffektMesh::Paint(FColor(0x4A, 0x14, 0x14));
	const FColor EmberWarm = FEffektMesh::Paint(FColor(0xD8, 0x34, 0x0F));
	const FColor EmberCold = FEffektMesh::Paint(FColor(0x9C, 0x24, 0x12));
	const FColor EmberLight = FEffektMesh::Paint(FColor(0xFF, 0x6A, 0x1A));

	double Mix(double From, double To, double Share) { return From + (To - From) * Share; }
	double Unit(double Value) { return FMath::Clamp(Value, 0.0, 1.0); }
	/** Retningen paa bakken: 0 er mot hoeyre paa skjermen, og en kvart runde er oppover. */
	FVector Around(double Angle) { return FVector(FMath::Sin(Angle), FMath::Cos(Angle), 0.0); }
	FVector Up(double Height) { return FVector(0.0, 0.0, Height); }
	/** Spiss i begge ender, 0..1. */
	double Leafy(double Share, double Power) { return FMath::Pow(FMath::Max(0.0, FMath::Sin(UE_DOUBLE_PI * Unit(Share))), Power); }

	// --- Ild ---

	struct FFlame
	{
		FVector Foot = FVector::ZeroVector;
		double HalfWide = 20.0;
		double Tall = 100.0;
		/** Hvor langt spissen heller, delt paa hoeyden. */
		FVector Lean = FVector::ZeroVector;
		double Sway = 0.0;
		double Phase = 0.0;
		bool bSmall = false;
	};

	void DrawFlame(FEffektMesh& Mesh, const FFlame& Flame, double Clock)
	{
		if (Flame.Tall < 4.0) { return; }
		constexpr double Lengths[] = { 1.0, 0.9, 0.64, 0.36 };
		constexpr double Wides[] = { 1.0, 0.8, 0.5, 0.23 };
		constexpr int32 MaxCount = 11;
		const int32 Count = Flame.bSmall ? 7 : MaxCount;
		const FVector Side = FVector(-Flame.Lean.Y, Flame.Lean.X, 0.0).GetSafeNormal();
		const double Tall = Flame.Tall * (1.0 + 0.1 * FMath::Sin(Clock * 17.0 + Flame.Phase));
		for (int32 Layer = 0; Layer < (Flame.bSmall ? 3 : 4); ++Layer)
		{
			FVector Path[MaxCount];
			double Widths[MaxCount];
			for (int32 Index = 0; Index < Count; ++Index)
			{
				// De to foerste radene er den runde foten.
				const double Share = Index < 2 ? 0.0 : static_cast<double>(Index - 1) / (Count - 2);
				const double T = Share * Lengths[Layer];
				const double Bend = 0.55 * T * T + 0.45 * T;
				const double Wave = Flame.Sway * Flame.HalfWide * 1.1 * FMath::Sin(T * 3.6 + 0.2 + 0.7 * FMath::Sin(Clock * 8.0 + Flame.Phase)) * T;
				Path[Index] = Flame.Foot + Flame.Lean * (Tall * Bend) + Side * Wave + Up(Tall * T - (Index == 0 ? Flame.HalfWide * Wides[Layer] * 0.55 : 0.0));
				const double Belly = Share < 0.22 ? Mix(0.78, 1.0, FMath::Sin(Share / 0.22 * UE_DOUBLE_HALF_PI)) : FMath::Pow(1.0 - (Share - 0.22) / 0.78, 0.85) * (1.0 + 0.18 * FMath::Sin(Share * 7.0 + Flame.Phase - Clock * 9.0) * (1.0 - Share));
				Widths[Index] = Flame.HalfWide * Wides[Layer] * (Index == 0 ? 0.35 : Belly);
			}
			Mesh.Ribbon(Path, Widths, Count, Fire[Layer], Layer * Step, Layer == 0 ? FEffektMesh::Outline : 0.0);
		}
	}

	/** En gnist eller en gloed i tre farger. Way er retningen og lengden. */
	void DrawSpark(FEffektMesh& Mesh, const FVector& Center, const FVector& Way, double HalfWide)
	{
		constexpr int32 Count = 5;
		constexpr double Sizes[] = { 1.0, 0.72, 0.4 };
		for (int32 Layer = 0; Layer < 3; ++Layer)
		{
			FVector Path[Count];
			double Widths[Count];
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const double Share = static_cast<double>(Index) / (Count - 1);
				Path[Index] = Center + Way * ((Share - 0.5) * Sizes[Layer]);
				Widths[Index] = HalfWide * Sizes[Layer] * Leafy(FMath::Pow(Share, 0.7), 0.9);
			}
			Mesh.Ribbon(Path, Widths, Count, Fire[Layer], Layer * Step, Layer == 0 ? 0.6 * FEffektMesh::Outline : 0.0);
		}
	}

	/** Et baand rundt midten, med Detail rader paa en hel runde. Wide og Off er halve bredden og avviket fra radien, i cm. */
	void DrawRing(FEffektMesh& Mesh, const FVector& Center, double Radius, double From, double Length, int32 Detail, const FColor& Color, double Lift, double Grow, TFunctionRef<double(double)> Wide, TFunctionRef<double(double)> Off)
	{
		constexpr int32 MaxCount = 193;
		const int32 Count = FMath::Clamp(FMath::CeilToInt(static_cast<float>(FMath::Abs(Length) / UE_DOUBLE_TWO_PI * Detail)) + 1, 7, MaxCount);
		FVector Left[MaxCount];
		FVector Right[MaxCount];
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const double Share = static_cast<double>(Index) / (Count - 1);
			const double Angle = From + Length * Share;
			const FVector Out = Around(Angle);
			const double Middle = Radius + Off(Angle);
			const double Half = Wide(Share) + Grow;
			Left[Index] = Center + Out * (Middle + Half);
			Right[Index] = Center + Out * (Middle - Half);
		}
		Mesh.Sheet(Left, Right, Count, Color, Lift);
	}

	void DrawFireBurst(FEffektMesh& Mesh, const FVector& Center, double Radius, double Rise, double Fall, double Age, double Clock)
	{
		constexpr int32 Flames = 26;
		FRandomStream Random(909);
		const double Scale = Radius / DrawnRadius;
		const double R = Radius * Mix(0.35, 1.0, Rise);
		const double Tall = Rise * Fall;
		// Gloer som suges utover fra midten.
		for (int32 Index = 0; Index < 18; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Index / 18.0 + Random.FRandRange(-0.06f, 0.06f);
			const double Place = (Random.FRandRange(230.f, 270.f) + 260.0 * Age) * Scale * Mix(0.4, 1.0, Rise);
			if (Place > 0.9 * R || Fall < 0.05) { continue; }
			const FVector Way = (Around(Angle) + Around(Angle + UE_DOUBLE_HALF_PI) * 0.7).GetSafeNormal();
			DrawSpark(Mesh, Center + Around(Angle) * Place + Up(Ground), Way * (60.0 * Scale * Fall), 7.0 * Scale * Fall);
		}
		constexpr double Bands[] = { 15.0, 12.5, 6.0 };
		for (int32 Layer = 0; Layer < 3; ++Layer)
		{
			DrawRing(Mesh, Center + Up(Ground), R, 0.0, UE_DOUBLE_TWO_PI, 96, Fire[Layer], Layer * Step, Layer == 0 ? FEffektMesh::Outline : 0.0,
				[&](double Share) { return Bands[Layer] * Fall * (0.65 + 0.35 * FMath::Sin(Share * UE_DOUBLE_TWO_PI * 13.0)); },
				[&](double Angle) { return 7.0 * FMath::Sin(Angle * 9.0 + 1.0); });
		}
		for (int32 Index = 0; Index < Flames; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Index / Flames + Random.FRandRange(-0.045f, 0.045f);
			const int32 Kind = Index % 3;
			const double Right = FMath::Cos(Angle);
			const double Away = FMath::Sin(Angle);
			// De naermeste heller mer til siden og er litt smalere, saa man ser inn i ringen.
			const double Near = Unit((0.25 - Away) / 0.9);
			const double High = (Kind == 0 ? Random.FRandRange(166.f, 192.f) : Kind == 1 ? Random.FRandRange(116.f, 140.f) : Random.FRandRange(82.f, 102.f)) * Mix(1.0, 0.88, Near) * Scale * Tall;
			const double Wide = (Kind == 0 ? 38.0 : Kind == 1 ? 30.0 : 24.0) * Mix(1.0, 0.86, Near) * Scale * Mix(0.5, 1.0, Tall);
			FFlame Flame;
			Flame.Foot = Center + Around(Angle) * R + Up(Ground);
			Flame.HalfWide = Wide;
			Flame.Tall = High;
			Flame.Lean = FVector(Away > 0.0 ? 0.45 * Away : -0.28 * Away + 0.1 * Right, Right * Mix(0.52, 0.42, Near), 0.0) * Mix(0.4, 1.0, Rise);
			Flame.Sway = Random.FRandRange(0.5f, 1.f);
			Flame.Phase = Random.FRandRange(0.f, UE_TWO_PI);
			DrawFlame(Mesh, Flame, Clock);
			FFlame Small = Flame;
			Small.Foot = Center + Around(Angle + 0.115) * (R - 9.0 * Scale) + Up(Ground);
			Small.HalfWide = 20.0 * Scale * Mix(0.5, 1.0, Tall);
			Small.Tall = 0.45 * High;
			Small.Phase += 2.0;
			Small.bSmall = true;
			DrawFlame(Mesh, Small, Clock);
			if (Kind != 0) { continue; }
			const FVector Way = (Flame.Lean * 0.8 + Up(0.7)).GetSafeNormal();
			DrawSpark(Mesh, Flame.Foot + Flame.Lean * (High * 1.3) + Up(High * 1.1 + 150.0 * Age), Way * (38.0 * Scale * Fall), 7.0 * Scale * Fall);
		}
	}

	// --- Blomster ---

	struct FBlade
	{
		FVector Foot = FVector::ZeroVector;
		/** Enhetsvektor paa bakken. */
		FVector Out = FVector(0.0, 1.0, 0.0);
		double HalfWide = 20.0;
		/** Hvor langt ut og hvor hoeyt spissen naar. */
		double Reach = 60.0;
		double Tall = 60.0;
		double Cup = 0.35;
		double Skew = 0.0;
		/** Hvor bred den er ved foten, 0..1. */
		double Base = 0.06;
		bool bLeaf = false;
		bool bRoot = false;
	};

	/** Et kronblad eller et blad: strek, grunnfarge, lys halvdel og lys kant. */
	void DrawBlade(FEffektMesh& Mesh, const FBlade& Blade, double Lift = 0.0)
	{
		if (Blade.HalfWide < 1.0) { return; }
		// De smaa trenger faerre rader.
		constexpr int32 MaxCount = 9;
		const int32 Count = Blade.bRoot ? MaxCount : Blade.bLeaf ? 7 : 6;
		const FColor* Tones = Blade.bLeaf ? Leaf : Petal;
		const FVector Side(-Blade.Out.Y, Blade.Out.X, 0.0);
		FVector Left[MaxCount];
		FVector Right[MaxCount];
		FVector Middle[MaxCount];
		FVector Inner[MaxCount];
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const double T = static_cast<double>(Index) / (Count - 1);
			const double Half = Blade.HalfWide * Leafy(FMath::Pow(Mix(Blade.Base, 1.0, T), Blade.bLeaf ? 0.82 : Blade.bRoot ? 1.45 : 1.15), Blade.bLeaf ? 0.95 : Blade.bRoot ? 0.45 : 0.7);
			Middle[Index] = Blade.Foot + Blade.Out * (Blade.Reach * (0.25 * T + 0.75 * T * T)) + Side * (Blade.Skew * T * T) + Up(Blade.Tall * (1.25 * T - 0.25 * T * T * T));
			const FVector Curl = Blade.Out * (-Blade.Cup * Half) + Up(0.3 * Blade.Cup * Half);
			Left[Index] = Middle[Index] + Side * Half + Curl;
			Right[Index] = Middle[Index] - Side * Half + Curl;
		}
		if (Blade.Cup * Blade.HalfWide < 5.0)
		{
			Mesh.Sheet(Left, Right, Count, Tones[0], Lift, FEffektMesh::Outline);
			Mesh.Sheet(Left, Right, Count, Tones[1], Lift + Step);
		}
		else
		{
			// Skaalformen maa brettes i midten, ellers ligger flaten foran det lyse.
			Mesh.Sheet(Left, Middle, Count, Tones[0], Lift, FEffektMesh::Outline);
			Mesh.Sheet(Middle, Right, Count, Tones[0], Lift, FEffektMesh::Outline);
			Mesh.Sheet(Left, Middle, Count, Tones[1], Lift + Step);
			Mesh.Sheet(Middle, Right, Count, Tones[1], Lift + Step);
		}
		// Lyset kommer fra venstre paa skjermen.
		const FVector* Lit = Left[Count / 2].Y < Right[Count / 2].Y ? Left : Right;
		Mesh.Sheet(Lit, Middle, Count, Tones[2], Lift + 2.0 * Step);
		for (int32 Index = 0; Index < Count; ++Index) { Inner[Index] = Lit[Index] + (Middle[Index] - Lit[Index]) * 0.28; }
		Mesh.Sheet(Lit + 2, Inner + 2, Count - 2, Tones[3], Lift + 3.0 * Step);
		if (!Blade.bRoot) { return; }
		constexpr int32 Root = 6;
		FVector From[Root];
		FVector To[Root];
		for (int32 Index = 0; Index < Root; ++Index)
		{
			const double Share = 0.5 * (1.0 - static_cast<double>(Index) / (Root - 1));
			From[Index] = Middle[Index] + (Left[Index] - Middle[Index]) * Share;
			To[Index] = Middle[Index] + (Right[Index] - Middle[Index]) * Share;
		}
		Mesh.Sheet(From, To, Root, PetalRoot, Lift + 4.0 * Step);
	}

	/** Open er 0 for en knopp og 1 for en aapen blomst. */
	void DrawFlower(FEffektMesh& Mesh, const FVector& Place, double Radius, double Turn, double Open)
	{
		if (Radius < 3.0) { return; }
		for (int32 Index = 0; Index < 5; ++Index)
		{
			FBlade Blade;
			Blade.Foot = Place;
			Blade.Out = Around(Turn + UE_DOUBLE_TWO_PI * Index / 5.0);
			Blade.HalfWide = 0.52 * Radius;
			Blade.Reach = Radius * Open;
			Blade.Tall = Radius * (1.15 - 0.75 * Open);
			Blade.Cup = 0.25;
			Blade.Base = 0.1;
			DrawBlade(Mesh, Blade);
		}
		const FVector Heart = Place + Up(0.25 * Radius);
		Mesh.Disc(Heart, 0.30 * Radius, Petal[0], 0.35 * Radius);
		Mesh.Disc(Heart, 0.235 * Radius, Pollen, 0.35 * Radius + Step);
		Mesh.Disc(Heart, 0.10 * Radius, PollenLight, 0.35 * Radius + 2.0 * Step);
	}

	/** En ranke: strek, groenn og en lys stripe. */
	void DrawVine(FEffektMesh& Mesh, const FVector* Path, const double* Widths, int32 Count)
	{
		constexpr int32 MaxCount = 160;
		if (Count > MaxCount) { return; }
		double Thin[MaxCount];
		for (int32 Index = 0; Index < Count; ++Index) { Thin[Index] = 0.34 * Widths[Index]; }
		Mesh.Ribbon(Path, Widths, Count, Vine[0], 0.0, FEffektMesh::Outline);
		Mesh.Ribbon(Path, Widths, Count, Vine[1], Step);
		Mesh.Ribbon(Path, Thin, Count, Vine[2], 2.0 * Step);
	}

	struct FPetal
	{
		FVector Foot = FVector::ZeroVector;
		/** Enhetsvektor paa bakken. */
		FVector Out = FVector(0.0, 1.0, 0.0);
		double Long = 100.0;
		double HalfWide = 40.0;
		double Tall = 40.0;
		/** Hvor mye den boeyer til siden, delt paa lengden. */
		double Bend = 0.0;
		bool bRoot = true;
	};

	/** Et stort, mykt kronblad med hakk i tuppen: en lys og en moerk halvdel, en lys kant og en gul rot. */
	void DrawPetal(FEffektMesh& Mesh, const FPetal& Shape)
	{
		if (Shape.HalfWide < 1.0) { return; }
		constexpr int32 MaxCount = 12;
		const int32 Count = Shape.bRoot ? MaxCount : 7;
		const FVector Side(-Shape.Out.Y, Shape.Out.X, 0.0);
		FVector Left[MaxCount];
		FVector Right[MaxCount];
		FVector Middle[MaxCount];
		auto Spine = [&](double T) { return Shape.Foot + Shape.Out * (Shape.Long * (T - 0.12 * T * T)) + Side * (Shape.Bend * Shape.Long * T * T) + Up(Shape.Tall * FMath::Sin(UE_DOUBLE_PI * 0.62 * T)); };
		for (int32 Index = 0; Index < Count; ++Index)
		{
			// Tettest mot tuppen, der den er rundest.
			const double Even = static_cast<double>(Index) / (Count - 1);
			const double T = 1.0 - FMath::Pow(1.0 - Even, 1.5);
			const double Half = Shape.HalfWide * FMath::Pow(FMath::Max(0.0, FMath::Sin(UE_DOUBLE_PI * FMath::Pow(Mix(0.05, 0.985, T), 1.28))), 0.72);
			const FVector Edge = Spine(T) + Up(0.16 * Half);
			Left[Index] = Edge + Side * Half;
			Right[Index] = Edge - Side * Half;
			Middle[Index] = Spine(0.88 * T);
		}
		Mesh.Sheet(Left, Middle, Count, Petal[0], 0.0, FEffektMesh::Outline);
		Mesh.Sheet(Middle, Right, Count, Petal[0], 0.0, FEffektMesh::Outline);
		Mesh.Sheet(Left, Middle, Count, Petal[2], Step);
		Mesh.Sheet(Middle, Right, Count, Petal[2], Step);
		// Lyset kommer fra venstre paa skjermen.
		const bool bLeftLit = Left[Count / 2].Y < Right[Count / 2].Y;
		const FVector* Lit = bLeftLit ? Left : Right;
		const FVector* Dark = bLeftLit ? Right : Left;
		FVector Inner[MaxCount];
		for (int32 Index = 0; Index < Count; ++Index) { Inner[Index] = Middle[Index] + (Dark[Index] - Middle[Index]) * 0.18; }
		Mesh.Sheet(Dark, Inner, Count, Petal[1], 2.0 * Step);
		const int32 First = Count / 3;
		const int32 Shine = Count - First - 1;
		for (int32 Index = 0; Index < Shine; ++Index) { Inner[Index] = Lit[First + Index] + (Middle[First + Index] - Lit[First + Index]) * (0.26 * FMath::Sin(UE_DOUBLE_PI * Index / (Shine - 1))); }
		Mesh.Sheet(Lit + First, Inner, Shine, Petal[3], 2.0 * Step);
		if (!Shape.bRoot) { return; }
		constexpr int32 Root = 6;
		FVector From[Root];
		FVector To[Root];
		for (int32 Index = 0; Index < Root; ++Index)
		{
			const double Share = 0.5 * (1.0 - static_cast<double>(Index) / (Root - 1));
			From[Index] = Middle[Index] + (Left[Index] - Middle[Index]) * Share;
			To[Index] = Middle[Index] + (Right[Index] - Middle[Index]) * Share;
		}
		Mesh.Sheet(From, To, Root, PetalRoot, 3.0 * Step);
	}

	void DrawBloomBurst(FEffektMesh& Mesh, const FVector& Center, double Radius, double Rise, double Fall, double Age)
	{
		constexpr int32 Slots = 11;
		constexpr double Sizes[Slots] = { 1.12, 0.80, 1.0, 0.72, 1.08, 0.86, 0.95, 0.70, 1.05, 0.78, 0.98 };
		constexpr double Nudge[] = { 0.05, -0.06, 0.02, 0.07, -0.04 };
		constexpr double Bends[] = { 0.22, -0.18, 0.30, -0.26 };
		FRandomStream Random(4242);
		const double Scale = Radius / DrawnRadius;
		// Rankene ligger 12 prosent innenfor rekkevidden, og kronbladene naar ut til den.
		const double R = 0.88 * Radius * Mix(0.35, 1.0, Rise);
		const double Size = Scale * Rise * Fall;
		const FVector Floor = Center + Up(Ground);

		constexpr int32 RingCount = 133;
		FVector Path[RingCount];
		double Widths[RingCount];
		for (const double Strand : { 1.0, -1.0 })
		{
			for (int32 Index = 0; Index < RingCount; ++Index)
			{
				const double Angle = UE_DOUBLE_TWO_PI * Index / (RingCount - 1);
				Path[Index] = Floor + Around(Angle) * (R + Strand * 12.5 * Scale * FMath::Sin(Angle * 11.0)) + Up(5.5 * Strand * FMath::Cos(Angle * 11.0));
				Widths[Index] = 6.4 * Scale * Fall;
			}
			DrawVine(Mesh, Path, Widths, RingCount);
		}
		// Fire tynne skudd inn mot midten, hvert med et blad.
		for (int32 Shoot = 0; Shoot < 4; ++Shoot)
		{
			constexpr int32 Count = 16;
			const double Start = UE_DOUBLE_TWO_PI * Shoot / 4.0 + 0.75;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const double T = static_cast<double>(Index) / (Count - 1);
				Path[Index] = Floor + Around(Start + 0.85 * (1.0 - T) * Rise) * (R * Mix(0.6, 1.0, 1.0 - FMath::Pow(T, 1.6)));
				Widths[Index] = 6.4 * Scale * Fall * FMath::Min(1.0, 4.0 * (1.0 - T)) * Mix(1.0, 0.4, T);
			}
			DrawVine(Mesh, Path, Widths, Count);
			FBlade Blade;
			Blade.Foot = Path[10];
			Blade.Out = Around(Start + 0.3 - 1.0);
			Blade.HalfWide = 14.0 * Size;
			Blade.Reach = 52.0 * Size;
			Blade.Tall = 18.0 * Size;
			Blade.Cup = 0.15;
			Blade.bLeaf = true;
			DrawBlade(Mesh, Blade);
		}
		for (int32 Slot = 0; Slot < Slots; ++Slot)
		{
			const double Kind = Sizes[Slot];
			const double Angle = UE_DOUBLE_TWO_PI * (Slot + 0.35) / Slots + Nudge[Slot % 5];
			const double Near = Unit(-FMath::Sin(Angle));
			const double Big = Kind * Size;
			FPetal Shape;
			Shape.Foot = Floor + Around(Angle) * R;
			// Knoppene staar rett opp og faller utover naar de aapner seg.
			const double Opening = Mix(0.35, 1.0, Rise);
			if (Kind > 0.94 && Near < 0.8)
			{
				FPetal Behind = Shape;
				Behind.Foot = Shape.Foot - Mesh.Toward(Shape.Foot, 4.0);
				Behind.Out = Around(Angle + (Slot % 2 ? 0.42 : -0.42));
				Behind.Long = 100.0 * Big * Mix(1.0, 0.72, Near) * Opening;
				Behind.HalfWide = 36.0 * Big;
				Behind.Tall = 41.0 * Big * Mix(1.0, 0.5, Near) / Opening;
				Behind.Bend = Slot % 2 ? -0.2 : 0.2;
				DrawPetal(Mesh, Behind);
			}
			Shape.Foot = Shape.Foot + Mesh.Toward(Shape.Foot, 4.0);
			Shape.Out = Around(Angle);
			Shape.Long = 137.0 * Big * Mix(1.0, 0.8, Near) * Opening;
			Shape.HalfWide = 49.0 * Big;
			Shape.Tall = Mix(74.0, 22.0, Near) * Big / Opening;
			Shape.Bend = Bends[Slot % 4];
			DrawPetal(Mesh, Shape);

			// Et par blader, en liten blomst eller en knopp i mellomrommet, paa tur.
			const double Between = UE_DOUBLE_TWO_PI * (Slot + 0.86) / Slots;
			const FVector Place = Floor + Around(Between) * R;
			auto Green = [&](double Turn, double Share)
			{
				FBlade Blade;
				Blade.Foot = Place;
				Blade.Out = Around(Between + Turn);
				Blade.HalfWide = 21.0 * Share * Size;
				Blade.Reach = 81.0 * Share * Size * Mix(1.0, 0.8, Unit(-FMath::Sin(Between)));
				Blade.Tall = 22.0 * Size;
				Blade.Cup = 0.12;
				Blade.Skew = (Turn > 0.0 ? 18.0 : -18.0) * Size;
				Blade.bLeaf = true;
				DrawBlade(Mesh, Blade);
			};
			if (Slot % 3 == 0)
			{
				Green(0.55, 1.0);
				Green(-0.55, 0.8);
				continue;
			}
			Green(Slot % 3 == 1 ? 0.5 : -0.45, Slot % 3 == 1 ? 0.8 : 0.95);
			DrawFlower(Mesh, Place + Up(18.0 * Size), (Slot % 3 == 1 ? 45.0 : 30.0) * Size, 0.9 * Slot, Mix(0.3, Slot % 3 == 1 ? 0.95 : 0.8, Rise));
		}
		// Loese kronblader som driver ut og ned.
		for (int32 Index = 0; Index < 13; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Index / 13.0 + Random.FRandRange(-0.2f, 0.2f);
			const double Place = Random.FRandRange(145.f, 220.f);
			const double High = Random.FRandRange(28.f, 95.f);
			const double Turn = Random.FRandRange(0.f, UE_TWO_PI);
			const double Long = Random.FRandRange(32.f, 44.f) * Size;
			FPetal Loose;
			Loose.Foot = Floor + Around(Angle) * (R + (Place + 120.0 * Age) * Scale * Rise) + Up(High * (1.0 - 0.6 * Age) * Rise);
			Loose.Out = Around(Turn + 2.5 * Age);
			Loose.Long = Long;
			Loose.HalfWide = 0.42 * Long;
			Loose.Tall = 0.3 * Long;
			Loose.Bend = 0.3;
			Loose.bRoot = false;
			DrawPetal(Mesh, Loose);
		}
	}

	// --- Lyd ---

	/** En soeyle som staar i bakken: strek, magenta og en lys kjerne. */
	void DrawBar(FEffektMesh& Mesh, const FVector& Foot, double HalfWide, double Tall)
	{
		if (HalfWide < 1.0) { return; }
		const FVector Low = Foot - Up(HalfWide);
		const FVector Top = Foot + Up(Tall + HalfWide);
		Mesh.Pill(Low, Top, HalfWide, Sound[0], Sound[0], 0.0, FEffektMesh::Outline);
		Mesh.Pill(Low, Top, HalfWide, SoundLow, SoundHigh, Step);
		Mesh.Pill(Foot + Up(0.26 * Tall - 0.4 * HalfWide), Foot + Up(Tall + 0.4 * HalfWide), 0.4 * HalfWide, Sound[2], Sound[2], 2.0 * Step);
	}

	/** Vinkler med omtrent like langt mellom paa skjermen, der ringen er flatere enn den er bred. Den foerste er lengst bak. */
	template <int32 Count>
	void SpreadOnScreen(double (&Out)[Count])
	{
		constexpr int32 Steps = 720;
		double Length = 0.0;
		auto Piece = [](int32 Index)
		{
			const double Angle = UE_DOUBLE_HALF_PI + UE_DOUBLE_TWO_PI * (Index + 0.5) / Steps;
			return FMath::Sqrt(FMath::Square(FMath::Sin(Angle)) + FMath::Square(0.44 * FMath::Cos(Angle)));
		};
		for (int32 Index = 0; Index < Steps; ++Index) { Length += Piece(Index); }
		double At = 0.0;
		int32 Next = 0;
		for (int32 Index = 0; Index < Steps && Next < Count; ++Index)
		{
			if (At >= Length * Next / Count) { Out[Next++] = UE_DOUBLE_HALF_PI + UE_DOUBLE_TWO_PI * Index / Steps; }
			At += Piece(Index);
		}
		for (; Next < Count; ++Next) { Out[Next] = UE_DOUBLE_HALF_PI + UE_DOUBLE_TWO_PI * Next / Count; }
	}

	void DrawSoundBurst(FEffektMesh& Mesh, const FVector& Center, double Radius, double Rise, double Fall, double Clock)
	{
		constexpr int32 Bars = 44;
		constexpr double Beat[] = { 1.0, 0.62, 0.30, 0.62 };
		const double Scale = Radius / DrawnRadius;
		const double R = Radius * Mix(0.35, 1.0, Rise);
		const FVector Floor = Center + Up(Ground);
		auto Still = [](double) { return 0.0; };
		constexpr double Bands[] = { 11.5, 11.5, 3.9 };
		for (int32 Layer = 0; Layer < 3; ++Layer)
		{
			DrawRing(Mesh, Floor, R, 0.0, UE_DOUBLE_TWO_PI, 144, Sound[Layer], (Layer - 3) * Step, Layer == 0 ? FEffektMesh::Outline : 0.0, [&](double) { return Bands[Layer] * Scale * Fall; }, Still);
		}
		double Angles[Bars];
		SpreadOnScreen(Angles);
		for (int32 Index = 0; Index < Bars; ++Index)
		{
			// Paa sidene staar de bak hverandre, saa der er de lavere.
			const double Low = 1.0 - 0.74 * FMath::Pow(FMath::Abs(FMath::Cos(Angles[Index])), 2.6);
			const double Pulse = 0.88 + 0.12 * FMath::Sin(Clock * 22.0 + Index * 0.8);
			DrawBar(Mesh, Floor + Around(Angles[Index]) * R, 12.0 * Scale * Mix(0.4, 1.0, Fall), (11.0 + 140.0 * Beat[Index % 4] * Low * Pulse) * Scale * Rise * Fall);
		}
	}

	// --- Sporene ---

	/** Et punkt i sporet slik det tegnes. */
	struct FStop
	{
		FVector Place = FVector::ZeroVector;
		/** Retningen hun loep, og tvers paa den. */
		FVector Way = FVector::ZeroVector;
		FVector Side = FVector::ZeroVector;
		/** Fort opp, og ned den siste biten, saa man ser hvor det snart er trygt. */
		double Strength = 0.0;
		double Old = 0.0;
		/** Svidd gress: vokser der flammene er lave, og krymper mens gloerne slukner. */
		double Burnt = 0.0;
		/** 0 til skaden er over, saa mot 1 mens gloerne slukner. */
		double Cold = 0.0;
		/** 1 naermest henne, og mot 0 der flammene er lave. */
		double Lively = 1.0;
		/** Bredden paa baandet under flammene. */
		double Band = 0.0;
		int32 Number = 0;
	};

	/** Fra From og til sporet slutter. Gir plassen etter det siste punktet. */
	int32 ReadTrail(const TArray<FTrailPoint>& Points, int32 From, float Life, double FadeTime, TArray<FStop>& Out)
	{
		Out.Reset();
		int32 Last = From;
		while (Last < Points.Num() - 1 && !Points[Last].bEnd) { ++Last; }
		for (int32 Index = From; Index <= Last; ++Index)
		{
			const FTrailPoint& Point = Points[Index];
			const FVector2f Along = Points[FMath::Min(Index + 1, Last)].Position - Points[FMath::Max(Index - 1, From)].Position;
			FStop& Stop = Out.AddDefaulted_GetRef();
			Stop.Place = FVector(Point.Position.X, Point.Position.Y, Ground);
			Stop.Way = FVector(Along.X, Along.Y, 0.0).GetSafeNormal();
			Stop.Side = FVector(-Stop.Way.Y, Stop.Way.X, 0.0);
			Stop.Strength = Unit(Point.Age / 0.12) * Unit((Life - Point.Age) / FadeTime);
			Stop.Old = Unit(Point.Age / FMath::Max(Life, 0.01f));
			Stop.Cold = Unit((Point.Age - Life) / FTrailSim::EmberTime);
			Stop.Burnt = Unit((Stop.Old - 0.55) / 0.25) * FMath::Sqrt(Unit((1.0 - Stop.Cold) / 0.5));
			const double Low = Unit((Stop.Old - 0.2) / 0.7);
			Stop.Lively = 1.0 - Low * Low * (3.0 - 2.0 * Low);
			Stop.Band = Stop.Strength * Mix(0.3, 1.0, Stop.Lively);
			Stop.Number = Point.Number;
		}
		return Last + 1;
	}

	constexpr int32 PerStop = 4;
	constexpr int32 MaxPath = 160;

	/** En myk linje langs sporet, delt i biter paa hoeyst MaxPath punkter. Off er avviket til siden og Wide halve bredden, begge av nummeret paa stedet. */
	void AlongTrail(const TArray<FStop>& Stops, TFunctionRef<double(double)> Off, TFunctionRef<double(double)> Wide, TFunctionRef<void(const FVector*, const double*, int32)> Paint, double FStop::* Fade = &FStop::Strength)
	{
		FVector Path[MaxPath];
		double Widths[MaxPath];
		int32 Count = 0;
		for (int32 Index = 0; Index + 1 < Stops.Num(); ++Index)
		{
			const FStop& A = Stops[Index];
			const FStop& B = Stops[Index + 1];
			const double Length = (B.Place - A.Place).Size();
			for (int32 Part = 0; Part < PerStop; ++Part)
			{
				const double T = static_cast<double>(Part) / PerStop;
				const double T2 = T * T;
				const double T3 = T2 * T;
				const double At = A.Number + T;
				const FVector Side = A.Side + (B.Side - A.Side) * T;
				Path[Count] = A.Place * (2.0 * T3 - 3.0 * T2 + 1.0) + A.Way * (Length * (T3 - 2.0 * T2 + T)) + B.Place * (3.0 * T2 - 2.0 * T3) + B.Way * (Length * (T3 - T2)) + Side * Off(At);
				Widths[Count] = Wide(At) * Mix(A.*Fade, B.*Fade, T);
				++Count;
			}
			if (Index + 2 == Stops.Num() || Count + PerStop >= MaxPath)
			{
				Path[Count] = B.Place + B.Side * Off(B.Number);
				Widths[Count] = Wide(B.Number) * B.*Fade;
				Paint(Path, Widths, Count + 1);
				Count = 0;
			}
		}
	}

	/** En gloed paa bakken: en kantete bit, fra lys gul til moerk roed. Heat er 1 for den varmeste. */
	void DrawEmber(FEffektMesh& Mesh, const FVector& Place, double Radius, double Turn, double Heat)
	{
		if (Radius < 1.0) { return; }
		constexpr double Edges[] = { 1.0, 0.78, 0.95, 0.7, 1.05, 0.82 };
		auto Piece = [&](double Size, const FColor& Color, double Lift, double Grow)
		{
			auto Corner = [&](int32 Index) { return Place + Around(Turn + UE_DOUBLE_TWO_PI * Index / 6.0) * (Size * Radius * Edges[Index] + Grow); };
			const FVector Left[] = { Corner(0), Corner(1), Corner(2), Corner(3) };
			const FVector Right[] = { Corner(0), Corner(5), Corner(4), Corner(3) };
			Mesh.Sheet(Left, Right, 4, Color, Lift);
		};
		Piece(1.0, EmberEdge, 0.0, 1.5);
		Piece(0.92, Heat > 0.55 ? Fire[1] : Heat > 0.25 ? EmberWarm : EmberCold, Step, 0.0);
		if (Heat > 0.3) { Piece(0.55, Heat > 0.6 ? Fire[2] : EmberLight, 2.0 * Step, 0.0); }
		if (Heat > 0.75) { Piece(0.26, Fire[3], 3.0 * Step, 0.0); }
	}

	void DrawFireTrail(FEffektMesh& Mesh, const TArray<FStop>& Stops, double Scale, double Clock)
	{
		AlongTrail(Stops, [&](double At) { return 5.0 * Scale * FMath::Sin(At * 1.3); }, [&](double At) { return (24.0 + 5.0 * FMath::Sin(At * 2.3) + 3.0 * FMath::Sin(At * 5.1)) * Scale; },
			[&](const FVector* Path, const double* Widths, int32 Count) { Mesh.Ribbon(Path, Widths, Count, Scorched, -2.0 * Step); }, &FStop::Burnt);
		constexpr double Bands[] = { 13.5, 11.0, 5.0 };
		for (int32 Layer = 0; Layer < 3; ++Layer)
		{
			AlongTrail(Stops, [&](double At) { return 9.0 * Scale * FMath::Sin(At * 1.9); },
				[&](double At) { return Bands[Layer] * Scale * (0.62 + 0.38 * FMath::Sin(At * 2.7)); },
				[&](const FVector* Path, const double* Widths, int32 Count) { Mesh.Ribbon(Path, Widths, Count, Fire[Layer], Layer * Step, Layer == 0 ? FEffektMesh::Outline : 0.0); }, &FStop::Band);
		}
		// De nyeste foerst, saa det er de eldste som mangler om det skulle bli fullt.
		for (int32 Index = Stops.Num() - 1; Index >= 0; --Index)
		{
			const FStop& Stop = Stops[Index];
			// Fast tilfeldighet per sted, saa ingenting hopper.
			FRandomStream Random(Stop.Number * 7919 + 13);
			if (Stop.Old > 0.8)
			{
				// Gloer under de siste, lave flammene. De ligger igjen naar flammene og skaden er borte.
				const double Shown = Unit((Stop.Old - 0.8) / 0.2) * Unit((1.0 - Stop.Cold) / 0.3);
				for (int32 Part = 0; Part < 4; ++Part)
				{
					const double Ahead = (Part - 1.5) * 15.0 + Random.FRandRange(-5.f, 5.f);
					const double Flank = Random.FRandRange(-1.f, 1.f) * Mix(20.0, 34.0, Stop.Cold) * Scale;
					const double Big = Random.FRandRange(9.f, 16.f);
					const double Turn = Random.FRandRange(0.f, UE_TWO_PI);
					const double Heat = 1.05 - 0.95 * Stop.Cold + Random.FRandRange(-0.14f, 0.14f);
					DrawEmber(Mesh, Stop.Place + Stop.Way * Ahead + Stop.Side * Flank, Big * Shown, Turn, Heat);
				}
				const double Rising = FMath::Fmod(Clock * 0.8 + Random.FRand(), 1.0);
				const double Drift = Random.FRandRange(-30.f, 30.f) * Scale;
				if (Stop.Number % 2 == 0) { DrawSpark(Mesh, Stop.Place + Stop.Side * Drift + Up(15.0 + 75.0 * Rising), Stop.Way * -9.0 + Up(17.0), 5.0 * Shown * (1.0 - Rising)); }
			}
			if (Stop.Strength <= 0.0) { continue; }
			// Fulle flammer naermest henne og lave bakover. De er helt nede i det skaden slutter.
			const double Tame = 1.0 - Stop.Lively;
			const double Flank = (Stop.Number % 2 ? 1.0 : -1.0) * Random.FRandRange(10.f, 30.f) * Scale;
			FFlame Flame;
			Flame.Foot = Stop.Place + Stop.Side * Flank;
			Flame.HalfWide = 24.0 * Mix(1.0, 0.58, Tame) * Stop.Strength;
			Flame.Tall = Random.FRandRange(112.f, 138.f) * Mix(1.0, 0.24, Tame) * Stop.Strength * (Stop.Number % 3 == 1 ? 1.32 : 0.92);
			Flame.Lean = Stop.Way * -0.28;
			Flame.Sway = Random.FRandRange(0.5f, 1.f) * (Stop.Number % 2 ? 1.0 : -1.0);
			Flame.Phase = Random.FRandRange(0.f, UE_TWO_PI);
			Flame.bSmall = Tame > 0.8;
			DrawFlame(Mesh, Flame, Clock);
			for (const double Ahead : { 1.0, -1.0 })
			{
				FFlame Small = Flame;
				Small.Foot = Flame.Foot + Stop.Way * (26.0 * Ahead) - Stop.Side * (0.8 * Flank);
				Small.HalfWide = 0.66 * Flame.HalfWide;
				Small.Tall = Flame.Tall * (Ahead > 0.0 ? 0.52 : 0.4);
				Small.Phase += Ahead;
				Small.bSmall = true;
				DrawFlame(Mesh, Small, Clock);
			}
			if (Stop.Number % 2 || Tame > 0.8) { continue; }
			// Gnisten stiger og starter paa nytt.
			const double Lift = FMath::Fmod(Clock * 0.9 + Random.FRand(), 1.0);
			const double Size = Mix(1.0, 0.6, Tame) * Stop.Strength;
			DrawSpark(Mesh, Flame.Foot + Flame.Lean * (Flame.Tall * 1.2) + Up(Flame.Tall * (0.8 + 0.7 * Lift)), (Stop.Way * -0.5 + Up(0.8)) * (28.0 * Size * (1.0 - Lift)), 5.5 * Size * (1.0 - Lift));
		}
	}

	void DrawBloomTrail(FEffektMesh& Mesh, const TArray<FStop>& Stops, double Scale)
	{
		// Rankene krysses ved hvert andre punkt.
		constexpr double Turn = UE_DOUBLE_HALF_PI;
		const double Sway = 38.0 * Scale;
		for (const double Strand : { 1.0, -1.0 })
		{
			AlongTrail(Stops, [&](double At) { return Strand * Sway * FMath::Sin(At * Turn); }, [&](double) { return 6.5; },
				[&](const FVector* Path, const double* Widths, int32 Count)
				{
					FVector Woven[MaxPath];
					for (int32 Index = 0; Index < Count; ++Index) { Woven[Index] = Path[Index] + Up(Strand * 5.0 * FMath::Cos((Stops[0].Number + static_cast<double>(Index) / PerStop) * Turn)); }
					DrawVine(Mesh, Woven, Widths, Count);
				});
		}
		for (int32 Index = Stops.Num() - 1; Index >= 0; --Index)
		{
			const FStop& Stop = Stops[Index];
			// Der rankene er lengst fra hverandre.
			if (Stop.Number % 2 == 0 || Stop.Strength <= 0.0) { continue; }
			FRandomStream Random(Stop.Number * 7919 + 13);
			for (const double Flank : { 1.0, -1.0 })
			{
				for (const double Lean : { -0.55, 0.6 })
				{
					FBlade Blade;
					Blade.Foot = Stop.Place + Stop.Side * (Flank * Sway);
					Blade.Out = (Stop.Side * (0.8 * Flank) + Stop.Way * Lean).GetSafeNormal();
					Blade.HalfWide = 18.0 * Stop.Strength;
					Blade.Reach = 66.0 * Random.FRandRange(0.8f, 1.1f) * Stop.Strength;
					Blade.Tall = 30.0 * Stop.Strength;
					Blade.Cup = 0.15;
					Blade.bLeaf = true;
					DrawBlade(Mesh, Blade);
				}
			}
			const int32 Pair = Stop.Number / 2;
			const bool bLarge = Pair % 2 == 0;
			const double Flank = Pair % 4 < 2 ? 1.0 : -1.0;
			// Blomstene aapner seg mer jo eldre sporet er.
			const double Open = Mix(bLarge ? 0.45 : 0.35, 1.0, Unit(Stop.Old * 3.0));
			const double Radius = (bLarge ? Random.FRandRange(50.f, 58.f) : Random.FRandRange(28.f, 34.f)) * Mix(0.75, 1.0, Unit(Stop.Old * 4.0)) * Stop.Strength;
			DrawFlower(Mesh, Stop.Place + Stop.Side * (Flank * Sway * 0.9) + Up(26.0 * Stop.Strength), Radius, Random.FRandRange(0.f, UE_TWO_PI), Open);
		}
	}

	// --- Former som brukes som instanser ---

	/** Tegnes i planet, med X framover. Lokkene er delt paa radien: startside, lengde, bredde og sving. */
	void DrawComet(FEffektMesh& Mesh, double Phase)
	{
		constexpr double R = EffektForm::CometRadius;
		constexpr int32 Count = 14;
		constexpr double Locks[][4] = { { -0.02, 3.15, 0.60, 0.30 }, { -0.62, 2.25, 0.36, -0.42 }, { 0.60, 2.45, 0.38, 0.52 }, { -0.30, 2.7, 0.40, -0.16 }, { 0.34, 1.75, 0.40, 0.10 } };
		// Hodet, lengden, bredden og hvor langt fram laget ligger.
		constexpr double Layers[][4] = { { 1.0, 1.0, 1.0, 0.0 }, { 0.90, 0.94, 0.84, 0.0 }, { 0.66, 0.66, 0.56, 0.10 }, { 0.42, 0.34, 0.30, 0.20 } };
		auto At = [](double Along, double Aside) { return FVector(Along * R, Aside * R, 0.0); };
		for (int32 Layer = 0; Layer < 4; ++Layer)
		{
			const double Ahead = Layers[Layer][3];
			for (int32 Lock = 0; Lock < 5; ++Lock)
			{
				const double* Shape = Locks[Lock];
				if (Layer == 3 && FMath::Abs(Shape[0]) > 0.4) { continue; }
				const double Long = Shape[1] * Layers[Layer][1] * (1.0 + 0.08 * FMath::Sin(Phase + 2.1 * Lock));
				FVector Path[Count];
				double Widths[Count];
				for (int32 Index = 0; Index < Count; ++Index)
				{
					const double T = static_cast<double>(Index) / (Count - 1);
					const double Wave = 0.13 * FMath::Sin(T * 6.0 - Phase + 1.3 * Lock) * T;
					Path[Index] = At(0.15 + Ahead - Long * T, Shape[0] * Mix(1.0, 0.75, Layer / 3.0) * (1.0 - 0.35 * T) + Shape[3] * FMath::Sin(T * 3.0) * T * 0.75 + Wave);
					Widths[Index] = R * Shape[2] * Layers[Layer][2] * FMath::Min(1.0, 0.45 + 4.0 * T) * FMath::Pow(1.0 - T, 0.8) * (1.0 + 0.22 * FMath::Sin(8.0 * T + 3.0 * Shape[1] - Phase) * (1.0 - T));
				}
				Mesh.Ribbon(Path, Widths, Count, Fire[Layer], Layer * Step);
			}
			Mesh.Disc(At(Ahead, 0.0), Layers[Layer][0] * R, Fire[Layer], Layer * Step, 15);
		}
		Mesh.Disc(At(0.24, 0.0), 0.27 * R, White, 4.0 * Step, 11);
		// To striper som gaar rundt kjernen.
		for (const double Start : { 0.5, 3.5 })
		{
			FVector Path[Count];
			double Widths[Count];
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const double T = static_cast<double>(Index) / (Count - 1);
				const double Angle = Start + 1.85 * T;
				Path[Index] = At(0.05 + 0.8 * FMath::Cos(Angle), 0.8 * FMath::Sin(Angle));
				Widths[Index] = 0.055 * R * FMath::Sin(UE_DOUBLE_PI * T);
			}
			Mesh.Ribbon(Path, Widths, Count, Fire[2], 2.0 * Step);
		}
		constexpr double Drops[][3] = { { -2.75, -0.75, 0.17 }, { -3.55, 0.42, 0.14 }, { -2.1, 1.12, 0.12 }, { -1.55, -1.12, 0.13 } };
		for (const double* Drop : Drops)
		{
			const double Slip = 0.16 * FMath::Sin(Phase + 3.0 * Drop[0]);
			DrawSpark(Mesh, At(Drop[0] + Slip, Drop[1]), FVector(-5.2 * Drop[2] * R, 0.0, 0.0), Drop[2] * R);
		}
	}

	void DrawRoots(FEffektMesh& Mesh, bool bLarge)
	{
		constexpr int32 MaxCount = 36;
		const double R = 1.3 * (bLarge ? EffektForm::LargeRootRadius : EffektForm::SmallRootRadius);
		const double Tall = bLarge ? 125.0 : 80.0;
		const double Big = bLarge ? 1.45 : 1.0;
		const double Thick = 4.4 * Big;
		// Over gresset.
		const double Low = 20.0;
		FVector Path[MaxCount];
		double Widths[MaxCount];
		auto Leafs = [&](const FVector& Foot, double Angle, double Long)
		{
			FBlade Blade;
			Blade.Foot = Foot;
			Blade.Out = Around(Angle);
			Blade.HalfWide = 0.3 * Long;
			Blade.Reach = Long;
			Blade.Tall = 0.45 * Long;
			Blade.Cup = 0.14;
			Blade.bLeaf = true;
			DrawBlade(Mesh, Blade, 2.0);
		};
		// Vinklene er som paa bakken i skissen: 0 mot hoeyre, en kvart runde er bort fra kameraet.
		auto Ring = [&](double Strand, double T)
		{
			const double Angle = UE_DOUBLE_TWO_PI * T;
			return Around(Angle) * (R * (1.0 + 0.085 * Strand * FMath::Sin(5.0 * Angle))) + Up(Low + (0.045 + 0.03 * Strand * FMath::Cos(5.0 * Angle)) * Tall);
		};
		for (const double Strand : { 1.0, -1.0 })
		{
			for (int32 Index = 0; Index < MaxCount; ++Index)
			{
				Path[Index] = Ring(Strand, static_cast<double>(Index) / (MaxCount - 1));
				Widths[Index] = Thick;
			}
			DrawVine(Mesh, Path, Widths, MaxCount);
		}
		// Spisse skudd som griper bakken utenfor.
		constexpr double Claws[][2] = { { 0.6, 0.42 }, { 2.8, 0.42 }, { 3.85, 0.36 }, { 5.35, 0.36 } };
		for (const double* Claw : Claws)
		{
			constexpr int32 Count = 8;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const double T = static_cast<double>(Index) / (Count - 1);
				Path[Index] = Around(Claw[0] + 0.45 * T) * (R * (1.0 + Claw[1] * T)) + Up(Low + 0.03 * Tall * FMath::Sin(UE_DOUBLE_PI * T));
				Widths[Index] = 1.05 * Thick * (1.0 - T);
			}
			DrawVine(Mesh, Path, Widths, Count);
		}
		// En ranke opp og over kroppen paa forsiden, fra den ene siden til den andre.
		auto Arm = [&](double Side, double High, double From, double To, double Width)
		{
			constexpr int32 Count = 20;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const double T = static_cast<double>(Index) / (Count - 1);
				const double Angle = UE_DOUBLE_PI * Mix(From, To, T);
				const FVector Out(FMath::Sin(Angle), Side * FMath::Cos(Angle), 0.0);
				Path[Index] = Out * (R * Mix(1.02, 0.80, FMath::Sin(UE_DOUBLE_PI * T))) + Up(Low + Tall * High * FMath::Pow(FMath::Max(0.0, FMath::Sin(UE_DOUBLE_PI * FMath::Pow(T, 0.72))), 0.8));
				Widths[Index] = Width;
			}
			DrawVine(Mesh, Path, Widths, Count);
		};
		if (bLarge)
		{
			Arm(-1.0, 0.50, 1.0, 1.88, 0.9 * Thick);
			Leafs(Path[7], 0.2, 32.0 * Big);
			Arm(1.0, 0.86, 0.98, 1.95, 1.05 * Thick);
			Leafs(Path[5], 3.4, 28.0 * Big);
			Leafs(Path[15], -0.5, 38.0 * Big);
			DrawFlower(Mesh, Path[10] + Mesh.Toward(Path[10], 6.0), 25.0 * Big, 0.0, 0.95);
			Leafs(Ring(1.0, 0.94), 5.7, 36.0 * Big);
		}
		else
		{
			Arm(1.0, 0.62, 0.98, 1.98, 0.95 * Thick);
			Leafs(Path[14], -0.5, 32.0);
		}
		Leafs(Ring(1.0, 0.56), 3.7, 36.0 * Big);
		const FVector Bloom = Ring(1.0, 0.875);
		DrawFlower(Mesh, Bloom + Up(4.0) + Mesh.Toward(Bloom, 6.0), 24.0 * Big, 0.3, 0.95);
	}

	void DrawShockwave(FEffektMesh& Mesh, double R, double Thin)
	{
		constexpr int32 Bars = 36;
		constexpr double Beat[] = { 0.14, 0.40, 0.72, 1.0, 0.72, 0.40 };
		constexpr int32 Round = 4;
		constexpr double Lift = 0.5;
		const double Band = 18.0 * Thin;
		const double Wide = 8.5 * Thin;
		const double Edge = 2.6;
		// Ytterkanten er der skaden slutter.
		const double Middle = R - 18.0;
		auto Still = [](double) { return 0.0; };
		auto Ring = [&](double Radius, double Half, const FColor& Color, double Layer) { DrawRing(Mesh, FVector::ZeroVector, Radius, 0.0, UE_DOUBLE_TWO_PI, 72, Color, Layer * Lift, 0.0, [&](double) { return Half; }, Still); };
		Ring(0.52 * R, 9.5 * Thin + Edge, Shock[0], 0.0);
		Ring(0.52 * R, 9.5 * Thin, Shock[3], 1.0);
		Ring(Middle, Band + Edge, Shock[0], 0.0);
		for (int32 Layer = 0; Layer < 2; ++Layer)
		{
			const double Grow = Layer == 0 ? Edge : 0.0;
			for (int32 Bar = 0; Bar < Bars; ++Bar)
			{
				// Lyd som stolper fra ringen og inn mot midten, med runde ender.
				const FVector Out = Around(UE_DOUBLE_TWO_PI * (Bar + 0.5) / Bars + UE_DOUBLE_HALF_PI);
				const FVector Side(-Out.Y, Out.X, 0.0);
				const double Inner = Middle - 72.0 * Beat[Bar % 6] * Mix(0.3, 1.0, Thin);
				FVector Left[Round + 1];
				FVector Right[Round + 1];
				for (int32 Index = 0; Index < Round; ++Index)
				{
					const double Angle = UE_DOUBLE_HALF_PI * Index / (Round - 1);
					const FVector Place = Out * (Inner - (Wide + Grow) * 0.9 * FMath::Cos(Angle));
					Left[Index] = Place + Side * ((Wide + Grow) * FMath::Sin(Angle));
					Right[Index] = Place - Side * ((Wide + Grow) * FMath::Sin(Angle));
				}
				Left[Round] = Out * Middle + Side * (Wide + Grow);
				Right[Round] = Out * Middle - Side * (Wide + Grow);
				Mesh.Sheet(Left, Right, Round + 1, Shock[Layer], Layer * Lift);
			}
		}
		Ring(Middle, Band, Shock[1], 1.0);
		Ring(Middle + 0.4 * Band, 0.26 * Band, Shock[2], 2.0);
	}
}

bool EffektForm::HasTrail(EHordeEffect Effect)
{
	return Effect == EHordeEffect::None || Effect == EHordeEffect::Burning || Effect == EHordeEffect::Rooted;
}

bool EffektForm::HasBurst(EHordeEffect Effect)
{
	return HasTrail(Effect) || Effect == EHordeEffect::Resonance;
}

void EffektForm::DrawTrail(FEffektMesh& Mesh, EHordeEffect Effect, const TArray<FTrailPoint>& Points, const TArray<FTrailPoint>& Embers, float Life, float Scale, float Clock)
{
	if (!HasTrail(Effect)) { return; }
	TArray<EffektFormPriv::FStop> Stops;
	if (Effect != EHordeEffect::Rooted)
	{
		// Gloerne og flammene er samme spor, bare av ulik alder.
		TArray<FTrailPoint> All = Embers;
		for (const FTrailPoint& Point : Points) { All.Add(Point); }
		for (int32 Index = 0; Index < All.Num();)
		{
			Index = EffektFormPriv::ReadTrail(All, Index, Life, 0.15, Stops);
			EffektFormPriv::DrawFireTrail(Mesh, Stops, Scale, Clock);
		}
		return;
	}
	for (int32 Index = 0; Index < Points.Num();)
	{
		Index = EffektFormPriv::ReadTrail(Points, Index, Life, 0.6, Stops);
		EffektFormPriv::DrawBloomTrail(Mesh, Stops, Scale);
	}
}

void EffektForm::DrawBurst(FEffektMesh& Mesh, EHordeEffect Effect, const FVector2f& Center, float Radius, float Age, float Clock)
{
	if (!HasBurst(Effect) || Age >= BurstTime) { return; }
	const FVector Middle(Center.X, Center.Y, 0.0);
	const double Early = 1.0 - EffektFormPriv::Unit(Age / 0.16);
	const double Rise = 1.0 - Early * Early * Early;
	const double Left = EffektFormPriv::Unit((BurstTime - Age) / 0.22);
	const double Fall = Left * (2.0 - Left);
	switch (Effect)
	{
	case EHordeEffect::Rooted: EffektFormPriv::DrawBloomBurst(Mesh, Middle, Radius, Rise, Fall, Age); break;
	case EHordeEffect::Resonance: EffektFormPriv::DrawSoundBurst(Mesh, Middle, Radius, Rise, Fall, Clock); break;
	default: EffektFormPriv::DrawFireBurst(Mesh, Middle, Radius, Rise, Fall, Age, Clock); break;
	}
}

void EffektForm::DrawFront(FEffektMesh& Mesh, const TArray<FMeadowFlame>& Flames, float Clock)
{
	using namespace EffektFormPriv;
	// Samme retning som vinden i gresset.
	const FVector Wind(0.8, 0.6, 0.0);
	for (const FMeadowFlame& Each : Flames)
	{
		FRandomStream Random(Each.Seed * 7919 + 13);
		FFlame Flame;
		// Litt ned i gresset, saa stilkene dekker foten.
		Flame.Foot = FVector(Each.Place.X, Each.Place.Y, 0.0) + Up(0.6 * Ground);
		Flame.HalfWide = (Each.bSmall ? 17.0 : 25.0) * Mix(0.55, 1.0, Each.Strength);
		Flame.Tall = (Each.bSmall ? Random.FRandRange(52.f, 84.f) : Random.FRandRange(104.f, 136.f)) * Each.Strength;
		Flame.Lean = FVector(Each.Out.X, Each.Out.Y, 0.0) * 0.22 + Wind * 0.16;
		Flame.Sway = Random.FRandRange(0.5f, 1.f) * (Each.Seed % 2 ? 1.0 : -1.0);
		Flame.Phase = Random.FRandRange(0.f, UE_TWO_PI);
		Flame.bSmall = Each.bSmall;
		DrawFlame(Mesh, Flame, Clock);
		if (Each.Seed % 5) { continue; }
		// Gnisten stiger og starter paa nytt.
		const double Lift = FMath::Fmod(Clock * 0.9 + Random.FRand(), 1.0);
		const double Size = Each.Strength * (1.0 - Lift);
		DrawSpark(Mesh, Flame.Foot + (Flame.Lean + Wind * Lift) * (Flame.Tall * 0.8) + Up(Flame.Tall * (0.9 + 0.8 * Lift)), (Wind * 0.5 + Up(0.8)) * (26.0 * Size), 5.0 * Size);
	}
}

void EffektForm::DrawComet(FEffektMesh& Mesh, int32 Frame)
{
	EffektFormPriv::DrawComet(Mesh, UE_DOUBLE_TWO_PI * Frame / CometFrames);
}

void EffektForm::DrawRoots(FEffektMesh& Mesh, bool bLarge)
{
	EffektFormPriv::DrawRoots(Mesh, bLarge);
}

void EffektForm::DrawShockwave(FEffektMesh& Mesh, int32 Frame)
{
	constexpr double Thin[WaveFrames] = { 1.0, 0.72, 0.42, 0.16 };
	EffektFormPriv::DrawShockwave(Mesh, WaveRadius, Thin[FMath::Clamp(Frame, 0, WaveFrames - 1)]);
}
