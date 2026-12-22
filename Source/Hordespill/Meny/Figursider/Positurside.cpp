#include "Positurside.h"

#include "BondSim.h"
#include "SideTegning.h"
#include "SideTekst.h"

using namespace MenyStil;
using namespace SideTegning;

namespace
{
	constexpr float Left = 100.f;
	constexpr float Top = 250.f;
	constexpr float RowStep = 200.f;
	const FVector2f Row(700.f, 176.f);
	constexpr float FigureX = 1330.f;
	const FVector2f ArrowSize(110.f, 230.f);
	FVector2f GetArrow(int32 Side) { return FVector2f(FigureX + 420.f * Side, 560.f); }
}

FPositurside::FPositurside(const FSidefigur& InFigure, int32 InRuns, int32 InChosen, TFunction<bool(int32)> InChoose)
	: Figure(InFigure), Runs(InRuns), Chosen(InChosen), Marked(FMath::Max(0, InChosen)), OnChoose(MoveTemp(InChoose))
{
}

float FPositurside::GetPlace() const { return FigureX / 960.f - 1.f; }

void FPositurside::Tick(float DeltaSeconds)
{
	FFigurside::Tick(DeltaSeconds);
	Turning.Tick(DeltaSeconds);
}

void FPositurside::DrawBehind(const RundeTegning::FPen& Pen) const
{
	// Figuren skal synes, saa bare venstre side og bunnen er moerke.
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W * 0.62f, Pen.H), Ink(0.94f * Pen.Fade), Ink(0.f), true);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Pen.H * 0.82f), FVector2f(Pen.W, Pen.H * 0.18f), Ink(0.f), Ink(0.85f * Pen.Fade), false);
}

