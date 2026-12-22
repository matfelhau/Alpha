#pragma once

#include "CoreMinimal.h"
#include "SummonSim.h"

/** Det som ligger over Summon-siden. */
enum class ESummonPanel : uint8 { None, Details, History, Starlight };

/** Ren logikk for Summon-siden: hva som er markert, og hvordan trekkene vises ett og ett. Uten Slate og verden, saa den kan testes. */
class HORDESPILL_API FSummonFlyt
{
public:
	/** Lyset foer det foerste kortet. */
	static constexpr float GateSeconds = 1.8f;

	ESummonBanner GetBanner() const { return Banner; }
	void ShowBanner(ESummonBanner NewBanner);
	void MoveBanner() { ShowBanner(Banner == ESummonBanner::Characters ? ESummonBanner::Weapons : ESummonBanner::Characters); }
	/** 0 er ett trekk, og 1 er ti. */
	int32 GetMarked() const { return Marked; }
	void Mark(int32 Index);
	static int32 GetCount(int32 Index) { return Index == 0 ? 1 : 10; }
	ESummonPanel GetPanel() const { return Panel; }
	/** Lukker panelet hvis det alt er oppe. */
	void Toggle(ESummonPanel NewPanel);

	void Start(const TArray<FSummonResult>& NewResults);
	void Tick(float DeltaSeconds);
	bool IsRevealing() const { return Results.Num() > 0; }
	/** Lyset er oppe, og ingen kort er vist. */
	bool IsAtGate() const { return IsRevealing() && GateTime < GateSeconds; }
	/** 0..1 */
	float GetGate() const { return FMath::Clamp(GateTime / GateSeconds, 0.f, 1.f); }
	/** Fargen paa lyset, som stjerner. Stiger fra 3 til det beste i trekket. */
	int32 GetGateStars() const;
	const TArray<FSummonResult>& GetResults() const { return Results; }
	/** Kort som er snudd. */
	int32 GetShown() const { return Shown; }
	/** Kortet som vises stort: det nyeste av de beste som er snudd. INDEX_NONE foer det foerste. */
	int32 GetFocus() const;
	/** De beste stjernene paa kort som er snudd siden sist, til lyden. 0 naar det ikke er noen nye. */
	int32 TakeNewStars();

	/** Hopper over lyset. Kalles naar spilleren holder inne. */
	void SkipGate();
	/** Enter: til neste med 5 stjerner, eller tilbake til siden naar alt er vist. Gjoer ingenting mens lyset er oppe. */
	void Next();
	/** Esc: viser alt med en gang, eller gaar tilbake til siden. */
	void Skip();

private:
	void ShowOne();

	ESummonBanner Banner = ESummonBanner::Characters;
	int32 Marked = 0;
	ESummonPanel Panel = ESummonPanel::None;
	TArray<FSummonResult> Results;
	float GateTime = 0.f;
	int32 Shown = 0;
	int32 Heard = 0;
	float Wait = 0.f;
	/** 5 stjerner blir staaende til spilleren gaar videre. */
	bool bStopped = false;
};
