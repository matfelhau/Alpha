#include "HavenSides.h"

#include "../Goals/GoalDrawing.h"
#include "../Goals/GoalText.h"
#include "../Meny/Figursider/Historieside.h"
#include "../Meny/Figursider/SideTegning.h"
#include "../Meny/RundeVisning.h"
#include "HavenHub.h"
#include "HavenTalk.h"
#include "HavenText.h"

using namespace MenyStil;
using namespace SideTegning;
using RundeTegning::Put;

namespace
{
	/** Kortene midt paa siden, ved siden av hverandre. */
	float GetCardLeft(int32 Index, int32 Num, float Width, float Gap) { return 960.f - 0.5f * (Num * Width + (Num - 1) * Gap) + Index * (Width + Gap); }

	/** false naar tasten ikke flytter valget. */
	bool MoveMark(ESidetast Pressed, int32 Num, int32& Marked)
	{
		const int32 Step = Pressed == ESidetast::Left ? -1 : Pressed == ESidetast::Right ? 1 : 0;
		if (Step == 0) { return false; }
		if (Num > 0) { Marked = (Marked + Step + Num) % Num; }
		return true;
	}

	FLinearColor GetTint(const FSidefigur& Figure) { return Figure.Element.IsEmpty() ? Gold() : Figure.Tint; }
}

// --- Choose a Place ---

namespace HavenBuildPriv
{
	const FVector2f Card(520.f, 560.f);
	constexpr float Top = 236.f;
	constexpr float Gap = 44.f;
	const FVector2f Button(340.f, 78.f);
	const FVector2f ButtonPlace(960.f - 170.f, 856.f);
}

FHavenBuild::FHavenBuild(int32 InRuns, const FHavenBook& InBook, EHavenPlace Wanted, TFunction<bool(EHavenPlace)> InBuild, TFunction<void()> InDone)
	: Runs(InRuns), Book(InBook), OnBuild(MoveTemp(InBuild)), OnDone(MoveTemp(InDone))
{
	Marked = FMath::Max(0, HavenRules::GetChoices().Find(Wanted));
	for (int32 Tries = 0; Tries < HavenRules::GetChoices().Num() && IsBuilt(Marked); ++Tries) { Marked = (Marked + 1) % HavenRules::GetChoices().Num(); }
}

bool FHavenBuild::IsBuilt(int32 Index) const { return HavenRules::IsOpen(HavenRules::GetChoices()[Index], Runs, Book); }

void FHavenBuild::Draw(const FPen& Pen) const
{
	using namespace HavenBuildPriv;
	const TConstArrayView<EHavenPlace> Choices = HavenRules::GetChoices();
	int32 NumBuilt = 0;
	for (int32 Index = 0; Index < Choices.Num(); ++Index) { NumBuilt += IsBuilt(Index) ? 1 : 0; }
	Put(Pen, NumBuilt == 0 ? HavenText::BuildFirst : HavenText::BuildNext, Heading(56.f, 30), 960.f, 142.f, EAlign::Center, Cream());
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		const FVector2f Corner(GetCardLeft(Index, Choices.Num(), Card.X, Gap), Top);
		const bool bBuilt = IsBuilt(Index);
		const bool bMarked = Index == Marked && !bBuilt;
		const float Middle = Corner.X + Card.X * 0.5f;
		const float Strong = bBuilt ? 0.5f : 1.f;
		DrawPanel(Pen, Corner, Card, bMarked ? 1.f : IsHovered(0, Index) && !bBuilt ? 0.45f : 0.f, Gold());
		if (bMarked) { DrawGlow(Above(Pen, 3), FVector2f(Middle, Corner.Y + 200.f), FVector2f(230.f, 190.f), Gold(0.5f)); }
		HavenTegning::DrawPlaceSign(Above(Pen, 4), Choices[Index], FVector2f(Middle, Corner.Y + 200.f), bMarked ? 122.f : 112.f, Gold(Strong), bMarked);
		Put(Above(Pen, 4), HavenText::GetName(Choices[Index]), Heading(42.f, 20), Middle, Corner.Y + 390.f, EAlign::Center, Cream(Strong));
		PutLines(Above(Pen, 4), HavenText::GetDetail(Choices[Index]), Body(20.f), Middle, Corner.Y + 450.f, Card.X - 80.f, 32.f, EAlign::Center, Cream(0.85f * Strong));
		if (bBuilt) { Put(Above(Pen, 4), HavenText::Built, Body(18.f, EWeight::SemiBold), Middle, Corner.Y + 512.f, EAlign::Center, Gold()); }
	}
	DrawButton(Pen, HavenText::Build, ButtonPlace, Button, 28.f, true);
	DrawKeys(Pen, { HavenText::KeysSide, HavenText::Choose, HavenText::KeyEnter, HavenText::Build, HavenText::KeyEscape, HavenText::Back });
}

