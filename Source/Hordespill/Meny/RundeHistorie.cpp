#include "RundeHistorie.h"

#include "../GameText.h"
#include "../Records/CardList.h"
#include "../Records/RecordBook.h"
#include "../Records/StatBook.h"
#include "KortVisning.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "Portrett.h"
#include "RekordSide.h"
#include "RekordVisning.h"
#include "RundeTegning.h"
#include "RundeVisning.h"

using namespace MenyStil;
using RundeTegning::EAlign;
using RundeTegning::Put;

FString RundeHistorie::GetDay(const FDateTime& When, const FDateTime& Now)
{
	const int32 Ago = FMath::RoundToInt32((Now.GetDate() - When.GetDate()).GetTotalDays());
	if (Ago == 0) { return GameText::Run::Today; }
	return Ago == 1 ? FString(GameText::Run::Yesterday) : Rekordtekst::Date(When, Now.GetYear());
}

TArray<FHistorierad> RundeHistorie::Read(const FStatBook& Book, const FDateTime& Now)
{
	TArray<FHistorierad> Rows;
	for (int32 Index = Book.Past.Num() - 1; Index >= 0; --Index)
	{
		const FPastRun& Run = Book.Past[Index];
		FHistorierad& Row = Rows.AddDefaulted_GetRef();
		Row.Index = Index;
		Row.Character = Run.Character;
		Row.Element = RecordRules::GetElement(Run.Element);
		Row.Time = RundeTekst::Countdown(FMath::FloorToInt32(Run.Seconds));
		Row.Name = RunRank::GetName(Run);
		Row.Kills = GameText::Run::KillsIn(RundeTekst::Grouped(Run.Kills));
		Row.Day = GetDay(Run.When, Now);
		Row.Rank = RunRank::Get(Run).Total;
		TArray<TPair<int32, FHistoriekort>> Cards;
		for (const FCardId& Id : CardList::All())
		{
			const FName Key = CardList::GetKey(Id);
			// Mend er brukt opp med en gang, og sier ikke noe om builden.
			if (Id.Card == EHordeUpgrade::Mend || !Run.Cards.ContainsByPredicate([Key](const FPastCard& Card) { return Card.Key == Key; })) { continue; }
			const int32 Level = Run.GetLevel(Key);
			const bool bOnce = Id.Type != ECardType::Level;
			if (!bOnce && Level <= 0) { continue; }
			// Fusion og element nummer to foerst, saa de aldri faller utenfor.
			Cards.Emplace(bOnce ? UpgradeRules::MaxLevel + 1 : Level, FHistoriekort{ Korttekst::Make(Id).Icon, Id.HasElement(), Id.Type == ECardType::Level && Level >= UpgradeRules::MaxLevel, Id.Element });
		}
		Cards.StableSort([](const TPair<int32, FHistoriekort>& One, const TPair<int32, FHistoriekort>& Other) { return One.Key > Other.Key; });
		for (int32 Card = 0; Card < FMath::Min(Cards.Num(), MaxCards); ++Card) { Row.Cards.Add(Cards[Card].Value); }
	}
	return Rows;
}

void RundeHistorie::Draw(const RundeTegning::FPen& Pen, const TArray<FHistorierad>& Rows, int32 Marked)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.88f * Pen.Fade));
	Put(Pen, GameText::Run::History, Heading(48.f, 40), Left, 102.f, EAlign::Left, Cream());
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 7.f, 156.f), 7.f, Gold(Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 22.f, 155.f), FVector2f(RowWidth - 22.f, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
	if (Rows.Num() == 0) { Put(Pen, GameText::Run::NoHistory, Body(21.f), Left, 260.f, EAlign::Left, Cream(0.85f)); }

	const int32 First = RekordSide::GetFirstRow(Marked, Rows.Num());
	for (int32 Place = First; Place < FMath::Min(First + RekordSide::NumRows, Rows.Num()); ++Place)
	{
		const FHistorierad& Row = Rows[Place];
		const float Y = Top + (RowHeight + RowGap) * (Place - First);
		const float Middle = Y + RowHeight * 0.5f;
		const bool bMarked = Place == Marked;
		const float Line = bMarked ? 2.5f : 1.5f;
		const FLinearColor Border = Gold((bMarked ? 1.f : 0.35f) * Pen.Fade);
		const FLinearColor Tint = MenyFigurer::GetTint(Row.Element);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Left, Y), FVector2f(RowWidth, RowHeight), Ink(0.7f * Pen.Fade));
		if (bMarked) { DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left, Y), FVector2f(RowWidth, RowHeight * 0.8f), Gold(0.24f * Pen.Fade), Gold(0.f), false); }
		for (const float Edge : { Y, Y + RowHeight - Line }) { DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Edge), FVector2f(RowWidth, Line), Border); }
		for (const float Edge : { Left, Left + RowWidth - Line }) { DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Edge, Y), FVector2f(Line, RowHeight), Border); }

		const FVector2f Face(Left + 80.f, Middle);
		if (Portrett::Draw(Pen.Out, Pen.Layer + 2, Pen.Geometry, Row.Character, Face, 58.f, 1.f, Pen.Fade)) { DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Face, 58.f, Tint.CopyWithNewOpacity(Pen.Fade), 2.f); }
		else { DrawElement(Pen.Out, Pen.Layer + 2, Pen.Geometry, Face, 50.f, MenyFigurer::GetElementName(Row.Element), Tint.CopyWithNewOpacity(Pen.Fade)); }
		Put(Pen, Row.Time, Heading(46.f, 0), Left + 176.f, Middle, EAlign::Left, bMarked ? Gold() : Cream());
		Put(Pen, RunRank::GetLetter(Row.Rank), Heading(38.f, 0), Left + 420.f, Middle, EAlign::Center, Gold());
		Put(Pen, Row.Name, Body(22.f, EWeight::Medium), Left + 500.f, Middle - 18.f, EAlign::Left, Cream());
		Put(Pen, Row.Kills, Body(17.f), Left + 501.f, Middle + 20.f, EAlign::Left, Cream(0.75f));
		for (int32 Index = 0; Index < Row.Cards.Num(); ++Index)
		{
			const FHistoriekort& Card = Row.Cards[Index];
			const FLinearColor Color = Card.bElement && !Card.bMaxed ? MenyFigurer::GetTint(Card.Element) : Gold();
			DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 850.f + 82.f * Index, Middle), 36.f, Card.Icon, Color.CopyWithNewOpacity(Pen.Fade), Card.bMaxed ? 1.f : 0.f);
		}
		Put(Pen, Row.Day, Body(19.f), Left + RowWidth - 36.f, Middle, EAlign::Right, Cream(0.8f));
	}
}
