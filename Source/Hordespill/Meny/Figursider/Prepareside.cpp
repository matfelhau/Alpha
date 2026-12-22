#include "Prepareside.h"

#include "SideTegning.h"
#include "SideTekst.h"

using namespace MenyStil;
using namespace SideTegning;
using RundeTegning::Measure;
using RundeTegning::Put;

namespace
{
	constexpr float Middle = 960.f;
	constexpr float RunLeft = 1180.f;
	constexpr float RunWidth = 640.f;
	constexpr float RunY = 126.f;
	constexpr float SignY = 956.f;
	const FVector2f StartPlace(1530.f, 900.f);
	const FVector2f StartSize(290.f, 86.f);
	const FVector2f SmallButton(100.f, 36.f);
	const FVector2f ArrowSize(76.f, 130.f);

	float GetHelperX(int32 Slot) { return Slot == 0 ? 455.f : 1465.f; }
	FVector2f GetHelperButton(int32 Slot, bool bRemove) { return FVector2f(GetHelperX(Slot) + (bRemove ? 6.f : -106.f), 840.f); }
	FVector2f GetArrow(int32 Side) { return FVector2f(Middle + Side * 255.f, 836.f); }
	FVector2f GetBoonPlace(int32 Index) { return FVector2f(1080.f + 70.f * Index, SignY); }
	FString GetClock(float Seconds) { return FString::Printf(TEXT("%d:%02d"), FMath::FloorToInt32(Seconds / 60.f), FMath::FloorToInt32(Seconds) % 60); }

	void DrawSmallButton(const FPen& Pen, const FString& Label, const FVector2f& Place, bool bHot)
	{
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place, SmallButton, Ink(0.7f * Pen.Fade));
		if (bHot) { DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, SmallButton, Gold(0.28f * Pen.Fade)); }
		DrawFrame(Above(Pen, 2), Place, SmallButton, 1.5f, Gold(bHot ? 1.f : 0.45f));
		Put(Pen, Label, Body(13.5f), Place.X + SmallButton.X * 0.5f, Place.Y + SmallButton.Y * 0.5f, EAlign::Center, Gold());
	}

	/** Tegnet og navnet midtstilt om X. */
	void PutName(const FPen& Pen, const FSidefigur& Figure, float X, float Y, float Size, float Radius)
	{
		float Tall = 0.f;
		const float Wide = Measure(Figure.Name, Heading(Size, 20), Tall);
		const float Sign = Figure.Element.IsEmpty() ? 0.f : 2.f * Radius + 14.f;
		const float From = X - 0.5f * (Wide + Sign);
		if (Sign > 0.f) { DrawElementSign(Pen, Figure.Element, FVector2f(From + Radius, Y), Radius, Figure.Tint); }
		Put(Pen, Figure.Name, Heading(Size, 20), From + Sign, Y, EAlign::Left, Cream());
	}
}

float FPrepareside::GetShare(const FPrepareVisning& View, float Time)
{
	float Last = View.Best;
	// Litt luft etter den siste bossen, saa det er plass til navnet.
	for (const FPrepareBoss& Boss : View.Bosses) { Last = FMath::Max(Last, Boss.Time * 1.4f); }
	return Last > 0.f ? FMath::Clamp(Time / Last, 0.f, 1.f) : 0.f;
}

float FPrepareside::GetElementRadius() const { return View.Elements.Num() > 4 ? 21.f : 30.f; }

FVector2f FPrepareside::GetElementPlace(int32 Index) const
{
	const float Radius = GetElementRadius();
	return FVector2f(100.f + Radius + (2.f * Radius + (Radius < 30.f ? 5.f : 12.f)) * Index, SignY);
}

void FPrepareside::DrawBehind(const RundeTegning::FPen& Pen) const
{
	// Figurene staar i verden bak siden, saa bare kantene er moerke.
	const FLinearColor Dark = Ink(0.62f * Pen.Fade);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W * 0.34f, Pen.H), Dark, Ink(0.f), true);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Pen.W * 0.66f, 0.f), FVector2f(Pen.W * 0.34f, Pen.H), Ink(0.f), Dark, true);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, Pen.H * 0.24f), Ink(0.6f * Pen.Fade), Ink(0.f), false);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Pen.H * 0.6f), FVector2f(Pen.W, Pen.H * 0.2f), Ink(0.f), Ink(0.88f * Pen.Fade), false);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Pen.H * 0.8f), FVector2f(Pen.W, Pen.H * 0.2f), Ink(0.88f * Pen.Fade));
}