TArray<FSidefelt> FHavenBuild::GetFields() const
{
	using namespace HavenBuildPriv;
	TArray<FSidefelt> Fields;
	const int32 Num = HavenRules::GetChoices().Num();
	for (int32 Index = 0; Index < Num; ++Index) { Fields.Add({ FVector2f(GetCardLeft(Index, Num, Card.X, Gap), Top), Card, 0, Index }); }
	Fields.Add({ ButtonPlace, Button, 1, 0 });
	return Fields;
}

void FHavenBuild::Press(const FSidefelt& Field)
{
	// Et trykk paa kortet viser det, og knappen bygger, saa ingen bygger feil sted.
	if (Field.Action == 1) { BuildMarked(); }
	else if (!IsBuilt(Field.Index)) { Marked = Field.Index; }
}

void FHavenBuild::BuildMarked()
{
	if (!IsBuilt(Marked) && OnBuild && OnBuild(HavenRules::GetChoices()[Marked]) && OnDone) { OnDone(); }
}

bool FHavenBuild::Key(ESidetast Pressed)
{
	if (Pressed == ESidetast::Confirm) { BuildMarked(); return true; }
	const int32 Num = HavenRules::GetChoices().Num();
	const int32 Before = Marked;
	do { if (!MoveMark(Pressed, Num, Marked)) { return false; } } while (IsBuilt(Marked) && Marked != Before);
	return true;
}

// --- Talk ---

namespace HavenTalkPriv
{
	constexpr float Left = 940.f;
	constexpr float Width = 880.f;
	constexpr float NameY = 572.f;
	constexpr float BoxTop = 612.f;
	constexpr float BoxHeight = 158.f;
	const FVector2f Reply(Width, 76.f);
	FVector2f GetReply(int32 Index) { return FVector2f(Left, 794.f + 90.f * Index); }
}

FHavenTalkside::FHavenTalkside(const FSidefigur& InFigure, const FHavenTalk* InTalk, const FString& InDoing, TFunction<void(int32)> InReply, TFunction<void()> InDone)
	: Figure(InFigure), Talk(InTalk), Doing(InDoing), OnReply(MoveTemp(InReply)), OnDone(MoveTemp(InDone))
{
}

void FHavenTalkside::DrawBehind(const FPen& Pen) const
{
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Pen.H * 0.45f), FVector2f(Pen.W, Pen.H * 0.55f), Ink(0.f), Ink(0.96f * Pen.Fade), false);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Pen.W * 0.45f, 0.f), FVector2f(Pen.W * 0.55f, Pen.H), Ink(0.f), Ink(0.5f * Pen.Fade), true);
}

