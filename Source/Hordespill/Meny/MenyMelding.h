#pragma once

#include "CoreMinimal.h"
#include "MenyFlyt.h"

class AMenyActor;
class SWidget;
namespace RundeTegning { struct FPen; }

/**
 * Her meldes nye deler av menyene inn, hver fra sin egen fil. Ingen andre filer trenger aa endres. Se docs/UI-DELER.md.
 *
 *	static const TMeldt<FMenySide> Meldt(FMenySide{ .Id = TEXT("records"), .Title = GameText::Records, .In = { EMenyside::Main }, .Order = 35,
 *		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SRekordSide, &Menu); } });
 */

/** Kameraet og figuren bak en side foer runden. */
struct FMenyUtsnitt
{
	/** Avstand, plass paa skjermen (-1 = venstre kant, 1 = hoeyre) og hoeyden kameraet ser paa. */
	FVector Shot = FVector(660.0, 0.36, 106.0);
	/** Hvor mye figuren er snudd bort fra kameraet, i grader. */
	float Yaw = 0.f;
	/** Id til en figur eller et vaapen i figurlisten som skal staa der i stedet for den valgte figuren. */
	FName Subject;
	/** Ingen staar der, for sider som har innhold i midten. */
	bool bEmpty = false;
	/** Figuren stiller seg opp en gang og blir staaende, for eksempel naar hun nettopp er trukket. */
	bool bReveal = false;
};

/** En hel skjerm. Faar tastene foer menyen, gjennom OnKeyDown paa det Build lager. Esc gaar tilbake av seg selv. */
struct FMenySide
{
	FName Id;
	/** Teksten paa valget som aapner siden. */
	const TCHAR* Title = TEXT("");
	/** Skjermene som faar valget: Main, Paused eller Result. Tom naar siden bare aapnes med AMenyActor::OpenPage. */
	TArray<EMenyside> In;
	/** Plassen i listen. De faste valgene staar paa 10, 20, 30 og saa videre, i rekkefoelgen de vises. */
	int32 Order = 1000;
	/** Kalles hver gang siden aapnes. Er noe byttet mens den er oppe, kalles den paa nytt av AMenyActor::RebuildPage. */
	TFunction<TSharedRef<SWidget>(AMenyActor&)> Build;
	/** Liten tekst til hoeyre paa valget. Leses hver rute. */
	TFunction<FString(AMenyActor&)> Note;
	/** Leses hver rute, saa figuren kan dreies og kameraet flyttes. Uten staar begge som i hovedmenyen. */
	TFunction<FMenyUtsnitt(AMenyActor&)> View;
	/** Play aapner denne siden foerst, og siden starter runden med AMenyActor::StartRun. Bare en side kan ha dette. */
	bool bBeforeRun = false;
};

/** En fane paa Characters. De faste staar paa 10 til 40. Bygges paa nytt naar figuren, elementet eller vaapenet byttes. */
struct FMenyFane
{
	FName Id;
	const TCHAR* Title = TEXT("");
	int32 Order = 1000;
	/** Figure er plassen i MenyFigurer::All(). Bredden er 560. */
	TFunction<TSharedRef<SWidget>(AMenyActor&, int32 Figure)> Build;
};

/** Noe ekstra oppaa en skjerm som finnes fra foer. Faar hele skjermen, og bygges hver gang skjermen aapnes. */
struct FMenyTillegg
{
	FName Id;
	EMenyside Side = EMenyside::Main;
	TFunction<TSharedRef<SWidget>(AMenyActor&)> Build;
};

/** En prikk med en kort linje ved siden av et valg i hovedmenyen, naar det er noe nytt der. */
struct FMenyPrikk
{
	FName Id;
	/** Id til siden, eller play, characters, settings, updates eller quit. */
	FName Choice;
	/** Leses hver rute. Tom gir ingen prikk. */
	TFunction<FString(AMenyActor&)> Line;
	/** Center er rett til hoeyre for navnet paa valget. */
	TFunction<void(const RundeTegning::FPen& Pen, const FVector2f& Center, const FString& Line)> Draw;
};

/** Et bilde til -MenyBilder. Sider i hovedmenyen og faner tas bilde av uten dette. */
struct FMenyBilde
{
	/** Navnet paa filen. */
	FName Id;
	/** Bildet foer, f.eks. 07_run. Uten kommer det til slutt. */
	FString After;
	float Wait = 1.5f;
	/** false = ikke klar, proev igjen neste rute. Skal etterlate menyen slik at neste bilde fortsatt virker. */
	TFunction<bool(AMenyActor&)> Before;
};

/** Melder inn saa lenge den lever. Skrives som en static const nederst i filen til den nye delen. */
template <typename FDel>
class TMeldt
{
public:
	explicit TMeldt(FDel Part) : Id(Part.Id)
	{
		TArray<FDel>& Parts = List();
		// En plass som er ledig, brukes igjen. De andre flytter seg aldri, for plassen er nummeret deres i EMenyside og EMenyfane.
		int32 Place = Parts.IndexOfByPredicate([this](const FDel& Other) { return Other.Id == Id; });
		checkf(!Id.IsNone() && Place == INDEX_NONE, TEXT("%s mangler id eller er meldt inn to ganger"), *Id.ToString());
		Place = Parts.IndexOfByPredicate([](const FDel& Other) { return Other.Id.IsNone(); });
		if (Place == INDEX_NONE) { Place = Parts.AddDefaulted(); }
		Parts[Place] = MoveTemp(Part);
	}
	~TMeldt()
	{
		for (FDel& Part : List()) { if (Part.Id == Id) { Part = FDel(); } }
	}
	TMeldt(const TMeldt&) = delete;
	TMeldt& operator=(const TMeldt&) = delete;

	/** Alt som er meldt inn. Plasser uten Id er ledige. */
	static const TArray<FDel>& All() { return List(); }

private:
	static TArray<FDel>& List()
	{
		static TArray<FDel> Parts;
		return Parts;
	}

	FName Id;
};

namespace MenyMelding
{
	/** Verdier herfra og opp i EMenyside, EMenyvalg og EMenyfane er plassen i listen over det som er meldt inn. */
	constexpr int32 First = 100;

	/** null for de faste. */
	const FMenySide* FindSide(EMenyside Side);
	/** Siden et valg aapner. */
	const FMenySide* FindSide(EMenyvalg Choice);
	const FMenyFane* FindTab(EMenyfane Tab);
	/** Siden Play gaar innom, eller null. */
	const FMenySide* FindBeforeRun();
	/** Navnet FMenyPrikk bruker. None for valgene i pausen. */
	FName GetName(EMenyvalg Choice);
	/** Hoeyden paa hver rad i en liste med saa mange valg, uten RowGap. Lavere fra elleve, saa listen staar over bunnlinjen. */
	float GetRowHeight(int32 Choices);
	/** Luften mellom to rader. */
	constexpr float RowGap = 6.f;
	TOptional<EMenyside> GetSide(FName Id);
	TOptional<EMenyfane> GetTab(FName Id);
}
