#pragma once

#include "CoreMinimal.h"
#include "MenyInnstillinger.h"

/** Skjermene fra spillet aapnes til runden er i gang, og veien tilbake. Nye sider, valg og faner meldes inn i MenyMelding.h, ikke her. */
enum class EMenyside : uint8 { Title, Main, Characters, Entering, Playing, Paused, Result, Upgrade, Settings, Updates, Chest };

enum class EMenyvalg : uint8 { Play, Characters, Settings, Updates, Quit, Resume, Restart, MainMenu };

/** Fanene paa hver figur, fra venstre. */
enum class EMenyfane : uint8 { Overview, Weapon, Talents, Awakening };

/** Det spillet maa gjoere etter et valg. Skjermbyttet er allerede gjort. */
enum class EMenyhandling : uint8 { None, EnterRun, RestartRun, Pause, Resume, LeaveRun, Quit };

/** Ren logikk for menyene, uten Slate og verden, saa den kan testes. */
class HORDESPILL_API FMenyFlyt
{
public:
	EMenyside GetSide() const { return Side; }
	/** Skjermen man kom fra, helt nederst. Settings i pausen har Paused. */
	EMenyside GetRoot() const { return Trail.Num() > 0 ? Trail[0].Side : Side; }
	/** Hvor mange sider man maa tilbake for aa komme dit. */
	int32 GetDepth() const { return Trail.Num(); }
	/** Nytt hver gang en skjerm aapnes, men det samme som foer naar man kommer tilbake til den. */
	int32 GetNumber() const { return Number; }
	/** Tittel, hovedmeny og sidene derfra, eller paa vei inn. */
	bool IsBeforeRun() const { return GetRoot() < EMenyside::Playing; }
	/** Skjermene der en figur staar bak menyen uten aa vaere tema for den. */
	bool HasFigureBehind() const { return IsBeforeRun() && Side != EMenyside::Characters && Side != EMenyside::Entering; }
	/** Figuren paa forsiden staar bare paa tittelen. Fra hovedmenyen og videre vises den spilleren skal spille. */
	bool IsShowingCover() const { return Side == EMenyside::Title; }
	/** Runden er i gang, men skal staa helt stille. */
	bool IsHoldingRun() const
	{
		const EMenyside Root = GetRoot();
		return Root == EMenyside::Paused || Root == EMenyside::Upgrade || Root == EMenyside::Chest || (Root == EMenyside::Playing && GetDepth() > 0);
	}
	/** Characters er oppe, eller en side som er aapnet derfra. Da vises figuren som er bladd fram. */
	bool IsBrowsing() const { return Side == EMenyside::Characters || Trail.ContainsByPredicate([](const FSpor& Step) { return Step.Side == EMenyside::Characters; }); }
	/** Maalerne og hintene fra runden skal ikke skinne gjennom menyene og kortene. */
	bool IsHidingMeters() const { return IsBeforeRun() || IsHoldingRun(); }
	/** Valgene paa skjermen, ovenfra og ned. Tom for skjermer uten liste. */
	static TArray<EMenyvalg> GetChoices(EMenyside Side);
	int32 GetMarked() const { return Marked; }

	/** Flytter markeringen og gaar rundt i endene. */
	void Move(int32 Step);
	/** Musa over et valg. */
	void Mark(int32 Index);
	/** Enter paa det markerte valget, eller en vilkaarlig tast paa tittelskjermen. */
	EMenyhandling Confirm();
	EMenyhandling Choose(EMenyvalg Choice);
	/** Esc. */
	EMenyhandling Back();
	/** Aapner en side som er meldt inn. Fra runden stopper den runden til man gaar tilbake. */
	EMenyhandling Open(FName Id);
	/** Rett inn i runden, ogsaa fra en side som er aapnet fra hovedmenyen. */
	EMenyhandling StartRun();
	/** Til hovedmenyen fra runden, pausen eller resultatet, ogsaa naar en side ligger oppaa. ThenPage aapnes oppaa hovedmenyen. */
	EMenyhandling LeaveRun(FName ThenPage = NAME_None);
	/** Bygger det som er meldt inn paa skjermen, paa nytt. */
	void Renew() { Number = ++LastNumber; }

	/** Fanen blir staaende naar man blar til en annen figur, og er Overview hver gang siden aapnes. */
	EMenyfane GetTab() const { return Tab; }
	/** Fanene fra venstre. */
	static TArray<EMenyfane> GetTabs();
	/** Neste fane paa Characters og i Settings. Gaar rundt i endene. */
	void MoveTab(int32 Step);
	void ShowTab(EMenyfane NewTab);
	/** Fanen i Settings. Audio hver gang siden aapnes. */
	EMenyinnstillingsfane GetSettingsTab() const { return SettingsTab; }
	void ShowSettingsTab(EMenyinnstillingsfane NewTab);

	/** Resultatet har to sider: tallene, og historien om runden. Tallene vises foerst. */
	bool IsShowingRun() const { return bShowingRun; }
	void ShowRun(bool bShow) { bShowingRun = bShow && Side == EMenyside::Result; }

	/** Kamerareisen inn i runden er ferdig. */
	void FinishEntering();
	void PlayerDied();

	/** Nytt nivaa: Count kort aa velge mellom. Et nytt tilbud erstatter det gamle. Er spillet pauset, kommer kortene etter pausen. */
	void OfferUpgrade(int32 Count);
	/** Alle valgene er tatt. */
	void EndUpgrade();

	/** En kiste er aapnet. false hvis en annen skjerm er oppe. Kort som kommer mens den vises, venter til den er lukket. */
	bool OpenChest();
	void CloseChest();

private:
	/** En skjerm man kommer tilbake til, slik den ble forlatt. */
	struct FSpor
	{
		EMenyside Side;
		EMenyfane Tab;
		int32 Marked;
		int32 Number;
		bool bShowingRun;
	};

	/** Bytter skjerm og glemmer veien tilbake. */
	void Show(EMenyside NewSide);
	/** Legger en side oppaa den som vises. */
	void Enter(EMenyside NewSide);
	/** Antall ting aa markere paa skjermen: valg, kort eller innstillinger. */
	int32 GetNumRows() const;

	EMenyside Side = EMenyside::Title;
	TArray<FSpor> Trail;
	EMenyfane Tab = EMenyfane::Overview;
	EMenyinnstillingsfane SettingsTab = EMenyinnstillingsfane::Audio;
	int32 Marked = 0;
	/** Kort som venter paa et valg. 0 = ingen. */
	int32 NumCards = 0;
	int32 Number = 1;
	int32 LastNumber = 1;
	bool bShowingRun = false;
};