void FHavenTalkside::Draw(const FPen& Pen) const
{
	using namespace HavenTalkPriv;
	const FLinearColor Tint = GetTint(Figure);
	Put(Pen, Figure.GetShortName(), Heading(40.f, 20), Left + 4.f, NameY, EAlign::Left, Tint);
	DrawPanel(Pen, FVector2f(Left, BoxTop), FVector2f(Width, BoxHeight), 0.f, Tint);
	const FString Line = !Talk ? Doing : IsAsking() ? FString(Talk->Line) : FString(Talk->Answers[Chosen]);
	PutLines(Above(Pen, 3), Line, Body(25.f), Left + 38.f, BoxTop + 52.f, Width - 76.f, 44.f, EAlign::Left, Cream());
	if (IsAsking())
	{
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const bool bMarked = Index == Marked;
			const FVector2f Corner = GetReply(Index);
			if (bMarked) { DrawButton(Pen, Talk->Replies[Index], Corner, Reply, 24.f, true); continue; }
			DrawPanel(Pen, Corner, Reply, IsHovered(0, Index) ? 0.4f : 0.f, Gold());
			Put(Above(Pen, 3), Talk->Replies[Index], Heading(24.f, 60), Corner.X + Reply.X * 0.5f, Corner.Y + Reply.Y * 0.5f, EAlign::Center, Cream(0.9f));
		}
		DrawKeys(Pen, { HavenText::KeysMove, HavenText::Choose, HavenText::KeyEnter, HavenText::Reply, HavenText::KeyEscape, HavenText::Back });
		return;
	}
	if (!Talk) { Put(Pen, HavenText::NothingNew, Body(18.f), Left + 4.f, GetReply(0).Y + 24.f, EAlign::Left, Cream(0.75f)); }
	DrawButton(Pen, HavenText::Continue, GetReply(1), Reply, 24.f, true);
	DrawKeys(Pen, { HavenText::KeyEnter, HavenText::Continue, HavenText::KeyEscape, HavenText::Back });
}

TArray<FSidefelt> FHavenTalkside::GetFields() const
{
	using namespace HavenTalkPriv;
	if (!IsAsking()) { return { { GetReply(1), Reply, 1, 0 } }; }
	return { { GetReply(0), Reply, 0, 0 }, { GetReply(1), Reply, 0, 1 } };
}

void FHavenTalkside::Press(const FSidefelt& Field)
{
	if (Field.Action == 0) { Marked = Field.Index; }
	Key(ESidetast::Confirm);
}

bool FHavenTalkside::Key(ESidetast Pressed)
{
	if (Pressed == ESidetast::Up || Pressed == ESidetast::Down)
	{
		Marked = 1 - Marked;
		return true;
	}
	if (Pressed != ESidetast::Confirm) { return false; }
	if (!IsAsking())
	{
		if (OnDone) { OnDone(); }
		return true;
	}
	Chosen = Marked;
	if (OnReply) { OnReply(Chosen); }
	return true;
}

// --- Trophy Hall ---

void FHavenTrophies::Draw(const FPen& Pen) const
{
	const FVector2f Card(540.f, 740.f);
	DrawTitle(Pen, HavenText::GetName(EHavenPlace::Trophies), Gold());
	for (int32 Index = 0; Index < Trophies.Num(); ++Index)
	{
		const FHavenTrophy& Each = Trophies[Index];
		const FVector2f Corner(GetCardLeft(Index, Trophies.Num(), Card.X, 40.f), 216.f);
		const FVector2f Middle(Corner.X + Card.X * 0.5f, Corner.Y + 270.f);
		const bool bBeaten = Each.Wins > 0;
		DrawPanel(Pen, Corner, Card, bBeaten ? 0.6f : 0.f, bBeaten ? Gold() : Gold(0.6f));
		if (bBeaten) { DrawGlow(Above(Pen, 3), Middle, FVector2f(250.f, 240.f), Gold(0.55f)); }
		// Sokkelen staar der ogsaa naar den er tom.
		DrawEllipse(Above(Pen, 4), FVector2f(Middle.X, Corner.Y + 484.f), FVector2f(170.f, 26.f), Gold(bBeaten ? 0.9f : 0.3f), 2.5f);
		if (!Each.bMet) { Put(Above(Pen, 5), TEXT("?"), Heading(150.f), Middle.X, Middle.Y, EAlign::Center, Cream(0.35f)); }
		else if (Each.Picture) { DrawWhole(Above(Pen, 5), *Each.Picture, Middle, FVector2f(420.f, 400.f), bBeaten ? 1.f : 0.f, bBeaten ? 1.f : 0.75f); }
		else { DrawMark(Above(Pen, 5), Each.Icon, Middle, 120.f, Gold(bBeaten ? 1.f : 0.35f), 6.f); }
		Put(Above(Pen, 5), Each.bMet ? *Each.Name : HavenText::Unknown, Heading(36.f, 20), Middle.X, Corner.Y + 560.f, EAlign::Center, Cream(Each.bMet ? 1.f : 0.5f));
		Put(Above(Pen, 5), !Each.bMet ? FString(HavenText::NotMet) : bBeaten ? HavenText::GetBeaten(Each.Wins) : FString(HavenText::NotBeaten), Body(20.f), Middle.X, Corner.Y + 610.f, EAlign::Center, Cream(Each.bMet ? 0.85f : 0.5f));
		if (Each.Best <= 0.f) { continue; }
		Put(Above(Pen, 5), RundeTekst::Countdown(FMath::RoundToInt32(Each.Best)), Body(37.f, EWeight::SemiBold), Middle.X, Corner.Y + 664.f, EAlign::Center, Gold());
		Put(Above(Pen, 5), HavenText::BestTime, Body(15.f), Middle.X, Corner.Y + 702.f, EAlign::Center, Cream(0.6f));
	}
	DrawKeys(Pen, { HavenText::KeyEscape, HavenText::Back });
}

