#pragma once

#include "CoreMinimal.h"

/** Skjermene fra spillet aapnes til runden er i gang, og veien tilbake. */
enum class EMenyside : uint8 { Title, Main, Characters, Entering, Playing, Paused, Result, Upgrade, Settings, Updates, Chest, Shop };

enum class EMenyvalg : uint8 { Play, Characters, Shop, Settings, Updates, Quit, Resume, Restart, MainMenu };

/** Fanene paa hver figur, fra venstre. */
enum class EMenyfane : uint8 { Overview, Weapon, Talents, Awakening };

/** Fanene i shoppen, fra venstre. */
enum class EMenybutikk : uint8 { Supplies, Moonglass };

/** Det spillet maa gjoere etter et valg. Skjermbyttet er allerede gjort. */
enum class EMenyhandling : uint8 { None, EnterRun, RestartRun, Pause, Resume, LeaveRun, Quit };

/** Ren logikk for menyene, uten Slate og verden, saa den kan testes. */
class HORDESPILL_API FMenyFlyt
{
public:
	EMenyside GetSide() const { return Side; }
	/** Tittel, hovedmeny, figurer, shoppen, versjonsloggen eller paa vei inn. */
	bool IsBeforeRun() const { return Side < EMenyside::Playing || Side == EMenyside::Updates || Side == EMenyside::Shop || (Side == EMenyside::Settings && SettingsFrom == EMenyside::Main); }
	/** Skjermene der en figur staar bak menyen uten aa vaere tema for den. */
	bool HasFigureBehind() const { return IsBeforeRun() && Side != EMenyside::Characters && Side != EMenyside::Shop && Side != EMenyside::Entering; }
	/** Figuren paa forsiden staar bare paa tittelen. Fra hovedmenyen og videre vises den spilleren skal spille. */
	bool IsShowingCover() const { return Side == EMenyside::Title; }
	/** Runden er i gang, men skal staa helt stille. */
	bool IsHoldingRun() const { return Side == EMenyside::Paused || Side == EMenyside::Upgrade || Side == EMenyside::Chest || (Side == EMenyside::Settings && SettingsFrom == EMenyside::Paused); }
	/** Maalerne og hintene fra runden skal ikke skinne gjennom menyene og kortene. */
	bool IsHidingMeters() const { return IsBeforeRun() || IsHoldingRun(); }
	/** Valgene paa skjermen, ovenfra og ned. Tom for skjermer uten liste. */
	static TConstArrayView<EMenyvalg> GetChoices(EMenyside Side);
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

	/** Fanen blir staaende naar man blar til en annen figur, og er Overview hver gang siden aapnes. */
	EMenyfane GetTab() const { return Tab; }
	static constexpr int32 NumTabs = 4;
	/** Gaar rundt i endene. */
	void MoveTab(int32 Step);
	void ShowTab(EMenyfane NewTab);

	/** Er Supplies hver gang shoppen aapnes. */
	EMenybutikk GetShopTab() const { return ShopTab; }
	static constexpr int32 NumShopTabs = 2;
	void MoveShopTab(int32 Step);
	void ShowShopTab(EMenybutikk NewTab);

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
	void Show(EMenyside NewSide);
	/** Antall ting aa markere paa skjermen: valg, kort, varer eller innstillinger. */
	int32 GetNumRows() const;

	EMenyside Side = EMenyside::Title;
	/** Innstillingene aapnes baade fra hovedmenyen og fra pausen. */
	EMenyside SettingsFrom = EMenyside::Main;
	EMenyfane Tab = EMenyfane::Overview;
	EMenybutikk ShopTab = EMenybutikk::Supplies;
	int32 Marked = 0;
	/** Kort som venter paa et valg. 0 = ingen. */
	int32 NumCards = 0;
	bool bShowingRun = false;
};
