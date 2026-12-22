#include "HavenHub.h"

#include "../Goals/GoalDrawing.h"
#include "../Meny/Figursider/SideTegning.h"
#include "HavenText.h"

using namespace MenyStil;
using namespace SideTegning;
using RundeTegning::Put;

namespace
{
	constexpr int32 PlaceAction = 0;
	constexpr int32 PersonAction = 1;

	constexpr float RowLeft = 98.f;
	constexpr float RowTop = 214.f;
	constexpr float RowStep = 100.f;
	const FVector2f RowSize(430.f, 86.f);

	constexpr float ListLeft = 1370.f;
	constexpr float ListTop = 210.f;
	constexpr float ListStep = 124.f;
	const FVector2f ListSize(480.f, 116.f);

	constexpr float LevelTop = 820.f;
}

// --- Tegn ---

void HavenTegning::DrawPlace(const FPen& Pen, EHavenPlace Place, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness)
{
	switch (Place)
	{
	case EHavenPlace::Board: GoalDrawing::DrawSign(Pen, TEXT("Pin"), Center, Radius, Tint.CopyWithNewOpacity(Tint.A * Pen.Fade), Thickness); return;
	case EHavenPlace::Trophies: GoalDrawing::DrawSign(Pen, TEXT("Star"), Center, Radius, Tint.CopyWithNewOpacity(Tint.A * Pen.Fade), Thickness); return;
	case EHavenPlace::Workshop: break;
	case EHavenPlace::Library: DrawMark(Pen, TEXT("Book"), Center, Radius, Tint, Thickness); return;
	case EHavenPlace::Stage: break;
	default: DrawMark(Pen, TEXT("Plus"), Center, Radius, Tint, Thickness); return;
	}
	const FLinearColor Line = Tint.CopyWithNewOpacity(Tint.A * Pen.Fade);
	if (Place == EHavenPlace::Workshop)
	{
		// En hammer paa skraa.
		auto At = [&](float Along, float Across) { return Center + (FVector2f(0.707f, -0.707f) * Along + FVector2f(0.707f, 0.707f) * Across) * Radius; };
		RundeTegning::Stroke(Pen, { At(0.35f, -0.65f), At(0.95f, -0.65f), At(0.95f, 0.65f), At(0.35f, 0.65f), At(0.35f, -0.65f) }, Line, Thickness);
		RundeTegning::Stroke(Pen, { At(0.35f, -0.17f), At(-1.1f, -0.17f), At(-1.1f, 0.17f), At(0.35f, 0.17f) }, Line, Thickness);
		return;
	}
	// To noter med bjelke.
	RundeTegning::Stroke(Pen, { Center + FVector2f(-0.35f, 0.65f) * Radius, Center + FVector2f(-0.35f, -0.75f) * Radius, Center + FVector2f(0.85f, -1.f) * Radius, Center + FVector2f(0.85f, 0.4f) * Radius }, Line, Thickness);
	for (const FVector2f& Head : { FVector2f(-0.62f, 0.68f), FVector2f(0.58f, 0.43f) }) { DrawEllipse(Pen, Center + Head * Radius, FVector2f(0.28f, 0.24f) * Radius, Tint, Thickness); }
}

void HavenTegning::DrawPlaceSign(const FPen& Pen, EHavenPlace Place, const FVector2f& Center, float Radius, const FLinearColor& Tint, bool bFilled)
{
	DrawSign(Pen, FName(), Center, Radius, Tint, bFilled);
	DrawPlace(Above(Pen, 3), Place, Center, Radius * 0.4f, Tint, FMath::Max(1.6f, Radius * 0.055f));
}

void HavenTegning::DrawFace(const FPen& Pen, const FSidefigur& Figure, const FVector2f& Center, float Radius, bool bMarked)
{
	const FLinearColor Tint = Figure.Element.IsEmpty() ? Gold() : Figure.Tint;
	if (const FSlateBrush* Portrait = SideBilder::FindPortrait(Figure.Id))
	{
		DrawPictureDiamond(Pen, *Portrait, Center, Radius, FVector2f(0.5f, 0.45f), 1.1f);
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, (bMarked ? Gold() : Tint).CopyWithNewOpacity(Pen.Fade), bMarked ? 3.5f : 2.f);
		return;
	}
	DrawElementSign(Pen, Figure.Element, Center, Radius, bMarked ? Gold() : Tint, true);
}

// --- Forsiden ---

FHavenHub::EState FHavenHub::GetState(EHavenPlace Place) const
{
	if (HavenRules::IsOpen(Place, View.Runs, View.Book)) { return EState::Open; }
	return HavenRules::GetChoices().Contains(Place) && HavenRules::CountPending(View.Runs, View.Book) > 0 ? EState::Choose : EState::Locked;
}

void FHavenHub::Tick(float DeltaSeconds)
{
	FFigurside::Tick(DeltaSeconds);
	int32 Now = INDEX_NONE;
	for (const FSidefelt& Field : GetFields())
	{
		if (IsHovered(Field.Action, Field.Index)) { Now = Field.Action * 100 + Field.Index; }
	}
	if (Now == LastHover) { return; }
	LastHover = Now;
	if (Now == INDEX_NONE) { return; }
	bPeople = Now >= 100;
	Marked = Now % 100;
}