// --- Notice Board ---

namespace HavenBoardPriv
{
	const FVector2f Note(470.f, 720.f);
	constexpr float Gap = 58.f;
	/** Den moerke stripen nederst paa lappen, med beloenningen og knappen. */
	constexpr float Foot = 112.f;
	const FVector2f Button(188.f, 62.f);
	const FLinearColor Paper(FColor(243, 231, 203));
	const FLinearColor Wood(FColor(52, 34, 26));
	const FLinearColor Rim(FColor(106, 72, 48));
	const FLinearColor Needle(FColor(238, 104, 90));
	const FLinearColor Writing(FColor(43, 33, 38));
	const FLinearColor Faint(FColor(122, 78, 44));
}

FHavenBoardside::FHavenBoardside(TFunction<TArray<FNote>()> InRead, TFunction<void(const FHavenNote&)> InAct, const TSharedPtr<FSlateBrush>& InStarlight)
	: Read(MoveTemp(InRead)), OnAct(MoveTemp(InAct)), Starlight(InStarlight)
{
	Notes = Read();
}

FVector2f FHavenBoardside::GetCorner(int32 Index) const
{
	using namespace HavenBoardPriv;
	// Hengt opp litt ulikt, som for haand.
	return FVector2f(GetCardLeft(Index, Notes.Num(), Note.X, Gap), 200.f + (Index % 2 == 0 ? 0.f : 18.f));
}

void FHavenBoardside::Draw(const FPen& Pen) const
{
	using namespace HavenBoardPriv;
	Put(Pen, HavenText::GetName(EHavenPlace::Board), Heading(45.f, 30), 960.f, 72.f, EAlign::Center, Cream());
	const FVector2f Place(110.f, 122.f);
	const FVector2f Size(1700.f, 860.f);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place, Size, Rim.CopyWithNewOpacity(Pen.Fade));
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place + FVector2f(18.f, 18.f), Size - FVector2f(36.f, 36.f), Wood.CopyWithNewOpacity(Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, Place + FVector2f(18.f, 18.f), FVector2f(Size.X - 36.f, 70.f), Ink(0.55f * Pen.Fade), Ink(0.f), false);
	if (Notes.Num() == 0) { Put(Above(Pen, 3), HavenText::NoWishes, Heading(34.f, 20), 960.f, 540.f, EAlign::Center, Cream(0.75f)); }
	for (int32 Index = 0; Index < Notes.Num(); ++Index) { DrawNote(Above(Pen, 3), Index); }
	DrawKeys(Pen, { HavenText::KeysSide, HavenText::Choose, HavenText::KeyEnter, Notes.IsValidIndex(Marked) ? GetLabel(Marked) : HavenText::Choose, HavenText::KeyEscape, HavenText::Back });
}

