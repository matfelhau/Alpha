#include "Vaapensyn.h"

#include "SideTegning.h"
#include "SideTekst.h"

using namespace MenyStil;
using namespace SideTegning;

namespace
{
	/** Synsfeltet i menyen er 40 grader paa tvers av vinduet. */
	constexpr double HalfView = 20.0;
	constexpr float TextX = 960.f;
	constexpr float LabelHeight = 58.f;
	constexpr float LabelFont = 21.f;

	float GetLabelWidth(const FString& Title)
	{
		float Tall = 0.f;
		return RundeTegning::Measure(Title, Body(LabelFont, EWeight::SemiBold), Tall) + 40.f;
	}
}

FVaapensyn::FVaapensyn(const FStativvaapen& InWeapon) : Weapon(InWeapon), Details(Vaapendetaljer::Find(InWeapon.Id))
{
	if (const FSlateBrush* Picture = SideBilder::FindWeapon(Weapon.Id)) { Shape = static_cast<float>(Picture->ImageSize.X / FMath::Max(1.0, static_cast<double>(Picture->ImageSize.Y))); }
}

void FVaapensyn::SetScene(float InShape, const FVector& InCamera, float InWindow)
{
	bModel = true;
	Shape = InShape;
	Camera = InCamera;
	Window = InWindow;
}

void FVaapensyn::Tick(float DeltaSeconds)
{
	FFigurside::Tick(DeltaSeconds);
	Turning.Tick(DeltaSeconds);
	const float Follow = 1.f - FMath::Exp(-6.f * DeltaSeconds);
	Distance = FMath::Lerp(Distance, WantedDistance, static_cast<double>(Follow));
	const FVector2f Wanted = Details.IsValidIndex(Marked) ? Details[Marked].Place : FVector2f(0.f, 0.f);
	Look = Look + (Wanted - Look) * Follow;
	if (!bModel) { Camera = FVector(-Distance, 0.0, 0.0); }
}

FVector FVaapensyn::GetSpot(const FVector2f& Place) const
{
	const double Across = Place.X * HalfLength * Shape;
	const double Up = Place.Y * HalfLength;
	const double Turn = FMath::DegreesToRadians(GetYaw());
	const double Tilt = FMath::DegreesToRadians(Lean);
	const double Side = Across * FMath::Cos(Turn);
	return FVector(-Across * FMath::Sin(Turn), Side * FMath::Cos(Tilt) + Up * FMath::Sin(Tilt), Up * FMath::Cos(Tilt) - Side * FMath::Sin(Tilt));
}

FVector2f FVaapensyn::GetPoint(const FVector2f& Place) const
{
	const FVector Seen = GetSpot(Place) + GetOffset() - Camera;
	const double Scale = 0.5 * Window / FMath::Tan(FMath::DegreesToRadians(HalfView)) / FMath::Max(10.0, Seen.X);
	return FVector2f(static_cast<float>(960.0 + Seen.Y * Scale), static_cast<float>(540.0 - Seen.Z * Scale));
}

FVector2f FVaapensyn::GetLabel(int32 Index) const
{
	// Skiltene staar fast i hvert sitt hjoerne, saa de aldri dekker vaapenet eller hverandre.
	static const FVector2f Places[] = { FVector2f(1360.f, 640.f), FVector2f(250.f, 250.f), FVector2f(250.f, 740.f) };
	// Punktet lengst oppe paa vaapenet er lengst til hoeyre paa skjermen.
	int32 Rank = 0;
	for (int32 Other = 0; Other < Details.Num(); ++Other)
	{
		if (Details[Other].Place.Y > Details[Index].Place.Y || (Details[Other].Place.Y == Details[Index].Place.Y && Other < Index)) { ++Rank; }
	}
	return Places[Rank % UE_ARRAY_COUNT(Places)];
}

void FVaapensyn::Mark(int32 Index)
{
	Marked = Details.IsValidIndex(Index) && Index != Marked ? Index : INDEX_NONE;
	WantedDistance = Marked == INDEX_NONE ? FarAway : 230.0;
	// Punktene sitter paa forsiden.
	if (Marked != INDEX_NONE) { Turning.Release(); }
}

void FVaapensyn::DrawBehind(const RundeTegning::FPen& Pen) const
{
	if (!bModel)
	{
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, Pen.H), Ink(0.94f * Pen.Fade));
		DrawWedges(Above(Pen, 1), FVector2f(Pen.W * 0.5f, Pen.H * 0.5f), Pen.W * 0.48f, 0.05f * Clock, Rarity(Weapon.Stars, 0.3f));
		return;
	}
	// Kameraet er fortsatt paa vei hit, og skal ikke vise reisen.
	const double Away = FMath::Abs(Camera.Y) + FMath::Abs(Camera.Z);
	const float Cover = FMath::SmoothStep(25.f, 140.f, static_cast<float>(Away));
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, Pen.H), Ink(Cover * Pen.Fade));
}

