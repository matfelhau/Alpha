#pragma once

#include "CoreMinimal.h"

/** Skjermene fra spillet aapnes til runden er i gang, og veien tilbake. */
enum class EMenyside : uint8 { Title, Main, Characters, Entering, Playing, Paused, Result, Upgrade };

enum class EMenyvalg : uint8 { Play, Characters, Settings, Quit, Resume, Restart, MainMenu };

/** Fanene paa hver figur, fra venstre. */
enum class EMenyfane : uint8 { Overview, Weapon, Talents, Awakening };

/** Det spillet maa gjoere etter et valg. Skjermbyttet er allerede gjort. */
enum class EMenyhandling : uint8 { None, EnterRun, RestartRun, Pause, Resume, LeaveRun, Quit };

/** Ren logikk for menyene, uten Slate og verden, saa den kan testes. */
class HORDESPILL_API FMenyFlyt
{
public:
	EMenyside GetSide() const { return Side; }
	/** Tittel, hovedmeny, figurer eller paa vei inn. */
	bool IsBeforeRun() const { return Side < EMenyside::Playing; }
	/** Runden er i gang, men skal staa helt stille. */
	bool IsHoldingRun() const { return Side == EMenyside::Paused || Side == EMenyside::Upgrade; }
	/** Valgene paa skjermen, ovenfra og ned. Tom for skjermer uten liste. */
	static TConstArrayView<EMenyvalg> GetChoices(EMenyside Side);
	/** Innstillingene lages i #10 og er av til da. */
	static bool IsEnabled(EMenyvalg Choice) { return Choice != EMenyvalg::Settings; }
	int32 GetMarked() const { return Marked; }

	/** Flytter markeringen, hopper over valg som er av, og gaar rundt i endene. */
	void Move(int32 Step);
	/** Musa over et valg. */
	void Mark(int32 Index);
	/** Enter paa det markerte valget, eller en vilkaarlig tast paa tittelskjermen. */
	EMenyhandling Confirm();
	EMenyhandling Choose(EMenyvalg Choice);
	/** Esc. */
	EMenyhandling Back();

	/** Fanen blir staaende naar man blar til en annen figur, og er Overview hver gang siden aapnes. */
	EMenyfane GetTab() const { return Tab; }
	static constexpr int32 NumTabs = 4;
	/** Gaar rundt i endene. */
	void MoveTab(int32 Step);
	void ShowTab(EMenyfane NewTab);

	/** Kamerareisen inn i runden er ferdig. */
	void FinishEntering();
	void PlayerDied();

	/** Nytt nivaa: Count kort aa velge mellom. Et nytt tilbud erstatter det gamle. Er spillet pauset, kommer kortene etter pausen. */
	void OfferUpgrade(int32 Count);
	/** Alle valgene er tatt. */
	void EndUpgrade();

private:
	void Show(EMenyside NewSide);

	EMenyside Side = EMenyside::Title;
	EMenyfane Tab = EMenyfane::Overview;
	int32 Marked = 0;
	/** Kort som venter paa et valg. 0 = ingen. */
	int32 NumCards = 0;
};
