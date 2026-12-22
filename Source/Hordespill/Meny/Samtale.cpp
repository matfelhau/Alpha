#include "Samtale.h"

#include "../HordeRoster.h"
#include "Figursider/SFigurside.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "MenyStil.h"

namespace
{
	/** Samtalen som er oppe. Holdes her, saa den fortsetter der den var naar menyen bygger siden paa nytt. */
	TSharedPtr<FSamtaleside> Current;
	bool bAtHome = false;

	bool IsShowing(const AMenyActor& Menu)
	{
		const FMenySide* Side = MenyMelding::FindSide(Menu.GetFlow().GetSide());
		return Side && Side->Id == Samtale::Page;
	}

	TSharedRef<SWidget> BuildTalk(AMenyActor& Menu)
	{
		if (!Current) { Current = MakeShared<FSamtaleside>(TArray<FReplikk>(), nullptr, nullptr); }
		// Midt i en runde og paa resultatet staar ikke figurene foran kameraet.
		Current->SetPortraits(!Menu.IsBeforeRun());
		return SNew(SFigurside, Current.ToSharedRef());
	}

	/** Tett paa den som snakker, til venstre for teksten. */
	FMenyUtsnitt ViewTalk(AMenyActor&)
	{
		FMenyUtsnitt View;
		View.Shot = FVector(400.0, -0.45, 118.0);
		View.Subject = Samtale::GetSpeaker();
		return View;
	}
}

bool Samtale::Open(AMenyActor& Menu, const TArray<FReplikk>& Lines, const FAnswers& Answers)
{
	if (Lines.Num() == 0 || IsShowing(Menu)) { return false; }
	const TWeakObjectPtr<AMenyActor> Owner(&Menu);
	const TSharedPtr<FSamtaleside> Before = Current;
	const bool bBeforeAtHome = bAtHome;
	bAtHome = Answers.bHaven;
	Current = MakeShared<FSamtaleside>(Lines, Answers.OnReply, [Owner, Done = Answers.OnDone](bool bSkipped)
	{
		if (Owner.IsValid() && IsShowing(*Owner)) { Owner->Back(); }
		if (Done) { Done(bSkipped); }
	});
	Menu.OpenPage(Page);
	if (IsShowing(Menu)) { return true; }
	Current = Before;
	bAtHome = bBeforeAtHome;
	return false;
}

FSidefigur Samtale::ReadFigure(AMenyActor& Menu, FName Id)
{
	FSidefigur Out;
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	const int32 Index = Figures.IndexOfByPredicate([Id](const FMenyFigur& Each) { return Each.Id == Id; });
	if (Index == INDEX_NONE) { return Out; }
	Out.Id = Id;
	Out.Name = Figures[Index].Name;
	Out.bOwned = Figures[Index].bPlayable;
	Out.Tint = MenyStil::Gold();
	if (!Figures[Index].bUndecided)
	{
		const EHordeElement Element = MenyFigurer::GetElement(UHordeSelection::Get(&Menu), Index);
		Out.Element = MenyFigurer::GetElementName(Element);
		Out.Tint = MenyFigurer::GetTint(Element);
	}
	return Out;
}

FName Samtale::GetSpeaker() { return Current ? Current->GetSpeaker() : FName(); }
bool Samtale::IsInHaven() { return bAtHome; }

static const TMeldt<FMenySide> MeldtSamtale(FMenySide{ .Id = Samtale::Page, .Build = &BuildTalk, .View = &ViewTalk });
