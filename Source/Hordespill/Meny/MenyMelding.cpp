#include "MenyMelding.h"

#include "Widgets/SWidget.h"

namespace
{
	template <typename FDel>
	const FDel* FindPart(int32 Number)
	{
		const TArray<FDel>& Parts = TMeldt<FDel>::All();
		const int32 Place = Number - MenyMelding::First;
		return Parts.IsValidIndex(Place) && !Parts[Place].Id.IsNone() ? &Parts[Place] : nullptr;
	}

	template <typename FDel, typename EVerdi>
	TOptional<EVerdi> GetValue(FName Id)
	{
		const int32 Place = Id.IsNone() ? INDEX_NONE : TMeldt<FDel>::All().IndexOfByPredicate([Id](const FDel& Part) { return Part.Id == Id; });
		return Place == INDEX_NONE ? TOptional<EVerdi>() : TOptional<EVerdi>(static_cast<EVerdi>(MenyMelding::First + Place));
	}
}

const FMenySide* MenyMelding::FindSide(EMenyside Side) { return FindPart<FMenySide>(static_cast<int32>(Side)); }
const FMenySide* MenyMelding::FindSide(EMenyvalg Choice) { return FindPart<FMenySide>(static_cast<int32>(Choice)); }
const FMenyFane* MenyMelding::FindTab(EMenyfane Tab) { return FindPart<FMenyFane>(static_cast<int32>(Tab)); }
const FMenySide* MenyMelding::FindBeforeRun() { return TMeldt<FMenySide>::All().FindByPredicate([](const FMenySide& Page) { return Page.bBeforeRun; }); }
FName MenyMelding::GetName(EMenyvalg Choice)
{
	if (const FMenySide* Page = FindSide(Choice)) { return Page->Id; }
	switch (Choice)
	{
	case EMenyvalg::Play: return TEXT("play");
	case EMenyvalg::Characters: return TEXT("characters");
	case EMenyvalg::Settings: return TEXT("settings");
	case EMenyvalg::Updates: return TEXT("updates");
	case EMenyvalg::Quit: return TEXT("quit");
	default: return NAME_None;
	}
}

float MenyMelding::GetRowHeight(int32 Choices)
{
	// Plassen mellom tittelen og bunnlinjen i hovedmenyen.
	constexpr float Room = 736.f;
	return FMath::Clamp(FMath::FloorToFloat(Room / FMath::Max(Choices, 1)) - RowGap, 40.f, 64.f);
}

TOptional<EMenyside> MenyMelding::GetSide(FName Id) { return GetValue<FMenySide, EMenyside>(Id); }
TOptional<EMenyfane> MenyMelding::GetTab(FName Id) { return GetValue<FMenyFane, EMenyfane>(Id); }