void FHavenHub::DrawBehind(const FPen& Pen) const
{
	// Vises det bredere enn 16:9, beskjaeres gresset foran og ikke treet.
	if (View.Picture) { DrawPicture(Pen, *View.Picture, FVector2f(0.f, 0.f), FVector2f(Pen.W, Pen.H), FVector2f(0.5f, 0.42f)); }
	// Moerkt bare der det staar tekst. Bildet har mange detaljer, saa der er kantene nesten tette.
	const FLinearColor Left = Ink((View.Picture ? 0.92f : 0.86f) * Pen.Fade);
	const FLinearColor Right = Ink(0.92f * Pen.Fade);
	const float LeftSolid = FMath::RoundToFloat(Pen.W * (View.Picture ? 0.19f : 0.f));
	const float RightSolid = FMath::RoundToFloat(Pen.W * (View.Picture ? 0.25f : 0.f));
	const float LeftEnd = FMath::RoundToFloat(Pen.W * (View.Picture ? 0.39f : 0.36f));
	const float RightStart = FMath::RoundToFloat(Pen.W * 0.62f);
	if (View.Picture)
	{
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(LeftSolid, Pen.H), Left);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Pen.W - RightSolid, 0.f), FVector2f(RightSolid, Pen.H), Right);
	}
	DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(LeftSolid, 0.f), FVector2f(LeftEnd - LeftSolid, Pen.H), Left, Ink(0.f), true);
	DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(RightStart, 0.f), FVector2f(Pen.W - RightSolid - RightStart, Pen.H), Ink(0.f), Right, true);
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, Pen.H * 0.62f), FVector2f(Pen.W, Pen.H * 0.38f), Ink(0.f), Ink(0.95f * Pen.Fade), false);
}

void FHavenHub::Draw(const FPen& Pen) const
{
	DrawTitle(Pen, HavenText::Haven, Gold());
	DrawPlaces(Pen);
	DrawPeople(Pen);
	DrawLevel(Pen);
	DrawKeys(Pen, { HavenText::KeysMove, HavenText::Choose, HavenText::KeysSide, bPeople ? HavenText::Haven : HavenText::AtHome, HavenText::KeyEnter, HavenText::Open, HavenText::KeyEscape, HavenText::Back });
}

void FHavenHub::DrawPlaces(const FPen& Pen) const
{
	for (int32 Index = 0; Index < HavenRules::NumPlaces; ++Index)
	{
		const EHavenPlace Place = static_cast<EHavenPlace>(Index);
		const EState State = GetState(Place);
		const bool bMarked = !bPeople && Marked == Index;
		const FVector2f Corner(RowLeft, RowTop + RowStep * Index);
		const FVector2f Sign(Corner.X + 46.f, Corner.Y + RowSize.Y * 0.5f);
		const bool bLocked = State == EState::Locked;
		if (bMarked)
		{
			DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, Corner, RowSize, Gold(0.24f * Pen.Fade), Gold(0.f), true);
			DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, Corner, FVector2f(RowSize.X, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
			DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, Corner + FVector2f(0.f, RowSize.Y - 1.5f), FVector2f(RowSize.X, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
		}
		if (bLocked) { DrawSign(Above(Pen, 2), TEXT("Lock"), Sign, 32.f, Gold(0.45f)); }
		else { HavenTegning::DrawPlaceSign(Above(Pen, 2), Place, Sign, bMarked ? 36.f : 32.f, Gold(), State == EState::Open); }

		const bool bReward = Place == EHavenPlace::Board && View.Rewards > 0;
		FString Detail = HavenText::GetDetail(Place);
		if (bLocked)
		{
			// De tre som velges, kommer paa hvert sitt nivaa, og bare det neste er kjent.
			const int32 Level = HavenRules::GetLevel(View.Runs);
			Detail = HavenText::GetOpensAt(FMath::Max(HavenText::GetFirstLevel(Place), Level + 1));
		}
		else if (State == EState::Choose) { Detail = HavenText::ChooseNow; }
		else if (bReward) { Detail = HavenText::RewardReady; }
		const float Left = Corner.X + 104.f;
		Put(Above(Pen, 3), HavenText::GetName(Place), Heading(27.f, 20), Left, Corner.Y + 28.f, EAlign::Left, Cream(bLocked ? 0.5f : 1.f));
		Put(Above(Pen, 3), Detail, Body(16.5f), Left, Corner.Y + 61.f, EAlign::Left, State == EState::Choose || bReward ? Gold() : Cream(bLocked ? 0.45f : 0.8f));
	}
}

void FHavenHub::DrawPeople(const FPen& Pen) const
{
	Put(Pen, HavenText::AtHome, Heading(39.f, 30), ListLeft + 10.f, 152.f, EAlign::Left, Cream());
	for (int32 Index = 0; Index < View.Home.Num(); ++Index)
	{
		const FHavenPerson& Each = View.Home[Index];
		const bool bMarked = bPeople && Marked == Index;
		const FVector2f Corner(ListLeft, ListTop + ListStep * Index);
		const float Middle = Corner.Y + ListSize.Y * 0.5f;
		if (bMarked) { DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, Corner, ListSize, Gold(0.26f * Pen.Fade), Gold(0.f), true); }
		HavenTegning::DrawFace(Above(Pen, 2), Each.Figure, FVector2f(Corner.X + 60.f, Middle), 54.f, bMarked);
		const float Left = Corner.X + 136.f;
		const float Wide = Put(Above(Pen, 2), Each.Figure.GetShortName(), Heading(28.f, 20), Left, Middle - 18.f, EAlign::Left, Cream());
		Put(Above(Pen, 2), Each.Doing, GoalDrawing::Fit(Each.Doing, Body(17.25f), ListSize.X - 140.f), Left, Middle + 19.f, EAlign::Left, Cream(0.82f));
		if (!Each.bTalk) { continue; }
		// Pulserer saa vidt, saa den synes uten aa mase.
		const float Beat = 0.75f + 0.25f * FMath::Sin(Clock * 2.4f);
		const float From = Left + Wide + 22.f;
		DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(From, Middle - 17.f), 7.f, Gold(Beat * Pen.Fade));
		Put(Above(Pen, 2), HavenText::SomethingToSay, Body(15.f), From + 16.f, Middle - 17.f, EAlign::Left, Gold());
	}
}

