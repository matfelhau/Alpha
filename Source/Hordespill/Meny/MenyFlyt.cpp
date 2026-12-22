#include "MenyFlyt.h"

#include "Algo/StableSort.h"
#include "MenyInnstillinger.h"
#include "MenyMelding.h"

namespace
{
	/** De faste foerst paa 10, 20 og saa videre, og det som er meldt inn mellom dem. */
	template <typename EVerdi>
	struct TPlass
	{
		int32 Order;
		EVerdi Value;
	};

	template <typename EVerdi>
	TArray<EVerdi> Sorted(TArray<TPlass<EVerdi>>& Places)
	{
		Algo::StableSort(Places, [](const TPlass<EVerdi>& A, const TPlass<EVerdi>& B) { return A.Order < B.Order; });
		TArray<EVerdi> Out;
		for (const TPlass<EVerdi>& Place : Places) { Out.Add(Place.Value); }
		return Out;
	}
}

TArray<EMenyvalg> FMenyFlyt::GetChoices(EMenyside Side)
{
	TArray<TPlass<EMenyvalg>> Places;
	auto Add = [&Places](std::initializer_list<EMenyvalg> Choices) { for (const EMenyvalg Choice : Choices) { Places.Add({ 10 * (Places.Num() + 1), Choice }); } };
	switch (Side)
	{
	case EMenyside::Main: Add({ EMenyvalg::Play, EMenyvalg::Characters, EMenyvalg::Settings, EMenyvalg::Updates, EMenyvalg::Quit }); break;
	case EMenyside::Paused: Add({ EMenyvalg::Resume, EMenyvalg::Restart, EMenyvalg::Settings, EMenyvalg::MainMenu }); break;
	case EMenyside::Result: Add({ EMenyvalg::Restart, EMenyvalg::MainMenu }); break;
	default: return {};
	}
	const TArray<FMenySide>& Extras = TMeldt<FMenySide>::All();
	for (int32 Place = 0; Place < Extras.Num(); ++Place)
	{
		if (Extras[Place].In.Contains(Side)) { Places.Add({ Extras[Place].Order, static_cast<EMenyvalg>(MenyMelding::First + Place) }); }
	}
	return Sorted(Places);
}

TArray<EMenyfane> FMenyFlyt::GetTabs()
{
	TArray<TPlass<EMenyfane>> Places = { { 10, EMenyfane::Overview }, { 20, EMenyfane::Weapon }, { 30, EMenyfane::Talents }, { 40, EMenyfane::Awakening } };
	const TArray<FMenyFane>& Extras = TMeldt<FMenyFane>::All();
	for (int32 Place = 0; Place < Extras.Num(); ++Place)
	{
		if (!Extras[Place].Id.IsNone()) { Places.Add({ Extras[Place].Order, static_cast<EMenyfane>(MenyMelding::First + Place) }); }
	}
	return Sorted(Places);
}

void FMenyFlyt::Show(EMenyside NewSide)
{
	Trail.Reset();
	Side = NewSide;
	Marked = 0;
	Tab = EMenyfane::Overview;
	Renew();
	bShowingRun = false;
}

void FMenyFlyt::Enter(EMenyside NewSide)
{
	TArray<FSpor> Path = MoveTemp(Trail);
	Path.Add({ Side, Tab, Marked, Number, bShowingRun });
	Show(NewSide);
	Trail = MoveTemp(Path);
}

int32 FMenyFlyt::GetNumRows() const
{
	switch (Side)
	{
	case EMenyside::Upgrade: return NumCards;
	case EMenyside::Settings: return FMenyInnstillinger::GetRows(SettingsTab).Num();
	default: return GetChoices(Side).Num();
	}
}

void FMenyFlyt::Move(int32 Step)
{
	const int32 Count = GetNumRows();
	if (Count == 0 || Step == 0) { return; }
	Marked = (Marked + (Step > 0 ? 1 : -1) + Count) % Count;
}

void FMenyFlyt::Mark(int32 Index)
{
	if (Index >= 0 && Index < GetNumRows()) { Marked = Index; }
}

EMenyhandling FMenyFlyt::Confirm()
{
	if (Side == EMenyside::Title) { Show(EMenyside::Main); return EMenyhandling::None; }
	const TArray<EMenyvalg> Choices = GetChoices(Side);
	return Choices.IsValidIndex(Marked) ? Choose(Choices[Marked]) : EMenyhandling::None;
}

EMenyhandling FMenyFlyt::Choose(EMenyvalg Choice)
{
	// Et valg som ikke staar paa skjermen, kan ikke utloeses av et sent klikk.
	const int32 Place = GetChoices(Side).Find(Choice);
	if (Place == INDEX_NONE) { return EMenyhandling::None; }
	// Staar markert naar man kommer tilbake.
	Marked = Place;
	if (const FMenySide* Page = MenyMelding::FindSide(Choice)) { return Open(Page->Id); }
	switch (Choice)
	{
	case EMenyvalg::Play:
	{
		const FMenySide* First = MenyMelding::FindBeforeRun();
		return First ? Open(First->Id) : StartRun();
	}
	case EMenyvalg::Characters: Enter(EMenyside::Characters); return EMenyhandling::None;
	case EMenyvalg::Settings:
		SettingsTab = EMenyinnstillingsfane::Audio;
		Enter(EMenyside::Settings);
		return EMenyhandling::None;
	case EMenyvalg::Updates: Enter(EMenyside::Updates); return EMenyhandling::None;
	case EMenyvalg::Resume: return Back();
	case EMenyvalg::Restart:
		NumCards = 0;
		Show(EMenyside::Playing);
		return EMenyhandling::RestartRun;
	case EMenyvalg::MainMenu: return LeaveRun();
	case EMenyvalg::Quit: return EMenyhandling::Quit;
	default: return EMenyhandling::None;
	}
}