const TCHAR* FHavenBoardside::GetLabel(int32 Index) const
{
	const FHavenNote& Note = Notes[Index].Note;
	if (Note.Status.State == EGoalState::Ready) { return HavenText::Claim; }
	return !Note.bAccepted ? HavenText::Accept : Note.Status.bPinned ? HavenText::Unpin : HavenText::Pin;
}

void FHavenBoardside::DrawNote(const FPen& Pen, int32 Index) const
{
	using namespace HavenBoardPriv;
	const FNote& Each = Notes[Index];
	const FGoalStatus& Status = Each.Note.Status;
	const bool bMarked = Index == Marked;
	const bool bReady = Status.State == EGoalState::Ready;
	const FVector2f Corner = GetCorner(Index);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Corner + FVector2f(10.f, 14.f), Note, FLinearColor(0.f, 0.f, 0.f, 0.4f * Pen.Fade));
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Corner, Note, Paper.CopyWithNewOpacity(Pen.Fade));
	const FVector2f Photo(Note.X - 48.f, 340.f);
	const FVector2f PhotoPlace = Corner + FVector2f(24.f, 24.f);
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, PhotoPlace, Photo, FLinearColor(FColor(196, 202, 214)).CopyWithNewOpacity(Pen.Fade));
	if (const FSlateBrush* Portrait = SideBilder::FindPortrait(Each.Figure.Id, true)) { DrawPicture(Above(Pen, 3), *Portrait, PhotoPlace, Photo, FVector2f(0.5f, 0.4f)); }
	else { DrawElementSign(Above(Pen, 3), Each.Figure.Element, PhotoPlace + Photo * 0.5f, 100.f, GetTint(Each.Figure), true); }
	DrawDiamond(Pen.Out, Pen.Layer + 5, Pen.Geometry, Corner + FVector2f(Note.X * 0.5f, 12.f), 17.f, Needle.CopyWithNewOpacity(Pen.Fade));
	if (bMarked) { DrawFrame(Above(Pen, 4), Corner - FVector2f(5.f, 5.f), Note + FVector2f(10.f, 10.f), 4.f, Gold()); }

	const FPen Up = Above(Pen, 4);
	const float Left = Corner.X + 30.f;
	PutLines(Up, Each.Note.Quote, Heading(26.f, 0), Left, Corner.Y + 402.f, Note.X - 60.f, 38.f, EAlign::Left, Writing, false);
	const FString Goal = GoalText::GetName(*Status.Goal);
	Put(Up, Goal, GoalDrawing::Fit(Goal, Body(17.25f), Note.X - 60.f), Left, Corner.Y + 502.f, EAlign::Left, Faint, false);
	const FVector2f Bar(Left, Corner.Y + 526.f);
	DrawBox(Pen.Out, Pen.Layer + 4, Pen.Geometry, Bar, FVector2f(Note.X - 60.f, 10.f), Faint.CopyWithNewOpacity(0.3f * Pen.Fade));
	DrawBox(Pen.Out, Pen.Layer + 5, Pen.Geometry, Bar, FVector2f((Note.X - 60.f) * Status.GetProgress(), 10.f), Faint.CopyWithNewOpacity(Pen.Fade));
	Put(Up, GoalText::GetCount(*Status.Goal, Status.Value), Body(18.75f, EWeight::SemiBold), Left, Corner.Y + 562.f, EAlign::Left, Faint, false);
	if (Status.bPinned) { Put(Up, HavenText::Pinned, Body(17.25f, EWeight::SemiBold), Corner.X + Note.X - 30.f, Corner.Y + 562.f, EAlign::Right, Faint, false); }

	const float FootTop = Corner.Y + Note.Y - Foot;
	DrawBox(Pen.Out, Pen.Layer + 4, Pen.Geometry, FVector2f(Corner.X, FootTop), FVector2f(Note.X, Foot), Ink(Pen.Fade));
	// Beloenningen: Starlight, og en samtale med henne.
	if (Starlight) { GoalDrawing::DrawReward(Above(Pen, 3), *Starlight, Status.Goal->Starlight, Left - 4.f, FootTop + 40.f, 46.f, 1.f); }
	if (Each.bThanks) { Put(Above(Pen, 6), HavenText::ThanksToo, GoalDrawing::Fit(HavenText::ThanksToo, Body(14.25f), Note.X - Button.X - 76.f), Left, FootTop + 85.f, EAlign::Left, Cream(0.75f)); }
	DrawButton(Above(Pen, 5), GetLabel(Index), FVector2f(Corner.X + Note.X - Button.X - 24.f, FootTop + 25.f), Button, 21.f, bReady || bMarked);
}

