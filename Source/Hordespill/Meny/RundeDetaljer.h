#pragma once

#include "CoreMinimal.h"
#include "../HordeRoster.h"
#include "../Records/RunRank.h"
#include "../Records/StatBook.h"

namespace RundeTegning { struct FPen; }

/** Fanene paa Run Details, fra venstre. */
enum class EDetaljfane : uint8 { Rank, Highlights, Card, Team, Compare, Path, Count };

/** Fanen og runden det sammenlignes med. Ren logikk, saa den kan testes. */
struct FDetaljvalg
{
	EDetaljfane Tab = EDetaljfane::Rank;
	/** Mot runden foer i stedet for den beste. */
	bool bPrevious = false;

	/** Stopper i endene. */
	void MoveTab(int32 Step) { Tab = static_cast<EDetaljfane>(FMath::Clamp(static_cast<int32>(Tab) + FMath::Sign(Step), 0, static_cast<int32>(EDetaljfane::Count) - 1)); }
};

/** En linje der to runder staar mot hverandre. */
struct FDetaljrad
{
	FString Name;
	FString Mine;
	FString Other;
	/** Denne runden er best. */
	bool bBetter = false;
};

/** Et oeyeblikk som skilte seg ut. */
struct FDetaljpunkt
{
	FName Icon;
	FString Name;
	FString Value;
	FString Time;
	bool bDanger = false;
};

/** Kortet som sto for mest av skaden. */
struct FDetaljkort
{
	bool bFound = false;
	FName Icon;
	FString Name;
	/** Det kortet ga paa nivaaet det endte paa. */
	FString Text;
	int32 Level = 0;
	int32 MaxLevel = 0;
	int32 Stars = 0;
	int32 Percent = 0;
	int32 Before = 0;
	/** Satt paa kort som har fargen til et element. */
	TOptional<EHordeElement> Element;
};

/** En av de tre paa laget. */
struct FDetaljmakker
{
	FName Id;
	FString Name;
	EHordeElement Element = EHordeElement::Fire;
	/** Det hun bidro med, det viktigste foerst. */
	TArray<FString> Lines;
	bool bCrown = false;
};

/** Alt Run Details viser om en av rundene i FStatBook::Past. Leses en gang, naar siden aapnes. */
struct HORDESPILL_API FRundeDetaljer
{
	bool bFound = false;
	FPastRun Run;
	FRunRanks Ranks;
	/** Navnet paa builden, og en setning om den. */
	FString Name;
	FString Text;
	/** Figuren og dagen. */
	FString Who;
	TArray<FDetaljpunkt> Highlights;
	FDetaljkort Card;
	/** Slik de staar fra venstre, med spilleren i midten. Tom naar ingen hjalp til. */
	TArray<FDetaljmakker> Team;
	/** Tomme naar det ikke finnes noen annen runde. */
	TArray<FDetaljrad> Best;
	TArray<FDetaljrad> Previous;

	static FRundeDetaljer Read(const FStatBook& Book, int32 Index, const FDateTime& Now);
	static TArray<FDetaljrad> Compare(const FPastRun& Mine, const FPastRun& Other);
};

/** Veien gjennom runden, lagt inn i en ramme paa skjermen. Opp i verdenen er opp paa kartet. */
struct HORDESPILL_API FRundeKart
{
	FVector2f Middle = FVector2f(0.f, 0.f);
	FVector2f World = FVector2f(0.f, 0.f);
	/** Piksler per cm. Lik begge veier. */
	float Scale = 1.f;

	/** Hele veien faar plass innenfor margen. En kort vei forstoerres ikke mer enn at kartet viser MinWide. */
	static FRundeKart Fit(const TArray<FVector2f>& Path, const FVector2f& Corner, const FVector2f& Size, float Margin);
	FVector2f Place(const FVector2f& Point) const { return Middle + FVector2f(Point.Y - World.Y, World.X - Point.X) * Scale; }
	/** Prikker med jevn avstand langs veien. Lange veier faar lenger mellom dem, saa det aldri blir flere enn MaxDots. */
	TArray<FVector2f> GetDots(const TArray<FVector2f>& Path, float Gap) const;

	static constexpr float MinWide = 3000.f;
	static constexpr int32 MaxDots = 500;
};

namespace RundeDetaljer
{
	inline constexpr float Left = 100.f;
	/** Karakteren og navnet oeverst til hoeyre paa resultatet. */
	inline constexpr float BadgeX = 1300.f;

	void Draw(const RundeTegning::FPen& Pen, const FRundeDetaljer& View, const FDetaljvalg& Choice);
	/** De to fanene i RundeDetaljerLag.cpp. */
	void DrawCard(const RundeTegning::FPen& Pen, const FDetaljkort& Card);
	void DrawTeam(const RundeTegning::FPen& Pen, const TArray<FDetaljmakker>& Team);
	FDetaljkort ReadCard(const FPastRun& Run);
	TArray<FDetaljmakker> ReadTeam(const FPastRun& Run);
	void DrawBadge(const RundeTegning::FPen& Pen, const FRundeDetaljer& View);
}
