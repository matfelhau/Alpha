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
	const FColor Sound[] = { FEffektMesh::Paint(FColor(0x5A, 0x10, 0x96)), FEffektMesh::Paint(FColor(0xFF, 0x2A, 0xA6)), FEffektMesh::Paint(FColor(0xFF, 0xD3, 0xEE)), FEffektMesh::Paint(FColor(0xFF, 0xE2, 0x3A)) };
	const FColor SoundLow = FEffektMesh::Paint(FColor(0xC3, 0x13, 0xB4));
	const FColor SoundHigh = FEffektMesh::Paint(FColor(0xFF, 0x58, 0xBD));
	const FColor SoundShine = FEffektMesh::Paint(FColor(0xFF, 0xF2, 0xFB));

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

	void DrawBloomBurst(FEffektMesh& Mesh, const FVector& Center, double Radius, double Rise, double Fall, double Age)
	{
		constexpr int32 Slots = 10;
		constexpr double Sizes[] = { 1.05, 0.72, 0.98, 0.66, 0.9 };
		FRandomStream Random(4242);
		const double Scale = Radius / DrawnRadius;
		// Rankene ligger litt innenfor rekkevidden, og kronbladene dekker resten.
		const double R = 0.9 * Radius * Mix(0.35, 1.0, Rise);
		const double Size = Scale * Rise * Fall;
		const FVector Floor = Center + Up(Ground);

		constexpr int32 RingCount = 141;
		FVector Path[RingCount];
		double Widths[RingCount];
		for (const double Strand : { 1.0, -1.0 })
		{
			for (int32 Index = 0; Index < RingCount; ++Index)
			{
				const double Angle = UE_DOUBLE_TWO_PI * Index / (RingCount - 1);
				Path[Index] = Floor + Around(Angle) * (R + Strand * 15.0 * Scale * FMath::Sin(Angle * 14.0)) + Up(6.0 * Strand * FMath::Cos(Angle * 14.0));
				Widths[Index] = 7.5 * Scale * Fall;
			}
			DrawVine(Mesh, Path, Widths, RingCount);
		}
		// Fire skudd inn mot midten, med gress imellom.
		for (int32 Shoot = 0; Shoot < 4; ++Shoot)
		{
			constexpr int32 Count = 16;
			const double Start = UE_DOUBLE_TWO_PI * Shoot / 4.0 + 0.5;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const double T = static_cast<double>(Index) / (Count - 1);
				Path[Index] = Floor + Around(Start + 0.75 * T * Rise) * (R * (1.0 - 0.42 * T * Rise));
				Widths[Index] = 7.0 * Scale * Fall * FMath::Pow(1.0 - T, 0.6);
			}
			DrawVine(Mesh, Path, Widths, Count);
			FBlade Blade;
			Blade.Foot = Path[7];
			Blade.Out = Around(Start + 1.9);
			Blade.HalfWide = 15.0 * Size;
			Blade.Reach = 58.0 * Size;
			Blade.Tall = 22.0 * Size;
			Blade.Cup = 0.15;
			Blade.bLeaf = true;
			DrawBlade(Mesh, Blade);
		}
		for (int32 Slot = 0; Slot < Slots; ++Slot)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Slot / Slots + 0.18 + Random.FRandRange(-0.07f, 0.07f);
			const double Near = Unit((0.12 - FMath::Sin(Angle)) / 0.75);
			const double Big = Sizes[Slot % UE_ARRAY_COUNT(Sizes)] * Size;
			FBlade Blade;
			Blade.Foot = Floor + Around(Angle) * R;
			Blade.Out = Around(Angle);
			Blade.HalfWide = 52.0 * Big;
			// Knoppene staar rett opp og faller utover naar de aapner seg. De naermeste legger seg flatt.
			Blade.Reach = Mix(120.0, 112.0, Near) * Big * Mix(0.3, 1.0, Rise);
			Blade.Tall = Mix(112.0, 26.0, Near) * Big * Mix(1.5, 1.0, Rise);
			Blade.Cup = Mix(0.4, 0.05, Near);
			Blade.Skew = 20.0 * Big;
			Blade.Base = 0.16;
			Blade.bRoot = true;
			DrawBlade(Mesh, Blade);

			const double Between = Angle + UE_DOUBLE_PI / Slots;
			for (const double Turn : { -0.7, 0.6 })
			{
				FBlade Green;
				Green.Foot = Floor + Around(Between) * R;
				Green.Out = Around(Between + Turn);
				Green.HalfWide = 21.0 * Size;
				Green.Reach = 84.0 * Size;
				Green.Tall = Mix(46.0, 12.0, Near) * Size;
				Green.Cup = 0.2;
				Green.Skew = 14.0 * Size;
				Green.bLeaf = true;
				DrawBlade(Mesh, Green);
			}
			if (Slot % 2 == 0) { DrawFlower(Mesh, Floor + Around(Between) * R + Up(18.0 * Size), Random.FRandRange(40.f, 52.f) * Size, Random.FRandRange(0.f, UE_TWO_PI), Mix(0.3, 1.0, Rise)); }
		}
		// Loese kronblader som driver ut og ned.
		for (int32 Index = 0; Index < 12; ++Index)
		{
			const double Angle = Random.FRandRange(0.f, UE_TWO_PI);
			FBlade Blade;
			Blade.Foot = Floor + Around(Angle) * (R + (Random.FRandRange(110.f, 190.f) + 150.0 * Age) * Scale * Rise) + Up(Random.FRandRange(50.f, 160.f) * (1.0 - 0.6 * Age) * Rise);
			Blade.Out = Around(Random.FRandRange(0.f, UE_TWO_PI) + 2.5 * Age);
			Blade.Reach = Random.FRandRange(26.f, 36.f) * Size;
			Blade.HalfWide = 0.45 * Blade.Reach;
			Blade.Tall = 0.5 * Blade.Reach;
			Blade.Cup = 0.2;
			DrawBlade(Mesh, Blade);
		}
	}

	// --- Lyd ---

	void DrawBar(FEffektMesh& Mesh, const FVector& Foot, double HalfWide, double Tall)
	{
		if (Tall < 2.2 * HalfWide) { return; }
		const FVector Top = Foot + Up(Tall);
		Mesh.Pill(Foot, Top, HalfWide, Sound[0], Sound[0], 0.0, FEffektMesh::Outline);
		Mesh.Pill(Foot, Top, HalfWide, SoundLow, SoundHigh, Step);
		if (Tall > 4.0 * HalfWide) { Mesh.Pill(Foot + Up(0.34 * Tall), Foot + Up(Tall - 0.9 * HalfWide), 0.34 * HalfWide, SoundShine, SoundShine, 2.0 * Step); }
		if (Tall < 50.0) { return; }
		// Den gule haken som spretter over soeylen.
		const FVector Cap = Top + Up(1.6 * HalfWide);
		const FVector Half(0.0, 1.05 * HalfWide, 0.0);
		Mesh.Pill(Cap - Half, Cap + Half, 0.36 * HalfWide, Sound[0], Sound[0], 0.0, FEffektMesh::Outline);
		Mesh.Pill(Cap - Half, Cap + Half, 0.36 * HalfWide, Sound[3], Sound[3], Step);
	}

	void DrawSoundRing(FEffektMesh& Mesh, const FVector& Center, double Radius, double HalfWide, int32 Pieces, double Share, double Turn, bool bCore, TFunctionRef<double(double)> Off)
	{
		constexpr double Sizes[] = { 1.0, 1.0, 0.36 };
		for (int32 Layer = 0; Layer < (bCore ? 3 : 2); ++Layer)
		{
			for (int32 Piece = 0; Piece < Pieces; ++Piece)
			{
				DrawRing(Mesh, Center, Radius, UE_DOUBLE_TWO_PI * Piece / Pieces + Turn, UE_DOUBLE_TWO_PI / Pieces * Share, Share >= 1.0 ? 192 : 96, Sound[Layer], Layer * Step, 0.0,
					[&](double At) { return (HalfWide * Sizes[Layer] + (Layer == 0 ? FEffektMesh::Outline : 0.0)) * (Share >= 1.0 ? 1.0 : Leafy(At, 0.28)); }, Off);
			}
		}
	}

	void DrawSoundBurst(FEffektMesh& Mesh, const FVector& Center, double Radius, double Rise, double Fall, double Age, double Clock)
	{
		constexpr int32 Bars = 64;
		constexpr double Beat[] = { 0.16, 0.36, 0.7, 1.0, 0.74, 0.46, 0.24, 0.1 };
		constexpr double Group[] = { 1.0, 0.62, 0.86, 0.55, 1.0, 0.7, 0.9, 0.6 };
		const double Scale = Radius / DrawnRadius;
		const double R = Radius * Mix(0.35, 1.0, Rise);
		const FVector Floor = Center + Up(Ground);
		auto Still = [](double) { return 0.0; };
		DrawSoundRing(Mesh, Floor, R, 10.0 * Scale * Fall, 8, 0.93, 0.02, true, Still);
		DrawSoundRing(Mesh, Floor, R - 64.0 * Scale, 5.6 * Scale * Fall, 8, 0.7, 0.42 + 0.8 * Age, true, Still);
		DrawSoundRing(Mesh, Floor, R - 124.0 * Scale, 4.6 * Scale * Fall, 1, 1.0, 0.0, true,
			[&](double Angle) { return 17.0 * Scale * FMath::Sin(Angle * 28.0) * FMath::Square(FMath::Sin(Angle * 4.0 + 5.0 * Age)); });
		DrawSoundRing(Mesh, Floor, R - 188.0 * Scale, 3.8 * Scale * Fall, 16, 0.45, -0.8 * Age, false, Still);
		for (int32 Index = 0; Index < Bars; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * (Index + 0.5) / Bars;
			// Paa sidene staar de bak hverandre, saa der er de lavere.
			const double Low = Mix(1.0, 0.62, FMath::Pow(FMath::Abs(FMath::Cos(Angle)), 3.0));
			const double Pulse = 0.72 + 0.28 * FMath::Sin(Clock * 22.0 + Index / 8 * 1.3);
			DrawBar(Mesh, Floor + Around(Angle) * R, 13.0 * Scale * Mix(0.6, 1.0, Fall), (26.0 + 215.0 * Beat[Index % 8] * Group[Index / 8] * Low * Pulse) * Scale * Rise * Fall);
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
		int32 Number = 0;
	};

	/** Fra From og til sporet slutter. Gir plassen etter det siste punktet. */
	int32 ReadTrail(const TArray<FTrailPoint>& Points, int32 From, float Life, TArray<FStop>& Out)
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
			Stop.Strength = Unit(Point.Age / 0.12) * Unit((Life - Point.Age) / 0.6);
			Stop.Old = Unit(Point.Age / FMath::Max(Life, 0.01f));
			Stop.Number = Point.Number;
		}
		return Last + 1;
	}

	constexpr int32 PerStop = 4;
	constexpr int32 MaxPath = 160;

	/** En myk linje langs sporet, delt i biter paa hoeyst MaxPath punkter. Off er avviket til siden og Wide halve bredden, begge av nummeret paa stedet. */
	void AlongTrail(const TArray<FStop>& Stops, TFunctionRef<double(double)> Off, TFunctionRef<double(double)> Wide, TFunctionRef<void(const FVector*, const double*, int32)> Paint)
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
				Widths[Count] = Wide(At) * Mix(A.Strength, B.Strength, T);
				++Count;
			}
			if (Index + 2 == Stops.Num() || Count + PerStop >= MaxPath)
			{
				Path[Count] = B.Place + B.Side * Off(B.Number);
				Widths[Count] = Wide(B.Number) * B.Strength;
				Paint(Path, Widths, Count + 1);
				Count = 0;
			}
		}
	}

	void DrawFireTrail(FEffektMesh& Mesh, const TArray<FStop>& Stops, double Scale, double Clock)
	{
		constexpr double Bands[] = { 13.5, 11.0, 5.0 };
		for (int32 Layer = 0; Layer < 3; ++Layer)
		{
			AlongTrail(Stops, [&](double At) { return 9.0 * Scale * FMath::Sin(At * 1.9); },
				[&](double At) { return Bands[Layer] * Scale * (0.62 + 0.38 * FMath::Sin(At * 2.7)); },
				[&](const FVector* Path, const double* Widths, int32 Count) { Mesh.Ribbon(Path, Widths, Count, Fire[Layer], Layer * Step, Layer == 0 ? FEffektMesh::Outline : 0.0); });
		}
		// De nyeste foerst, saa det er de eldste som mangler om det skulle bli fullt.
		for (int32 Index = Stops.Num() - 1; Index >= 0; --Index)
		{
			const FStop& Stop = Stops[Index];
			if (Stop.Strength <= 0.0) { continue; }
			// Fast tilfeldighet per sted, saa ingenting hopper.
			FRandomStream Random(Stop.Number * 7919 + 13);
			const double Size = Mix(1.0, 0.62, Stop.Old) * Stop.Strength;
			const double Flank = (Stop.Number % 2 ? 1.0 : -1.0) * Random.FRandRange(10.f, 30.f) * Scale;
			FFlame Flame;
			Flame.Foot = Stop.Place + Stop.Side * Flank;
			Flame.HalfWide = 23.0 * Size;
			Flame.Tall = Random.FRandRange(104.f, 128.f) * Size * (Stop.Number % 3 == 1 ? 1.3 : 0.86);
			Flame.Lean = Stop.Way * -0.28;
			Flame.Sway = Random.FRandRange(0.5f, 1.f) * (Stop.Number % 2 ? 1.0 : -1.0);
			Flame.Phase = Random.FRandRange(0.f, UE_TWO_PI);
			DrawFlame(Mesh, Flame, Clock);
			for (const double Ahead : { 1.0, -1.0 })
			{
				FFlame Small = Flame;
				Small.Foot = Flame.Foot + Stop.Way * (26.0 * Ahead) - Stop.Side * (0.8 * Flank);
				Small.HalfWide = 15.5 * Size;
				Small.Tall = Flame.Tall * (Ahead > 0.0 ? 0.5 : 0.4);
				Small.Phase += Ahead;
				Small.bSmall = true;
				DrawFlame(Mesh, Small, Clock);
			}
			if (Stop.Number % 2) { continue; }
			// Gnisten stiger og starter paa nytt.
			const double Lift = FMath::Fmod(Clock * 0.9 + Random.FRand(), 1.0);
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
}

bool EffektForm::HasTrail(EHordeEffect Effect)
{
	return Effect == EHordeEffect::None || Effect == EHordeEffect::Burning || Effect == EHordeEffect::Rooted;
}

bool EffektForm::HasBurst(EHordeEffect Effect)
{
	return HasTrail(Effect) || Effect == EHordeEffect::Resonance;
}

void EffektForm::DrawTrail(FEffektMesh& Mesh, EHordeEffect Effect, const TArray<FTrailPoint>& Points, float Life, float Scale, float Clock)
{
	if (!HasTrail(Effect)) { return; }
	TArray<EffektFormPriv::FStop> Stops;
	for (int32 Index = 0; Index < Points.Num();)
	{
		Index = EffektFormPriv::ReadTrail(Points, Index, Life, Stops);
		if (Effect == EHordeEffect::Rooted) { EffektFormPriv::DrawBloomTrail(Mesh, Stops, Scale); }
		else { EffektFormPriv::DrawFireTrail(Mesh, Stops, Scale, Clock); }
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
	case EHordeEffect::Resonance: EffektFormPriv::DrawSoundBurst(Mesh, Middle, Radius, Rise, Fall, Age, Clock); break;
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