void FPrepareside::DrawRun(const RundeTegning::FPen& Pen) const
{
	Put(Pen, SideTekst::ThisRun, Heading(19.5f, 20), RunLeft, 74.f, EAlign::Left, Gold());
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(RunLeft, RunY - 1.f), FVector2f(RunWidth, 2.f), Gold(0.35f * Pen.Fade), Gold(0.75f * Pen.Fade), true);
	for (const FPrepareBoss& Boss : View.Bosses)
	{
		const FVector2f Place(RunLeft + RunWidth * GetShare(View, Boss.Time), RunY);
		DrawMark(Pen, Boss.Icon, Place - FVector2f(0.f, 52.f), 25.f, Gold(), 3.f);
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, 9.f, Ink(Pen.Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Place, 9.f, Gold(Pen.Fade), 1.5f);
		DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Place, 4.f, Gold(Pen.Fade));
		Put(Pen, Boss.Name, Body(13.5f), Place.X, 155.f, EAlign::Center, Cream());
		Put(Pen, GetClock(Boss.Time), Body(13.5f, EWeight::SemiBold), Place.X, 180.f, EAlign::Center, Gold());
	}
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(RunLeft + RunWidth - 3.f, RunY - 12.f), FVector2f(3.f, 24.f), Gold(Pen.Fade));
	// Er rekorden kortere enn veien til bossene, faar den sitt eget merke.
	if (View.Best > 0.f && GetShare(View, View.Best) < 1.f)
	{
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(RunLeft, RunY - 2.f), FVector2f(RunWidth * GetShare(View, View.Best), 4.f), Gold(Pen.Fade));
	}
	Put(Pen, SideTekst::BestTime, Body(13.5f), RunLeft + RunWidth, 155.f, EAlign::Right, Cream());
	Put(Pen, View.Best > 0.f ? GetClock(View.Best) : FString(SideTekst::NoRecord), Body(13.5f, EWeight::SemiBold), RunLeft + RunWidth, 180.f, EAlign::Right, Gold());
}

void FPrepareside::DrawHelper(const RundeTegning::FPen& Pen, int32 Slot) const
{
	const FPrepareHjelper& Helper = View.Helpers[Slot];
	const float X = GetHelperX(Slot);
	const FVector2f Face(X, 500.f);
	const bool bHot = IsHovered(Swap, Slot);
	if (Helper.IsEmpty())
	{
		DrawSign(Pen, TEXT("Plus"), Face, 88.f, Gold(bHot ? 1.f : 0.6f), bHot);
		Put(Pen, SideTekst::EmptySlot, Heading(22.5f, 20), X, 782.f, EAlign::Center, Cream(0.7f));
		DrawSmallButton(Pen, SideTekst::Add, FVector2f(X - SmallButton.X * 0.5f, 840.f - 18.f), bHot);
		return;
	}
	if (!Helper.bInWorld)
	{
		if (const FSlateBrush* Portrait = SideBilder::FindPortrait(Helper.Figure.Id)) { DrawPictureDiamond(Pen, *Portrait, Face, 190.f, FVector2f(0.5f, 0.45f), 1.1f); }
		else { DrawElementSign(Pen, Helper.Figure.Element, Face, 150.f, Helper.Figure.Tint, true); }
		DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Face, 190.f, Helper.Figure.Tint.CopyWithNewOpacity(Pen.Fade), 2.5f);
	}
	PutName(Pen, Helper.Figure, X, 758.f, 24.75f, 23.f);
	float Tall = 0.f;
	const float Lead = Measure(SideTekst::HelpsWith, Body(15.f), Tall) + 6.f;
	const float From = X - 0.5f * (Lead + Measure(Helper.Ability, Body(15.f, EWeight::SemiBold), Tall));
	Put(Pen, SideTekst::HelpsWith, Body(15.f), From, 810.f, EAlign::Left, Cream());
	Put(Pen, Helper.Ability, Body(15.f, EWeight::SemiBold), From + Lead, 810.f, EAlign::Left, Helper.Figure.Tint);
	DrawSmallButton(Pen, SideTekst::Swap, GetHelperButton(Slot, false) - FVector2f(0.f, 8.f), bHot);
	DrawSmallButton(Pen, SideTekst::Remove, GetHelperButton(Slot, true) - FVector2f(0.f, 8.f), IsHovered(Remove, Slot));
}

