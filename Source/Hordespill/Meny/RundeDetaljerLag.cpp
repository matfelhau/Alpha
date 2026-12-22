#include "RundeDetaljer.h"

#include "../GameText.h"
#include "../Records/CardList.h"
#include "../Records/RecordBook.h"
#include "Figursider/SideTegning.h"
#include "KortVisning.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "RekordVisning.h"
#include "RundeTegning.h"
#include "RundeVisning.h"

using namespace MenyStil;
using RundeTegning::EAlign;
using RundeTegning::FPen;
using RundeTegning::Put;

FDetaljkort RundeDetaljer::ReadCard(const FPastRun& Run)
{
	FDetaljkort View;
	const FCardId* Id = CardList::All().FindByPredicate([&Run](const FCardId& Entry) { return CardList::GetKey(Entry) == Run.BestCard.Key; });
	if (!Id || Run.BestCard.Percent <= 0) { return View; }
	const FMenyKort Shown = Korttekst::Make(*Id);
	View.bFound = true;
	View.Icon = Shown.Icon;
	View.Name = Shown.Name;
	View.MaxLevel = Shown.MaxLevel;
	View.Level = FMath::Clamp(Run.GetLevel(Run.BestCard.Key), 0, Shown.MaxLevel);
	View.Text = Shown.LevelTexts.IsValidIndex(View.Level - 1) ? Shown.LevelTexts[View.Level - 1] : Shown.Text;
	View.Stars = Run.BestCard.Stars;
	View.Percent = Run.BestCard.Percent;
	View.Before = Run.BestCard.Before;
	if (Id->HasElement()) { View.Element = Id->Element; }
	return View;
}

TArray<FDetaljmakker> RundeDetaljer::ReadTeam(const FPastRun& Run)
{
	TArray<FDetaljmakker> View;
	if (Run.Team.Num() < 2) { return View; }
	const TArray<int32> Percents = TeamShare::GetPercents(Run.Team);
	const int32 Crown = TeamShare::GetCrown(Run.Team);
	for (int32 Index = 0; Index < Run.Team.Num(); ++Index)
	{
		const FRunMate& Mate = Run.Team[Index];
		FDetaljmakker Shown;
		Shown.Id = Mate.Character;
		Shown.Name = Rekordtekst::GetCharacter(Mate.Character);
		Shown.Element = RecordRules::GetElement(Mate.Element);
		Shown.Lines.Add(GameText::Run::OfAllDamage(Percents[Index]));
		if (Mate.Flowers > 0) { Shown.Lines.Add(GameText::Run::IntoFlowers(RundeTekst::Grouped(Mate.Flowers))); }
		if (Mate.Healed >= 1.0) { Shown.Lines.Add(GameText::Run::HealthBack(RundeTekst::Grouped(FMath::RoundToInt32(Mate.Healed)))); }
		Shown.bCrown = Index == Crown;
		// Den foerste hjelperen staar til venstre for spilleren.
		if (Index == 1) { View.Insert(MoveTemp(Shown), 0); }
		else { View.Add(MoveTemp(Shown)); }
	}
	return View;
}