EMenyhandling FMenyFlyt::Open(FName Id)
{
	const TOptional<EMenyside> Page = MenyMelding::GetSide(Id);
	if (!Page.IsSet() || Side == Page.GetValue() || Side == EMenyside::Title || Side == EMenyside::Entering) { return EMenyhandling::None; }
	const bool bFromRun = Side == EMenyside::Playing;
	Enter(Page.GetValue());
	return bFromRun ? EMenyhandling::Pause : EMenyhandling::None;
}

EMenyhandling FMenyFlyt::StartRun()
{
	if (GetRoot() != EMenyside::Main) { return EMenyhandling::None; }
	Show(EMenyside::Entering);
	return EMenyhandling::EnterRun;
}

EMenyhandling FMenyFlyt::LeaveRun(FName ThenPage)
{
	const EMenyside Root = GetRoot();
	if (Root != EMenyside::Playing && Root != EMenyside::Paused && Root != EMenyside::Result) { return EMenyhandling::None; }
	NumCards = 0;
	Show(EMenyside::Main);
	Open(ThenPage);
	return EMenyhandling::LeaveRun;
}

EMenyhandling FMenyFlyt::Back()
{
	if (Trail.Num() > 0)
	{
		const FSpor Step = Trail.Pop();
		Side = Step.Side;
		Tab = Step.Tab;
		Marked = Step.Marked;
		Number = Step.Number;
		bShowingRun = Step.bShowingRun;
		if (Side != EMenyside::Playing) { return EMenyhandling::None; }
		// Kort som kom mens siden var oppe, vises naa.
		if (NumCards > 0) { Show(EMenyside::Upgrade); }
		return NumCards > 0 ? EMenyhandling::Pause : EMenyhandling::Resume;
	}
	switch (Side)
	{
	case EMenyside::Main: Show(EMenyside::Title); return EMenyhandling::None;
	case EMenyside::Playing: Show(EMenyside::Paused); return EMenyhandling::Pause;
	case EMenyside::Upgrade: Show(EMenyside::Paused); return EMenyhandling::Pause;
	case EMenyside::Paused:
		// Kortene kommer tilbake, og da skal runden fortsatt staa stille.
		Show(NumCards > 0 ? EMenyside::Upgrade : EMenyside::Playing);
		return NumCards > 0 ? EMenyhandling::Pause : EMenyhandling::Resume;
	default: return EMenyhandling::None;
	}
}

void FMenyFlyt::MoveTab(int32 Step)
{
	if (Step == 0) { return; }
	if (Side == EMenyside::Settings)
	{
		constexpr int32 Count = static_cast<int32>(EMenyinnstillingsfane::Count);
		ShowSettingsTab(static_cast<EMenyinnstillingsfane>((static_cast<int32>(SettingsTab) + (Step > 0 ? 1 : -1) + Count) % Count));
		return;
	}
	const TArray<EMenyfane> Tabs = GetTabs();
	ShowTab(Tabs[(FMath::Max(0, Tabs.Find(Tab)) + (Step > 0 ? 1 : -1) + Tabs.Num()) % Tabs.Num()]);
}

void FMenyFlyt::ShowTab(EMenyfane NewTab)
{
	if (Side == EMenyside::Characters) { Tab = NewTab; }
}

void FMenyFlyt::ShowSettingsTab(EMenyinnstillingsfane NewTab)
{
	if (Side != EMenyside::Settings || NewTab == SettingsTab) { return; }
	SettingsTab = NewTab;
	Marked = 0;
}

void FMenyFlyt::FinishEntering()
{
	if (Side == EMenyside::Entering) { Show(EMenyside::Playing); }
}

void FMenyFlyt::PlayerDied()
{
	if (Side != EMenyside::Playing && !IsHoldingRun()) { return; }
	NumCards = 0;
	Show(EMenyside::Result);
}

void FMenyFlyt::OfferUpgrade(int32 Count)
{
	if (Count <= 0 || (Side != EMenyside::Playing && !IsHoldingRun())) { return; }
	NumCards = Count;
	if (Side == EMenyside::Playing || Side == EMenyside::Upgrade) { Show(EMenyside::Upgrade); }
}

void FMenyFlyt::EndUpgrade()
{
	NumCards = 0;
	if (Side == EMenyside::Upgrade) { Show(EMenyside::Playing); }
}

bool FMenyFlyt::OpenChest()
{
	if (Side != EMenyside::Playing) { return false; }
	Show(EMenyside::Chest);
	return true;
}

void FMenyFlyt::CloseChest()
{
	if (Side == EMenyside::Chest) { Show(NumCards > 0 ? EMenyside::Upgrade : EMenyside::Playing); }
}