void FHavenHub::DrawLevel(const FPen& Pen) const
{
	const int32 Level = HavenRules::GetLevel(View.Runs);
	const bool bDone = Level >= HavenRules::MaxLevel;
	const float Wide = Put(Pen, FString::FromInt(Level), Body(102.f, EWeight::SemiBold), 100.f, LevelTop + 58.f, EAlign::Left, Gold());
	const float Left = 100.f + Wide + 40.f;
	constexpr float Right = 1180.f;
	Put(Pen, HavenText::Level, Heading(30.f, 20), Left, LevelTop + 12.f, EAlign::Left, Cream());
	DrawBar(Pen, FVector2f(Left, LevelTop + 48.f), FVector2f(Right - Left, 22.f), HavenRules::GetProgress(View.Runs), Gold());
	Put(Pen, bDone ? FString(HavenText::Complete) : HavenText::GetRunsLeft(HavenRules::GetRunsLeft(View.Runs)), Body(18.75f), Left, LevelTop + 102.f, EAlign::Left, Cream(0.9f));
	if (bDone) { return; }
	// Det neste nivaaet aapner.
	const EHavenPlace Next = HavenRules::GetNext(View.Runs);
	const FString Name = HavenText::GetName(Next);
	float Height = 0.f;
	const float NameWide = RundeTegning::Measure(Name, Heading(21.f, 20), Height);
	Put(Pen, Name, Heading(21.f, 20), Right, LevelTop + 102.f, EAlign::Right, Cream());
	const float SignX = Right - NameWide - 38.f;
	HavenTegning::DrawPlaceSign(Pen, Next, FVector2f(SignX, LevelTop + 102.f), 23.f, Gold(), false);
	Put(Pen, HavenText::Next, Body(17.25f), SignX - 38.f, LevelTop + 102.f, EAlign::Right, Cream(0.7f));
}

TArray<FSidefelt> FHavenHub::GetFields() const
{
	TArray<FSidefelt> Fields;
	for (int32 Index = 0; Index < HavenRules::NumPlaces; ++Index) { Fields.Add({ FVector2f(RowLeft, RowTop + RowStep * Index), RowSize, PlaceAction, Index }); }
	for (int32 Index = 0; Index < View.Home.Num(); ++Index) { Fields.Add({ FVector2f(ListLeft, ListTop + ListStep * Index), ListSize, PersonAction, Index }); }
	return Fields;
}

void FHavenHub::Press(const FSidefelt& Field)
{
	bPeople = Field.Action == PersonAction;
	Marked = Field.Index;
	Key(ESidetast::Confirm);
}

bool FHavenHub::Key(ESidetast Pressed)
{
	switch (Pressed)
	{
	case ESidetast::Up:
	case ESidetast::Down:
	{
		const int32 Num = bPeople ? View.Home.Num() : HavenRules::NumPlaces;
		Marked = (Marked + (Pressed == ESidetast::Up ? Num - 1 : 1)) % Num;
		return true;
	}
	case ESidetast::Left:
	case ESidetast::Right:
		if (bPeople == (Pressed == ESidetast::Right) || View.Home.Num() == 0) { return true; }
		bPeople = !bPeople;
		Marked = FMath::Min(Marked, (bPeople ? View.Home.Num() : HavenRules::NumPlaces) - 1);
		return true;
	case ESidetast::Confirm:
		if (bPeople)
		{
			if (OnPerson) { OnPerson(View.Home[Marked].Figure.Id); }
		}
		else if (OnPlace && GetState(static_cast<EHavenPlace>(Marked)) != EState::Locked) { OnPlace(static_cast<EHavenPlace>(Marked)); }
		return true;
	default: return false;
	}
}