void RundeDetaljer::DrawCard(const FPen& Pen, const FDetaljkort& Card)
{
	if (!Card.bFound)
	{
		Put(Pen, GameText::Run::NoBestCard, Body(21.f), Left, 340.f, EAlign::Left, Cream(0.85f));
		return;
	}
	const FVector2f Corner(Left + 10.f, 280.f);
	const FVector2f Size(400.f, 620.f);
	const FVector2f Middle = Corner + Size * 0.5f;
	const FLinearColor Color = Card.Element.IsSet() ? MenyFigurer::GetTint(Card.Element.GetValue()) : Gold();
	DrawRays(Pen.Out, Pen.Layer + 1, Pen.Geometry, Middle, 560.f, 0.11f, Gold(0.09f * Pen.Fade));

	const FPen Front = SideTegning::Above(Pen, 2);
	DrawBox(Front.Out, Front.Layer, Front.Geometry, Corner, Size, Ink(Pen.Fade));
	DrawGradient(Front.Out, Front.Layer + 1, Front.Geometry, Corner, FVector2f(Size.X, Size.Y * 0.6f), Gold(0.26f * Pen.Fade), Gold(0.f), false);
	SideTegning::DrawFrame(SideTegning::Above(Front, 2), Corner, Size, 3.f, Gold());
	const FPen Top = SideTegning::Above(Front, 2);
	DrawUpgrade(Top.Out, Top.Layer, Top.Geometry, FVector2f(Middle.X, Corner.Y + 140.f), 78.f, Card.Icon, Color.CopyWithNewOpacity(Pen.Fade));
	Put(Top, Card.Name, Heading(44.f, 20), Middle.X, Corner.Y + 272.f, EAlign::Center, Cream());
	for (int32 Star = 0; Star < Card.Stars; ++Star) { DrawStar(Top.Out, Top.Layer, Top.Geometry, FVector2f(Middle.X + 34.f * (Star - 0.5f * (Card.Stars - 1)), Corner.Y + 330.f), 14.f, Rarity(Card.Stars, Pen.Fade)); }
	SideTegning::PutLines(Top, Card.Text, Body(22.f), Middle.X, Corner.Y + 388.f, Size.X - 60.f, 32.f, EAlign::Center, Cream(0.95f));
	if (Card.Level > 0)
	{
		Put(Top, GameText::Run::CardLevel(Card.Level), Body(23.f, EWeight::SemiBold), Middle.X, Corner.Y + 516.f, EAlign::Center, Gold());
		for (int32 Step = 0; Step < Card.MaxLevel; ++Step)
		{
			const FVector2f Spot(Middle.X + 34.f * (Step - 0.5f * (Card.MaxLevel - 1)), Corner.Y + 562.f);
			if (Step < Card.Level) { DrawDiamond(Top.Out, Top.Layer, Top.Geometry, Spot, 8.f, Gold(Pen.Fade)); }
			DrawDiamondLine(Top.Out, Top.Layer + 1, Top.Geometry, Spot, 12.f, Gold((Step < Card.Level ? 0.9f : 0.4f) * Pen.Fade), 1.5f);
		}
	}

	constexpr float From = Left + 500.f;
	Put(Front, GameText::Run::CardOfTheRun, Heading(46.f, 30), From, 400.f, EAlign::Left, Gold());
	Put(Front, GameText::Percent(Card.Percent), Body(150.f, EWeight::SemiBold), From - 6.f, 540.f, EAlign::Left, Gold());
	Put(Front, GameText::Run::CameFromHere, Body(27.f, EWeight::Medium), From, 672.f, EAlign::Left, Cream());
	Put(Front, Card.Before > 0 ? GameText::Run::BestBefore(Card.Before) : FString(GameText::Run::FirstTimeBest), Body(24.f), From, 726.f, EAlign::Left, Cream(0.75f));
}

void RundeDetaljer::DrawTeam(const FPen& Pen, const TArray<FDetaljmakker>& Team)
{
	if (Team.Num() == 0)
	{
		Put(Pen, GameText::Run::NoTeam, Body(21.f), Left, 340.f, EAlign::Left, Cream(0.85f));
		return;
	}
	constexpr float Top = 312.f;
	const FVector2f Size(460.f, 500.f);
	for (int32 Index = 0; Index < Team.Num(); ++Index)
	{
		const FDetaljmakker& Mate = Team[Index];
		const float X = Pen.W * 0.5f + 540.f * (Index - 0.5f * (Team.Num() - 1));
		const FVector2f Corner(X - Size.X * 0.5f, Top);
		const FLinearColor Tint = MenyFigurer::GetTint(Mate.Element);
		SideTegning::DrawGlow(SideTegning::Above(Pen, 1), FVector2f(X, Top + 260.f), FVector2f(330.f, 330.f), Tint.CopyWithNewOpacity(Mate.bCrown ? 0.34f : 0.2f));
		if (const FSlateBrush* Picture = SideBilder::FindPortrait(Mate.Id, true))
		{
			SideTegning::DrawPicture(SideTegning::Above(Pen, 2), *Picture, Corner, Size, FVector2f(0.5f, 0.3f));
			DrawGradient(Pen.Out, Pen.Layer + 3, Pen.Geometry, Corner + FVector2f(0.f, Size.Y - 170.f), FVector2f(Size.X, 171.f), Ink(0.f), Ink(Pen.Fade), false);
		}
		else { SideTegning::DrawElementSign(SideTegning::Above(Pen, 2), MenyFigurer::GetElementName(Mate.Element), FVector2f(X, Top + 260.f), 120.f, Tint); }
		const FPen Front = SideTegning::Above(Pen, 4);
		if (Mate.bCrown)
		{
			const FVector2f Crown(X, 272.f);
			auto At = [&Crown](float Across, float Down) { return Crown + FVector2f(Across, Down); };
			RundeTegning::Stroke(Front, { At(-38.f, 26.f), At(-38.f, -14.f), At(-19.f, 4.f), At(0.f, -28.f), At(19.f, 4.f), At(38.f, -14.f), At(38.f, 26.f), At(-38.f, 26.f) }, Gold(Pen.Fade), 4.f);
		}
		Put(Front, Mate.Name, Heading(44.f, 20), X, Top + Size.Y + 34.f, EAlign::Center, Tint);
		for (int32 Line = 0; Line < Mate.Lines.Num(); ++Line) { Put(Front, Mate.Lines[Line], Body(23.f, EWeight::Medium), X, Top + Size.Y + 86.f + 34.f * Line, EAlign::Center, Cream(Line == 0 ? 1.f : 0.85f)); }
	}
}