void FVaapensyn::Draw(const RundeTegning::FPen& Pen) const
{
	using RundeTegning::Put;
	if (!bModel)
	{
		if (const FSlateBrush* Picture = SideBilder::FindWeapon(Weapon.Id))
		{
			DrawPlaced(Pen, *Picture, { GetPoint(FVector2f(-1.f, 1.f)), GetPoint(FVector2f(1.f, 1.f)), GetPoint(FVector2f(1.f, -1.f)), GetPoint(FVector2f(-1.f, -1.f)) });
		}
		else { DrawSign(Pen, TEXT("Arc"), FVector2f(960.f, 540.f), 170.f, Rarity(Weapon.Stars)); }
	}
	const FPen Up = Above(Pen, 8);
	DrawTitle(Up, Weapon.Name, Gold());
	for (int32 Star = 0; Star < Weapon.Stars; ++Star) { DrawStar(Up.Out, Up.Layer, Up.Geometry, FVector2f(114.f + 32.f * Star, 196.f), 13.f, Rarity(Weapon.Stars, Pen.Fade)); }
	Put(Up, Weapon.Kind, Body(18.f), 124.f + 32.f * Weapon.Stars, 196.f, EAlign::Left, Cream(0.85f));

	for (int32 Index = 0; Index < Details.Num(); ++Index)
	{
		// Naar ett punkt er valgt, viker de andre.
		if (Marked != INDEX_NONE && Marked != Index) { continue; }
		const FVaapendetalj& Detail = Details[Index];
		const bool bHot = Index == Marked || IsHovered(Point, Index);
		const FVector2f Spot = GetPoint(Detail.Place);
		const FVector2f Label = GetLabel(Index);
		const FVector2f Size(GetLabelWidth(Detail.Title), LabelHeight);
		const FVector2f Edge(FMath::Clamp(Spot.X, Label.X, Label.X + Size.X), Spot.Y > Label.Y + Size.Y ? Label.Y + Size.Y : Spot.Y < Label.Y ? Label.Y : Label.Y + Size.Y * 0.5f);
		RundeTegning::Stroke(Up, { Edge, Spot }, Gold(0.9f * Pen.Fade), 2.f);
		DrawDiamond(Up.Out, Up.Layer + 1, Up.Geometry, Spot, bHot ? 15.f : 12.f, Gold(Pen.Fade));
		const FPen Top = Above(Pen, 12);
		DrawBox(Top.Out, Top.Layer, Top.Geometry, Label, Size, Ink(0.92f * Pen.Fade));
		DrawFrame(Above(Top, 1), Label, Size, bHot ? 2.5f : 1.5f, Gold());
		Put(Above(Top, 2), Detail.Title, Body(LabelFont, EWeight::SemiBold), Label.X + Size.X * 0.5f, Label.Y + Size.Y * 0.5f, EAlign::Center, Gold());
	}
	// Naar vaapenet er naert, ligger det under tekst og taster.
	DrawGradient(Up.Out, Up.Layer - 1, Up.Geometry, FVector2f(-1000.f, 700.f), FVector2f(3920.f, 200.f), Ink(0.f), Ink(0.85f * Pen.Fade), false);
	DrawGradient(Up.Out, Up.Layer - 1, Up.Geometry, FVector2f(-1000.f, 900.f), FVector2f(3920.f, 600.f), Ink(0.85f * Pen.Fade), Ink(0.95f * Pen.Fade), false);
	if (Details.IsValidIndex(Marked)) { Put(Up, Details[Marked].Text, Heading(27.f, 20), TextX, 936.f, EAlign::Center, Cream()); }

	TArray<FString> Keys = { TEXT("A / D"), SideTekst::Turn, TEXT("W / S"), SideTekst::Zoom };
	if (Details.Num() > 0) { Keys.Append({ TEXT("E"), SideTekst::Detail }); }
	Keys.Append({ TEXT("Esc"), SideTekst::Back });
	DrawKeys(Up, Keys);
}

TArray<FSidefelt> FVaapensyn::GetFields() const
{
	TArray<FSidefelt> Fields;
	for (int32 Index = 0; Index < Details.Num(); ++Index)
	{
		if (Marked != INDEX_NONE && Marked != Index) { continue; }
		Fields.Add({ GetPoint(Details[Index].Place) - FVector2f(26.f, 26.f), FVector2f(52.f, 52.f), Point, Index });
		Fields.Add({ GetLabel(Index), FVector2f(GetLabelWidth(Details[Index].Title), LabelHeight), Point, Index });
	}
	return Fields;
}

void FVaapensyn::Press(const FSidefelt& Field) { Mark(Field.Index); }

void FVaapensyn::Drag(const FVector2f& Delta) { Turning.Drag(Delta.X); }

void FVaapensyn::Scroll(float Steps) { WantedDistance = FMath::Clamp(WantedDistance * FMath::Pow(0.82, static_cast<double>(Steps)), NearBy, FarAway); }

void FVaapensyn::DoublePress()
{
	Marked = INDEX_NONE;
	WantedDistance = WantedDistance > 0.5 * (NearBy + FarAway) ? NearBy : FarAway;
	if (WantedDistance == FarAway) { Turning.Release(); }
}

bool FVaapensyn::Key(ESidetast Pressed)
{
	switch (Pressed)
	{
	case ESidetast::Left: Turning.Turn(1); return true;
	case ESidetast::Right: Turning.Turn(-1); return true;
	case ESidetast::Up: Scroll(1.f); return true;
	case ESidetast::Down: Scroll(-1.f); return true;
	case ESidetast::Next:
	case ESidetast::Confirm:
		// Gjennom punktene, og saa hele vaapenet igjen.
		Mark(Marked + 1);
		return true;
	case ESidetast::Previous: Mark(Marked == INDEX_NONE ? Details.Num() - 1 : Marked - 1); return true;
	case ESidetast::Back:
		if (Marked == INDEX_NONE) { return false; }
		Mark(INDEX_NONE);
		return true;
	default: return false;
	}
}