void FPrepareside::DrawStrip(const RundeTegning::FPen& Pen) const
{
	const FLinearColor Tint = View.Leader.Element.IsEmpty() ? Gold() : View.Leader.Tint;
	const FSlateFontInfo Label = Heading(15.f, 20);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(100.f, 884.f), FVector2f(860.f, 1.5f), Gold(0.f), Gold(0.4f * Pen.Fade), true);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(960.f, 884.f), FVector2f(860.f, 1.5f), Gold(0.4f * Pen.Fade), Gold(0.f), true);
	if (View.Elements.IsValidIndex(View.Element))
	{
		const float Wide = Put(Pen, SideTekst::Element, Label, 100.f, 908.f, EAlign::Left, Gold());
		Put(Pen, View.Elements[View.Element].Name, Heading(19.5f, 20), 100.f + Wide + 14.f, 907.f, EAlign::Left, View.Elements[View.Element].Tint);
	}
	for (int32 Index = 0; Index < View.Elements.Num(); ++Index)
	{
		const bool bHere = Index == View.Element;
		const FPrepareElement& Each = View.Elements[Index];
		DrawElementSign(Pen, Each.Name, GetElementPlace(Index), GetElementRadius(), Each.Tint.CopyWithNewOpacity(bHere || IsHovered(Element, Index) ? 1.f : 0.6f), bHere);
		if (bHere && View.Elements.Num() > 1) { DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, GetElementPlace(Index) + FVector2f(0.f, GetElementRadius() + 9.f), 5.f, Each.Tint.CopyWithNewOpacity(Pen.Fade)); }
	}

	const float From = View.Elements.Num() > 4 ? 480.f : 440.f;
	if (View.Abilities.Num() > 0) { Put(Pen, SideTekst::Abilities, Label, From, 908.f, EAlign::Left, Gold()); }
	float X = From;
	for (const FPrepareEvne& Ability : View.Abilities)
	{
		DrawSign(Pen, GetAbilityIcon(Ability.Id), FVector2f(X + 27.f, SignY), 27.f, Tint);
		X += 64.f + Put(Pen, Ability.Name, Body(15.f), X + 64.f, SignY, EAlign::Left, Cream()) + 22.f;
	}

	if (View.Boons.Num() < 2) { return; }
	Put(Pen, SideTekst::Boon, Label, 1050.f, 908.f, EAlign::Left, Gold());
	for (int32 Index = 0; Index < View.Boons.Num(); ++Index)
	{
		const bool bHere = Index == View.Boon;
		DrawSign(Pen, View.Boons[Index].Card.IsNone() ? FName(TEXT("None")) : View.Boons[Index].Card, GetBoonPlace(Index), 30.f, Gold(bHere || IsHovered(Boon, Index) ? 1.f : 0.6f), bHere);
		if (bHere) { DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, GetBoonPlace(Index) + FVector2f(0.f, 40.f), 5.f, Gold(Pen.Fade)); }
	}
	if (!View.Boons.IsValidIndex(View.Boon)) { return; }
	const FPrepareBoon& Now = View.Boons[View.Boon];
	const float TextX = GetBoonPlace(View.Boons.Num() - 1).X + 46.f;
	const float Wide = Put(Pen, Now.Name, Body(15.f, EWeight::SemiBold), TextX, Now.Effect.IsEmpty() ? SignY : SignY - 13.f, EAlign::Left, Cream());
	if (Now.Owned > 0) { Put(Pen, SideTekst::Owned(Now.Owned), Body(15.f, EWeight::SemiBold), TextX + Wide + 6.f, SignY - 13.f, EAlign::Left, Gold()); }
	Put(Pen, Now.Effect, Body(13.5f), TextX, SignY + 14.f, EAlign::Left, Cream(0.78f));
}

