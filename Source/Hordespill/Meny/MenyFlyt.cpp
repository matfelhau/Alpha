#include "MenyFlyt.h"

TConstArrayView<EMenyvalg> FMenyFlyt::GetChoices(EMenyside Side)
{
	static const EMenyvalg Main[] = { EMenyvalg::Play, EMenyvalg::Characters, EMenyvalg::Settings, EMenyvalg::Quit };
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
}

void FMenyFlyt::Move(int32 Step)
{
	const TConstArrayView<EMenyvalg> Choices = GetChoices(Side);
	const int32 Direction = Step > 0 ? 1 : -1;
	if (Side == EMenyside::Upgrade && Step != 0)
	{
		Marked = (Marked + Direction + NumCards) % NumCards;
		return;
	}
	if (Choices.Num() == 0 || Step == 0) { return; }
	for (int32 Tries = 0; Tries < Choices.Num(); ++Tries)
	{
		Marked = (Marked + Direction + Choices.Num()) % Choices.Num();
		if (IsEnabled(Choices[Marked])) { return; }
	}
}

void FMenyFlyt::Mark(int32 Index)
{
	if (Side == EMenyside::Upgrade && Index >= 0 && Index < NumCards) { Marked = Index; }
	const TConstArrayView<EMenyvalg> Choices = GetChoices(Side);
	if (Choices.IsValidIndex(Index) && IsEnabled(Choices[Index])) { Marked = Index; }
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
	if (!IsEnabled(Choice) || !GetChoices(Side).Contains(Choice)) { return EMenyhandling::None; }
	switch (Choice)
	{
	case EMenyvalg::Play: Show(EMenyside::Entering); return EMenyhandling::EnterRun;
	case EMenyvalg::Characters: Show(EMenyside::Characters); return EMenyhandling::None;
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
	if (Side != EMenyside::Paused) { Show(EMenyside::Upgrade); }
}

void FMenyFlyt::EndUpgrade()
{
	NumCards = 0;
	if (Side == EMenyside::Upgrade) { Show(EMenyside::Playing); }
}
