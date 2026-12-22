#include "Historieside.h"

#include "BondSim.h"
#include "FigurHistorie.h"
#include "SideTegning.h"
#include "SideTekst.h"

using namespace MenyStil;
using namespace SideTegning;

namespace
{
	constexpr float Left = 100.f;
	constexpr float PictureLeft = 1080.f;
	FVector2f GetMark(int32 Index) { return FVector2f(144.f + 104.f * Index, 600.f); }
}

FHistorieside::FHistorieside(const FSidefigur& InFigure, int32 InRuns) : Figure(InFigure), Runs(InRuns)
{
	// Det nyeste som er aapnet.
	while (Chapter + 1 < BondRules::NumChapters && BondRules::IsOpen(EBondGift::Chapter, Chapter + 1, Runs)) { ++Chapter; }
}

void FHistorieside::DrawBehind(const RundeTegning::FPen& Pen) const
{
	FFigurside::DrawBehind(Pen);
	const FSlateBrush* Portrait = SideBilder::FindPortrait(Figure.Id, true);
	if (!Portrait) { return; }
	// Helt ut i kanten av vinduet, ogsaa naar det er bredere enn siden.
	const float From = Pen.W * 0.5f + PictureLeft - 960.f;
	DrawPicture(Above(Pen, 3), *Portrait, FVector2f(From, 0.f), FVector2f(Pen.W - From, Pen.H), FVector2f(0.5f, 0.45f));
	DrawGradient(Pen.Out, Pen.Layer + 4, Pen.Geometry, FVector2f(From - 1.f, 0.f), FVector2f(300.f, Pen.H), Ink(Pen.Fade), Ink(0.f), true);
	DrawGradient(Pen.Out, Pen.Layer + 4, Pen.Geometry, FVector2f(From - 260.f, 0.f), FVector2f(260.f, Pen.H), Ink(0.f), Ink(Pen.Fade), true);
}

void FHistorieside::Draw(const RundeTegning::FPen& Pen) const
{
	using RundeTegning::Put;
	const FLinearColor Tint = Figure.Element.IsEmpty() ? Gold() : Figure.Tint;
	DrawTitle(Pen, Figure.Name, Tint);
	const FFigurHistorie* Story = FigurHistorie::Find(Figure.Id);
	if (!SideBilder::FindPortrait(Figure.Id, true)) { DrawElementSign(Pen, Figure.Element, FVector2f(1440.f, 520.f), 240.f, Tint, true); }
	DrawKeys(Pen, { TEXT("A / D"), SideTekst::KeyChapter, TEXT("Esc"), SideTekst::Back });
	if (!Story)
	{
		Put(Pen, SideTekst::NoStory, Body(21.f), Left, 240.f, EAlign::Left, Cream(0.8f));
		return;
	}
	const FString Quote = FString(TEXT("\u201C")) + Story->Quote + TEXT("\u201D");
	PutLines(Pen, Quote, Heading(31.f, 10), Left, 232.f, 860.f, 52.f, EAlign::Left, Tint);
	Put(Pen, SideTekst::Likes, Body(16.5f, EWeight::SemiBold), Left, 356.f, EAlign::Left, Gold());
	Put(Pen, Story->Likes, Body(20.f), Left, 394.f, EAlign::Left, Cream());
	Put(Pen, SideTekst::Dislikes, Body(16.5f, EWeight::SemiBold), Left, 454.f, EAlign::Left, Gold());
	Put(Pen, Story->Dislikes, Body(20.f), Left, 492.f, EAlign::Left, Cream());

	for (int32 Index = 0; Index < BondRules::NumChapters; ++Index)
	{
		const bool bOpen = BondRules::IsOpen(EBondGift::Chapter, Index, Runs);
		const bool bHere = Index == Chapter;
		const FVector2f Mark = GetMark(Index);
		if (Index > 0) { DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Mark.X - 104.f + 40.f, Mark.Y - 1.f), FVector2f(24.f, 2.f), Gold(0.4f * Pen.Fade)); }
		DrawSign(Pen, bOpen ? FName() : FName(TEXT("Lock")), Mark, bHere ? 44.f : 36.f, bHere || IsHovered(0, Index) ? Gold() : Gold(0.55f), bHere);
		if (bOpen) { Put(Pen, FString::FromInt(Index + 1), Heading(22.5f), Mark.X, Mark.Y, EAlign::Center, bHere ? Gold() : Cream(0.8f)); }
	}
	const FVector2f Place(Left, 676.f);
	DrawPanel(Pen, Place, FVector2f(860.f, 270.f), 0.f, Tint);
	Put(Pen, SideTekst::Chapter(Chapter + 1), Heading(27.f, 20), Place.X + 32.f, Place.Y + 44.f, EAlign::Left, Cream());
	if (BondRules::IsOpen(EBondGift::Chapter, Chapter, Runs))
	{
		PutLines(Pen, Story->Chapters[Chapter], Body(18.75f), Place.X + 32.f, Place.Y + 98.f, 796.f, 37.f, EAlign::Left, Cream(0.92f));
		return;
	}
	const int32 Missing = BondRules::GetRunsLeft(Runs, BondRules::GetLevelFor(EBondGift::Chapter, Chapter));
	DrawSign(Pen, TEXT("Lock"), FVector2f(Place.X + 82.f, Place.Y + 146.f), 44.f, Gold(0.8f));
	Put(Pen, SideTekst::RunsLeft(Missing, Figure.GetShortName()), Body(20.f), Place.X + 148.f, Place.Y + 146.f, EAlign::Left, Cream(0.85f));
}

TArray<FSidefelt> FHistorieside::GetFields() const
{
	TArray<FSidefelt> Fields;
	for (int32 Index = 0; FigurHistorie::Find(Figure.Id) && Index < BondRules::NumChapters; ++Index)
	{
		Fields.Add({ GetMark(Index) - FVector2f(44.f, 44.f), FVector2f(88.f, 88.f), 0, Index });
	}
	return Fields;
}

bool FHistorieside::Key(ESidetast Pressed)
{
	const int32 Step = Pressed == ESidetast::Left || Pressed == ESidetast::Previous ? -1 : Pressed == ESidetast::Right || Pressed == ESidetast::Next ? 1 : 0;
	if (Step == 0) { return false; }
	Chapter = FMath::Clamp(Chapter + Step, 0, BondRules::NumChapters - 1);
	return true;
}
