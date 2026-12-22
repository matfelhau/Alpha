#include "MenyFlyt.h"

#include "../Shop/WalletSim.h"
#include "MenyInnstillinger.h"

TConstArrayView<EMenyvalg> FMenyFlyt::GetChoices(EMenyside Side)
{
	static const EMenyvalg Main[] = { EMenyvalg::Play, EMenyvalg::Characters, EMenyvalg::Shop, EMenyvalg::Settings, EMenyvalg::Updates, EMenyvalg::Quit };
	static const EMenyvalg Paused[] = { EMenyvalg::Resume, EMenyvalg::Restart, EMenyvalg::Settings, EMenyvalg::MainMenu };
	static const EMenyvalg Result[] = { EMenyvalg::Restart, EMenyvalg::MainMenu };
	switch (Side)
	{
	case EMenyside::Main: return Main;
	case EMenyside::Paused: return Paused;
	case EMenyside::Result: return Result;
	default: return {};
	}
}

void FMenyFlyt::Show(EMenyside NewSide)
{
	Side = NewSide;
	Marked = 0;
	Tab = EMenyfane::Overview;
	ShopTab = EMenybutikk::Supplies;
	bShowingRun = false;
}

int32 FMenyFlyt::GetNumRows() const
{
	switch (Side)
	{
	case EMenyside::Upgrade: return NumCards;
	case EMenyside::Settings: return FMenyInnstillinger::NumRows;
	case EMenyside::Shop: return ShopTab == EMenybutikk::Supplies ? FWallet::GetItems().Num() : 0;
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
	const TConstArrayView<EMenyvalg> Choices = GetChoices(Side);
	return Choices.IsValidIndex(Marked) ? Choose(Choices[Marked]) : EMenyhandling::None;
}

EMenyhandling FMenyFlyt::Choose(EMenyvalg Choice)
{
	// Et valg som ikke staar paa skjermen, kan ikke utloeses av et sent klikk.
	if (!GetChoices(Side).Contains(Choice)) { return EMenyhandling::None; }
	switch (Choice)
	{
	case EMenyvalg::Play: Show(EMenyside::Entering); return EMenyhandling::EnterRun;
	case EMenyvalg::Characters: Show(EMenyside::Characters); return EMenyhandling::None;
	case EMenyvalg::Shop: Show(EMenyside::Shop); return EMenyhandling::None;
	case EMenyvalg::Settings:
		SettingsFrom = Side;
		Show(EMenyside::Settings);
		return EMenyhandling::None;
	case EMenyvalg::Updates: Show(EMenyside::Updates); return EMenyhandling::None;
	case EMenyvalg::Resume: return Back();
	case EMenyvalg::Restart:
		NumCards = 0;
		Show(EMenyside::Playing);
		return EMenyhandling::RestartRun;
	case EMenyvalg::MainMenu:
		NumCards = 0;
		Show(EMenyside::Main); return EMenyhandling::LeaveRun;
	case EMenyvalg::Quit: return EMenyhandling::Quit;
	default: return EMenyhandling::None;
	}
}

EMenyhandling FMenyFlyt::Back()
{
	switch (Side)
	{
	case EMenyside::Main: Show(EMenyside::Title); return EMenyhandling::None;
	case EMenyside::Characters:
		Show(EMenyside::Main);
		Marked = 1;
		return EMenyhandling::None;
	case EMenyside::Settings:
		Show(SettingsFrom);
		Marked = GetChoices(Side).Find(EMenyvalg::Settings);
		return EMenyhandling::None;
	case EMenyside::Shop:
		Show(EMenyside::Main);
		Marked = GetChoices(Side).Find(EMenyvalg::Shop);
		return EMenyhandling::None;
	case EMenyside::Updates:
		Show(EMenyside::Main);
		Marked = GetChoices(Side).Find(EMenyvalg::Updates);
		return EMenyhandling::None;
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
	const int32 Direction = Step > 0 ? 1 : -1;
	ShowTab(static_cast<EMenyfane>((static_cast<int32>(Tab) + Direction + NumTabs) % NumTabs));
}

void FMenyFlyt::ShowTab(EMenyfane NewTab)
{
	if (Side == EMenyside::Characters) { Tab = NewTab; }
}

void FMenyFlyt::MoveShopTab(int32 Step)
{
	if (Step == 0) { return; }
	ShowShopTab(static_cast<EMenybutikk>((static_cast<int32>(ShopTab) + (Step > 0 ? 1 : -1) + NumShopTabs) % NumShopTabs));
}

void FMenyFlyt::ShowShopTab(EMenybutikk NewTab)
{
	if (Side != EMenyside::Shop || ShopTab == NewTab) { return; }
	ShopTab = NewTab;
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