void FPrepareside::Draw(const RundeTegning::FPen& Pen) const
{
	const FLinearColor Tint = View.Leader.Element.IsEmpty() ? Gold() : View.Leader.Tint;
	DrawTitle(Pen, SideTekst::Prepare, Gold());
	DrawRun(Pen);
	DrawDiamondLine(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Middle, 440.f), 430.f, Tint.CopyWithNewOpacity(0.55f * Pen.Fade), 2.2f);
	DrawDiamondLine(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Middle, 440.f), 452.f, Tint.CopyWithNewOpacity(0.25f * Pen.Fade), 1.2f);
	for (int32 Slot = 0; View.bHelpers && Slot < FHjelpevalg::NumSlots; ++Slot) { DrawHelper(Pen, Slot); }

	PutName(Pen, View.Leader, Middle, 836.f, 36.f, 32.f);
	for (const int32 Side : { -1, 1 })
	{
		const FVector2f Place = GetArrow(Side);
		RundeTegning::Stroke(Pen, { Place + FVector2f(-8.f * Side, -16.f), Place + FVector2f(8.f * Side, 0.f), Place + FVector2f(-8.f * Side, 16.f) }, Gold((IsHovered(Side < 0 ? Previous : Next, 0) ? 1.f : 0.65f) * Pen.Fade), 3.5f);
	}
	DrawStrip(Pen);
	DrawButton(Pen, SideTekst::Start, StartPlace, StartSize, 30.f, IsHovered(Start, 0));

	TArray<FString> Keys = { TEXT("A / D"), SideTekst::Character };
	if (View.Elements.Num() > 1) { Keys.Append({ TEXT("Q / E"), SideTekst::Element }); }
	if (View.bHelpers) { Keys.Append({ TEXT("1 / 2"), SideTekst::Helpers }); }
	if (View.Boons.Num() > 1) { Keys.Append({ TEXT("B"), SideTekst::Boon }); }
	Keys.Append({ TEXT("Enter"), SideTekst::Start, TEXT("Esc"), SideTekst::Back });
	DrawKeys(Pen, Keys);
}

TArray<FSidefelt> FPrepareside::GetFields() const
{
	TArray<FSidefelt> Fields;
	Fields.Add({ GetArrow(-1) - ArrowSize * 0.5f, ArrowSize, Previous, 0 });
	Fields.Add({ GetArrow(1) - ArrowSize * 0.5f, ArrowSize, Next, 0 });
	const FVector2f Reach(GetElementRadius(), GetElementRadius());
	for (int32 Index = 0; View.Elements.Num() > 1 && Index < View.Elements.Num(); ++Index) { Fields.Add({ GetElementPlace(Index) - Reach, Reach * 2.f, Element, Index }); }
	for (int32 Index = 0; View.Boons.Num() > 1 && Index < View.Boons.Num(); ++Index) { Fields.Add({ GetBoonPlace(Index) - FVector2f(30.f, 30.f), FVector2f(60.f, 60.f), Boon, Index }); }
	Fields.Add({ StartPlace, StartSize, Start, 0 });
	for (int32 Slot = 0; View.bHelpers && Slot < FHjelpevalg::NumSlots; ++Slot)
	{
		// Hele figuren kan trykkes for aa bytte.
		Fields.Add({ FVector2f(GetHelperX(Slot) - 170.f, 230.f), FVector2f(340.f, 640.f), Swap, Slot });
		if (!View.Helpers[Slot].IsEmpty()) { Fields.Add({ GetHelperButton(Slot, true) - FVector2f(0.f, 8.f), SmallButton, Remove, Slot }); }
	}
	return Fields;
}

void FPrepareside::Press(const FSidefelt& Field)
{
	switch (Field.Action)
	{
	case Previous: Game->MoveLeader(-1); break;
	case Next: Game->MoveLeader(1); break;
	case Element: Game->SetElement(Field.Index); break;
	case Boon: Game->SetBoon(Field.Index); break;
	case Swap: Game->CycleHelper(Field.Index); break;
	case Remove: Game->RemoveHelper(Field.Index); break;
	default: Game->Start(); return;
	}
	View = Game->Read();
}

bool FPrepareside::Key(ESidetast Pressed)
{
	switch (Pressed)
	{
	case ESidetast::Left: Game->MoveLeader(-1); break;
	case ESidetast::Right: Game->MoveLeader(1); break;
	case ESidetast::Previous:
	case ESidetast::Next:
		if (View.Elements.Num() < 2) { return true; }
		Game->SetElement((View.Element + (Pressed == ESidetast::Next ? 1 : -1) + View.Elements.Num()) % View.Elements.Num());
		break;
	case ESidetast::One: if (View.bHelpers) { Game->CycleHelper(0); } break;
	case ESidetast::Two: if (View.bHelpers) { Game->CycleHelper(1); } break;
	case ESidetast::Boon: if (View.Boons.Num() > 1) { Game->SetBoon((View.Boon + 1) % View.Boons.Num()); } break;
	case ESidetast::Confirm: Game->Start(); return true;
	default: return false;
	}
	View = Game->Read();
	return true;
}