TArray<FSidefelt> FHavenBoardside::GetFields() const
{
	using namespace HavenBoardPriv;
	TArray<FSidefelt> Fields;
	for (int32 Index = 0; Index < Notes.Num(); ++Index)
	{
		Fields.Add({ GetCorner(Index), Note, 0, Index });
		Fields.Add({ GetCorner(Index) + FVector2f(Note.X - Button.X - 24.f, Note.Y - Foot + 25.f), Button, 1, Index });
	}
	return Fields;
}

void FHavenBoardside::Press(const FSidefelt& Field)
{
	Marked = Field.Index;
	if (Field.Action == 1) { Key(ESidetast::Confirm); }
}

bool FHavenBoardside::Key(ESidetast Pressed)
{
	if (Pressed != ESidetast::Confirm) { return MoveMark(Pressed, Notes.Num(), Marked); }
	if (!Notes.IsValidIndex(Marked)) { return true; }
	const FHavenNote Pressing = Notes[Marked].Note;
	if (OnAct) { OnAct(Pressing); }
	Notes = Read();
	// Lappen kan ha flyttet seg, eller vaere byttet med en ny.
	const int32 Same = Notes.IndexOfByPredicate([&Pressing](const FNote& Each) { return Each.Note.Status.Goal == Pressing.Status.Goal; });
	Marked = Same != INDEX_NONE ? Same : FMath::Clamp(Marked, 0, FMath::Max(0, Notes.Num() - 1));
	return true;
}

// --- Library ---

namespace HavenLibraryPriv
{
	constexpr int32 FaceAction = 100;
	constexpr float Radius = 40.f;
	FVector2f GetFace(int32 Index, int32 Num) { return FVector2f(1820.f - Radius - (Num - 1 - Index) * 82.f, 984.f); }
}

FHavenLibrary::FHavenLibrary(const TArray<FReader>& InReaders) : Readers(InReaders)
{
	Show(0);
}

FHavenLibrary::~FHavenLibrary() = default;

void FHavenLibrary::Show(int32 Index)
{
	if (!Readers.IsValidIndex(Index)) { return; }
	Shown = Index;
	Story = MakeUnique<FHistorieside>(Readers[Index].Figure, Readers[Index].Runs);
}

void FHavenLibrary::Tick(float DeltaSeconds)
{
	FFigurside::Tick(DeltaSeconds);
	if (Story) { Story->Tick(DeltaSeconds); }
}

void FHavenLibrary::DrawBehind(const FPen& Pen) const
{
	if (Story) { Story->DrawBehind(Pen); }
	else { FFigurside::DrawBehind(Pen); }
	DrawGradient(Pen.Out, Pen.Layer + 6, Pen.Geometry, FVector2f(0.f, Pen.H * 0.74f), FVector2f(Pen.W, Pen.H * 0.26f), Ink(0.f), Ink(0.9f * Pen.Fade), false);
}

void FHavenLibrary::Draw(const FPen& Pen) const
{
	using namespace HavenLibraryPriv;
	if (Story) { Story->Draw(Pen); }
	for (int32 Index = 0; Index < Readers.Num(); ++Index)
	{
		HavenTegning::DrawFace(Above(Pen, 8), Readers[Index].Figure, GetFace(Index, Readers.Num()), Index == Shown ? Radius : Radius - 6.f, Index == Shown || IsHovered(FaceAction, Index));
	}
	const float First = GetFace(0, Readers.Num()).X - Radius;
	const float Wide = Put(Above(Pen, 8), HavenText::KeysFigure, Body(15.f, EWeight::SemiBold, 40), First, 922.f, EAlign::Left, Gold());
	Put(Above(Pen, 8), HavenText::Character, Body(15.f), First + Wide + 9.f, 922.f, EAlign::Left, Cream(0.85f));
}

