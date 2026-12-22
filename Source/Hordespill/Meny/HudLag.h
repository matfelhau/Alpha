#pragma once

#include "CoreMinimal.h"
#include "HudPlass.h"
#include "MenyMelding.h"
#include "RundeTegning.h"

class AHordeGameMode;
class AHordeHUD;
class AIldriPawn;
struct FRundeVisning;

/** Det et lag kan lese av runden. */
struct FRundeLagKilde
{
	AHordeHUD& Hud;
	const AHordeGameMode& GameMode;
	const AIldriPawn& Ildri;
	/** Staar stille i pausen. */
	float DeltaSeconds;
	/** Skjermen i piksler. */
	FVector2f Screen;

	/** Plassen til et punkt i verden, 0..1 i begge retninger. false naar det er bak kameraet. */
	bool GetPlace(const FVector& World, FVector2f& OutPlace) const;
};

/** Et lag paa skjermen under runden, tegnet fra sin egen fil. Lever like lenge som skjermen og kan huske ting mellom rutene. */
class IRundeLag
{
public:
	virtual ~IRundeLag() = default;
	/** Hver rute mens runden er i gang, foer Draw. Regn ut alt her. Ingen soek per fiende. */
	virtual void Read(const FRundeLagKilde& Source) {}
	/** Et eksempel til forhaandsvisningen i Settings, i stedet for Read. false naar laget ikke skal vises der. */
	virtual bool ShowSample(const UObject* World) { return false; }
	/** Kan bruke Pen.Layer og de sju neste. Maalene er ved 1920 x 1080: Pen.W og Pen.H er hele skjermen. Gang all gjennomsiktighet med Pen.Fade. */
	virtual void Draw(const RundeTegning::FPen& Pen, const FRundeVisning& View) const = 0;
};

/**
 *	static const TMeldt<FRundeLag> Meldt(FRundeLag{ .Id = TEXT("combo"), .Order = 20, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FComboLag>(); } });
 */
struct FRundeLag
{
	FName Id;
	/** Lavest tegnes foerst. */
	int32 Order = 1000;
	/** Hoerer til verden og ligger under tallene og linjene. Ellers ligger det over. */
	bool bUnder = false;
	/** Toner ut sammen med tallene og linjene naar ingen fiender er i naerheten (Quiet HUD). Ikke for ting som bare viser seg et oeyeblikk. */
	bool bQuiet = false;
	/** Flyttes sammen med denne delen. Count staar fast. */
	EHudDel Place = EHudDel::Count;
	TFunction<TSharedRef<IRundeLag>()> Make;
};

/** Lagene til en skjerm, i rekkefoelgen de tegnes. */
struct FRundeLagListe
{
	struct FDel
	{
		TSharedRef<IRundeLag> Layer;
		bool bQuiet;
		EHudDel Place;
	};
	TArray<FDel> Under;
	TArray<FDel> Over;

	static FRundeLagListe Make();
	/** Bare lagene som har et eksempel. */
	static FRundeLagListe MakeSample(const UObject* World);
	void Read(const FRundeLagKilde& Source) const;
	/** Gir foerste ledige lag etter disse. */
	static int32 Draw(const TArray<FDel>& Layers, RundeTegning::FPen Pen, const FRundeVisning& View);
	static constexpr int32 LayersEach = 8;
};