void FPositurside::Draw(const RundeTegning::FPen& Pen) const
{
	using RundeTegning::Put;
	DrawTitle(Pen, Figure.Name, Gold());
	if (HasPoses()) { Put(Pen, SideTekst::Poses, Heading(24.f, 20), Left, 212.f, EAlign::Left, Gold()); }
	for (int32 Index = 0; HasPoses() && Index < BondRules::NumPoses; ++Index)
	{
		const bool bOpen = BondRules::IsOpen(EBondGift::Pose, Index, Runs);
		const bool bChosen = Index == Chosen;
		const FVector2f Place(Left, Top + RowStep * Index);
		DrawPanel(Pen, Place, Row, bChosen ? 0.8f : Index == Marked || IsHovered(Pose, Index) ? 0.4f : 0.f, Gold());
		float X = Place.X + 40.f;
		if (const FSlateBrush* Picture = SideBilder::FindPose(Figure.Id, Index))
		{
			DrawPicture(Above(Pen, 3), *Picture, Place + FVector2f(12.f, 12.f), FVector2f(152.f, 152.f), FVector2f(0.5f, 0.5f), bOpen ? 1.f : 0.35f);
			X = Place.X + 206.f;
		}
		const float Middle = Place.Y + Row.Y * 0.5f;
		Put(Pen, SideTekst::PoseNames[Index], Heading(33.f, 20), X, bOpen ? Middle : Middle - 20.f, EAlign::Left, bChosen ? Gold() : Cream(bOpen ? 1.f : 0.65f));
		const FVector2f Mark(Place.X + Row.X - 72.f, Middle);
		if (!bOpen)
		{
			Put(Pen, SideTekst::NeedsBond(BondRules::GetLevelFor(EBondGift::Pose, Index)), Body(16.5f), X, Middle + 28.f, EAlign::Left, Cream(0.65f));
			DrawMark(Pen, TEXT("Lock"), Mark, 24.f, Gold(0.8f), 3.5f);
		}
		else if (bChosen) { DrawMark(Pen, TEXT("Check"), Mark, 22.f, Gold(), 4.f); }
	}

	// Platen glir ut av bildet naar kameraet er naer.
	const float Far = 1.f - FMath::SmoothStep(0.f, 0.5f, Turning.GetZoom());
	const FPen Plate{ Pen.Out, Pen.Layer, Pen.Geometry, Pen.W, Pen.H, Pen.Fade * Far };
	if (Far > 0.f)
	{
		const FVector2f Foot(FigureX, 948.f);
		const FVector2f Ring(400.f, 74.f);
		DrawEllipse(Plate, Foot, Ring, Gold(0.9f), 3.f);
		DrawEllipse(Plate, Foot, Ring * 0.75f, Gold(0.4f), 1.5f);
		// Merket gaar rundt med figuren.
		const float Angle = FMath::DegreesToRadians(Turning.GetYaw());
		DrawDiamond(Plate.Out, Plate.Layer + 3, Plate.Geometry, Foot + FVector2f(FMath::Sin(-Angle) * Ring.X, FMath::Cos(Angle) * Ring.Y), 11.f, Gold(Plate.Fade));
	}
	const float Hint = bTurned ? 0.45f : 0.75f + 0.25f * FMath::Sin(Clock * 3.f);
	for (const int32 Side : { -1, 1 })
	{
		const bool bHot = IsHovered(Side < 0 ? TurnLeft : TurnRight, 0);
		const FVector2f Place = GetArrow(Side);
		TArray<FVector2f> Bow;
		for (int32 Step = 0; Step <= 16; ++Step)
		{
			const float Share = Step / 16.f;
			Bow.Add(Place + FVector2f(Side * (-34.f + 68.f * FMath::Sin(Share * UE_PI * 0.75f)), -90.f + 180.f * Share));
		}
		const FLinearColor Color = Gold((bHot ? 1.f : Hint) * Pen.Fade);
		RundeTegning::Stroke(Pen, Bow, Color, 7.f);
		const FVector2f Tip = Bow.Last();
		RundeTegning::Stroke(Pen, { Tip + FVector2f(Side * 6.f, -40.f), Tip, Tip + FVector2f(Side * 42.f, 4.f) }, Color, 7.f);
	}
	TArray<FString> Keys;
	if (HasPoses()) { Keys = { TEXT("W / S"), SideTekst::Select }; }
	Keys.Append({ TEXT("A / D"), SideTekst::Turn, SideTekst::Scroll, SideTekst::Zoom, SideTekst::DoubleClick, SideTekst::CloseUp, TEXT("Esc"), SideTekst::Back });
	DrawKeys(Pen, Keys);
	if (Far > 0.f && !bTurned) { Put(Plate, SideTekst::DragToTurn, Body(18.f, EWeight::SemiBold), FigureX, 1052.f, EAlign::Center, Gold()); }
}

TArray<FSidefelt> FPositurside::GetFields() const
{
	TArray<FSidefelt> Fields;
	for (int32 Index = 0; HasPoses() && Index < BondRules::NumPoses; ++Index) { Fields.Add({ FVector2f(Left, Top + RowStep * Index), Row, Pose, Index }); }
	Fields.Add({ GetArrow(-1) - ArrowSize * 0.5f, ArrowSize, TurnLeft, 0 });
	Fields.Add({ GetArrow(1) - ArrowSize * 0.5f, ArrowSize, TurnRight, 0 });
	return Fields;
}

void FPositurside::Press(const FSidefelt& Field)
{
	if (Field.Action != Pose) { Turning.Turn(Field.Action == TurnLeft ? 1 : -1); return; }
	Marked = Field.Index;
	if (OnChoose(Marked)) { Chosen = Marked; }
}

bool FPositurside::Key(ESidetast Pressed)
{
	switch (Pressed)
	{
	case ESidetast::Up: Marked = FMath::Max(0, Marked - 1); return true;
	case ESidetast::Down: Marked = FMath::Min(BondRules::NumPoses - 1, Marked + 1); return true;
	case ESidetast::Left: case ESidetast::Previous: Turning.Turn(1); return true;
	case ESidetast::Right: case ESidetast::Next: Turning.Turn(-1); return true;
	case ESidetast::Confirm: if (HasPoses() && OnChoose(Marked)) { Chosen = Marked; } return true;
	default: return false;
	}
}
