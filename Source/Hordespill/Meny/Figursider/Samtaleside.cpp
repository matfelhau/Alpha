#include "Samtaleside.h"

#include "SideTegning.h"

using namespace MenyStil;
using namespace SideTegning;
using RundeTegning::Put;

namespace SamtalePriv
{
	constexpr float Left = 940.f;
	constexpr float Width = 880.f;
	constexpr float NameY = 572.f;
	constexpr float BoxTop = 612.f;
	constexpr float BoxHeight = 158.f;
	const FVector2f Button(Width, 76.f);
	FVector2f GetButton(int32 Index) { return FVector2f(Left, 794.f + 90.f * Index); }

	const TCHAR* const Enter = TEXT("Enter");
	const TCHAR* const Continue = TEXT("Continue");

	enum EAction { ActionReply, ActionContinue };
}

FSamtaleside::FSamtaleside(const TArray<FReplikk>& InLines, TFunction<void(int32, int32)> InReply, TFunction<void(bool)> InDone)
	: Lines(InLines), OnReply(MoveTemp(InReply)), OnDone(MoveTemp(InDone))
{
	if (Lines.Num() > MaxLines) { Lines.SetNum(MaxLines); }
	for (FReplikk& Line : Lines) { if (Line.Replies.Num() > MaxReplies) { Line.Replies.SetNum(MaxReplies); } }
}

FString FSamtaleside::GetText() const
{
	if (!Lines.IsValidIndex(Current)) { return FString(); }
	const FReplikk& Line = Lines[Current];
	return Line.Answers.IsValidIndex(Chosen) ? Line.Answers[Chosen] : Line.Text;
}

void FSamtaleside::DrawBehind(const FPen& Pen) const
{
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Pen.H * 0.45f), FVector2f(Pen.W, Pen.H * 0.55f), Ink(0.f), Ink(0.96f * Pen.Fade), false);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Pen.W * 0.45f, 0.f), FVector2f(Pen.W * 0.55f, Pen.H), Ink(0.f), Ink(0.5f * Pen.Fade), true);
}

void FSamtaleside::Draw(const FPen& Pen) const
{
	using namespace SamtalePriv;
	if (!Lines.IsValidIndex(Current)) { return; }
	const FReplikk& Line = Lines[Current];
	const FLinearColor Tint = Line.Figure.Element.IsEmpty() ? Gold() : Line.Figure.Tint;
	if (bPortraits)
	{
		const FSlateBrush* Portrait = SideBilder::FindCutout(Line.Figure.Id);
		if (!Portrait) { Portrait = SideBilder::FindPortrait(Line.Figure.Id, true); }
		if (Portrait) { DrawWhole(Pen, *Portrait, FVector2f(500.f, 560.f), FVector2f(760.f, 900.f)); }
	}
	Put(Pen, Line.Figure.GetShortName(), Heading(40.f, 20), Left + 4.f, NameY, EAlign::Left, Tint);
	DrawPanel(Pen, FVector2f(Left, BoxTop), FVector2f(Width, BoxHeight), 0.f, Tint);
	PutLines(Above(Pen, 3), GetText(), Body(25.f), Left + 38.f, BoxTop + 52.f, Width - 76.f, 44.f, EAlign::Left, Cream());
	if (IsAsking())
	{
		for (int32 Index = 0; Index < Line.Replies.Num(); ++Index)
		{
			const FVector2f Corner = GetButton(Index);
			if (Index == Marked) { DrawButton(Pen, Line.Replies[Index], Corner, Button, 24.f, true); continue; }
			DrawPanel(Pen, Corner, Button, IsHovered(ActionReply, Index) ? 0.4f : 0.f, Gold());
			Put(Above(Pen, 3), Line.Replies[Index], Heading(24.f, 60), Corner.X + Button.X * 0.5f, Corner.Y + Button.Y * 0.5f, EAlign::Center, Cream(0.9f));
		}
		DrawKeys(Pen, { TEXT("W / S"), TEXT("Choose"), Enter, TEXT("Reply"), TEXT("Esc"), TEXT("Skip") });
		return;
	}
	if (!Line.Note.IsEmpty()) { Put(Pen, Line.Note, Body(18.f), Left + 4.f, GetButton(0).Y + 24.f, EAlign::Left, Cream(0.75f)); }
	DrawButton(Pen, Continue, GetButton(1), Button, 24.f, true);
	if (IsLast()) { DrawKeys(Pen, { Enter, Continue }); }
	else { DrawKeys(Pen, { Enter, Continue, TEXT("Esc"), TEXT("Skip") }); }
}

TArray<FSidefelt> FSamtaleside::GetFields() const
{
	using namespace SamtalePriv;
	TArray<FSidefelt> Fields;
	if (!IsAsking()) { Fields.Add({ GetButton(1), Button, ActionContinue, 0 }); return Fields; }
	for (int32 Index = 0; Index < Lines[Current].Replies.Num(); ++Index) { Fields.Add({ GetButton(Index), Button, ActionReply, Index }); }
	return Fields;
}

void FSamtaleside::Press(const FSidefelt& Field)
{
	if (Field.Action == SamtalePriv::ActionReply) { Marked = Field.Index; }
	Key(ESidetast::Confirm);
}

bool FSamtaleside::Key(ESidetast Pressed)
{
	if (Pressed == ESidetast::Up || Pressed == ESidetast::Down)
	{
		const int32 Num = IsAsking() ? Lines[Current].Replies.Num() : 1;
		Marked = (Marked + (Pressed == ESidetast::Up ? Num - 1 : 1)) % Num;
		return true;
	}
	if (Pressed == ESidetast::Back)
	{
		// Er alt lest, er ingenting hoppet over.
		Finish(!IsLast() || IsAsking());
		return true;
	}
	if (Pressed != ESidetast::Confirm) { return false; }
	if (!IsAsking()) { Advance(); return true; }
	Chosen = Marked;
	const bool bAnswer = Lines[Current].Answers.IsValidIndex(Chosen) && !Lines[Current].Answers[Chosen].IsEmpty();
	if (OnReply) { OnReply(Current, Chosen); }
	if (!bAnswer) { Advance(); }
	return true;
}

void FSamtaleside::Advance()
{
	if (IsLast()) { Finish(false); return; }
	++Current;
	Marked = 0;
	Chosen = INDEX_NONE;
}

void FSamtaleside::Finish(bool bSkipped)
{
	if (bDone) { return; }
	bDone = true;
	// Den som svarer kan lukke siden, og da er denne borte.
	const TFunction<void(bool)> Done = MoveTemp(OnDone);
	if (Done) { Done(bSkipped); }
}