TArray<FSidefelt> FHavenLibrary::GetFields() const
{
	using namespace HavenLibraryPriv;
	TArray<FSidefelt> Fields;
	if (Story) { Fields = Story->GetFields(); }
	for (int32 Index = 0; Index < Readers.Num(); ++Index) { Fields.Add({ GetFace(Index, Readers.Num()) - FVector2f(Radius, Radius), FVector2f(2.f * Radius, 2.f * Radius), FaceAction, Index }); }
	return Fields;
}

void FHavenLibrary::Press(const FSidefelt& Field)
{
	if (Field.Action == HavenLibraryPriv::FaceAction) { Show(Field.Index); }
	else if (Story) { Story->Press(Field); }
}

bool FHavenLibrary::Key(ESidetast Pressed)
{
	const int32 Num = Readers.Num();
	if ((Pressed == ESidetast::Previous || Pressed == ESidetast::Next) && Num > 0)
	{
		Show((Shown + (Pressed == ESidetast::Next ? 1 : Num - 1)) % Num);
		return true;
	}
	return Story && Story->Key(Pressed);
}

// --- Stage ---

namespace HavenStagePriv
{
	FVector2f GetArrow(int32 Index) { return FVector2f(Index == 0 ? 640.f : 1280.f, 902.f); }
}

void FHavenStageside::DrawBehind(const FPen& Pen) const
{
	// Teater: moerkt rundt, aapent i midten.
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W * 0.3f, Pen.H), Ink(0.8f * Pen.Fade), Ink(0.f), true);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Pen.W * 0.7f, 0.f), FVector2f(Pen.W * 0.3f, Pen.H), Ink(0.f), Ink(0.8f * Pen.Fade), true);
	DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, Pen.H * 0.68f), FVector2f(Pen.W, Pen.H * 0.32f), Ink(0.f), Ink(0.95f * Pen.Fade), false);
}

void FHavenStageside::Draw(const FPen& Pen) const
{
	DrawTitle(Pen, HavenText::GetName(EHavenPlace::Stage), Gold());
	DrawKeys(Pen, { HavenText::KeysSide, HavenText::NextPerformer, HavenText::KeyEscape, HavenText::Back });
	if (!Figures.IsValidIndex(Shown)) { return; }
	const FSidefigur& Figure = Figures[Shown];
	Put(Pen, HavenText::OnStage, Body(18.75f), 960.f, 846.f, EAlign::Center, Cream(0.8f));
	Put(Pen, Figure.GetShortName(), Heading(60.f, 40), 960.f, 902.f, EAlign::Center, GetTint(Figure));
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const FVector2f Center = HavenStagePriv::GetArrow(Index);
		const float Way = Index == 0 ? -1.f : 1.f;
		DrawSign(Pen, FName(), Center, 34.f, IsHovered(0, Index) ? Gold() : Gold(0.6f));
		RundeTegning::Stroke(Above(Pen, 3), { Center + FVector2f(-5.f * Way, -11.f), Center + FVector2f(6.f * Way, 0.f), Center + FVector2f(-5.f * Way, 11.f) }, Gold(Pen.Fade), 2.5f);
	}
}

TArray<FSidefelt> FHavenStageside::GetFields() const
{
	const FVector2f Reach(38.f, 38.f);
	return { { HavenStagePriv::GetArrow(0) - Reach, Reach * 2.f, 0, 0 }, { HavenStagePriv::GetArrow(1) - Reach, Reach * 2.f, 0, 1 } };
}

void FHavenStageside::Move(int32 Step)
{
	const int32 Num = Figures.Num();
	if (Num > 0) { Shown = (Shown + Step + Num) % Num; }
}

bool FHavenStageside::Key(ESidetast Pressed)
{
	if (Pressed != ESidetast::Left && Pressed != ESidetast::Right) { return false; }
	Move(Pressed == ESidetast::Left ? -1 : 1);
	return true;
}
