#include "Elementside.h"

#include "SideTegning.h"
#include "SideTekst.h"

using namespace MenyStil;
using namespace SideTegning;

namespace
{
	const FVector2f Middle(960.f, 590.f);
	const FVector2f Wheel(370.f, 340.f);
	constexpr float Small = 118.f;
	constexpr float Large = 168.f;
}

FElementside::FElementside(const FString& InName, const TArray<FElementvalg>& InElements, int32 InChosen, TFunction<bool(int32)> InChoose)
	: Name(InName), Elements(InElements), OnChoose(MoveTemp(InChoose)), Chosen(Elements.IsValidIndex(InChosen) ? InChosen : 0)
{
	Turn = TargetTurn = static_cast<float>(Chosen);
	Tint = Elements.Num() > 0 ? Elements[Chosen].Tint : Gold();
}

void FElementside::Choose(int32 Index)
{
	if (!Elements.IsValidIndex(Index) || Index == Chosen || !OnChoose(Index)) { return; }
	// Korteste vei rundt.
	int32 Step = (Index - Chosen + Elements.Num()) % Elements.Num();
	if (Step * 2 > Elements.Num()) { Step -= Elements.Num(); }
	TargetTurn += static_cast<float>(Step);
	Chosen = Index;
}

void FElementside::Tick(float DeltaSeconds)
{
	FFigurside::Tick(DeltaSeconds);
	if (Elements.Num() == 0) { return; }
	const float Follow = 1.f - FMath::Exp(-8.f * DeltaSeconds);
	Turn = FMath::Lerp(Turn, TargetTurn, Follow);
	Tint = FMath::Lerp(Tint, Elements[Chosen].Tint, Follow);
}

FVector2f FElementside::GetPlace(int32 Index) const
{
	const float Angle = UE_TWO_PI * (static_cast<float>(Index) - Turn) / FMath::Max(1, Elements.Num());
	return Middle + FVector2f(FMath::Sin(Angle) * Wheel.X, -FMath::Cos(Angle) * Wheel.Y);
}

float FElementside::GetFocus(int32 Index) const
{
	const float Count = static_cast<float>(FMath::Max(1, Elements.Num()));
	float Away = FMath::Abs(FMath::Fmod(static_cast<float>(Index) - Turn, Count));
	Away = FMath::Min(Away, Count - Away);
	return 1.f - FMath::SmoothStep(0.f, 1.f, FMath::Min(Away, 1.f));
}

void FElementside::DrawBehind(const RundeTegning::FPen& Pen) const
{
	FFigurside::DrawBehind(Pen);
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, Pen.H), Tint.CopyWithNewOpacity(0.06f * Pen.Fade));
	DrawGlow(Above(Pen, 2), FVector2f(Pen.W * 0.5f, Pen.H * 0.3f), FVector2f(Pen.W * 0.6f, Pen.H * 0.75f), Tint.CopyWithNewOpacity(0.42f));
}

void FElementside::Draw(const RundeTegning::FPen& Pen) const
{
	if (Elements.Num() == 0) { return; }
	DrawTitle(Pen, Name, Tint);
	constexpr int32 Dots = 60;
	for (int32 Dot = 0; Dot < Dots; ++Dot)
	{
		const float Angle = UE_TWO_PI * Dot / Dots;
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Middle + FVector2f(FMath::Sin(Angle) * Wheel.X, -FMath::Cos(Angle) * Wheel.Y), 2.6f, Tint.CopyWithNewOpacity(0.6f * Pen.Fade));
	}
	for (int32 Index = 0; Index < Elements.Num(); ++Index)
	{
		const float Focus = GetFocus(Index);
		const FVector2f Place = GetPlace(Index);
		// Nummeret i laget holder tegnene fra hverandre mens de passerer.
		const FPen Up = Above(Pen, 4 + 4 * Index);
		const float Radius = FMath::Lerp(Small, Large, Focus) * (IsHovered(0, Index) && Index != Chosen ? 1.05f : 1.f);
		if (Focus > 0.01f) { DrawGlow(Pen, Place, FVector2f(Radius * 1.9f, Radius * 1.9f), Elements[Index].Tint.CopyWithNewOpacity(0.5f * Focus)); }
		DrawElementSign(Up, Elements[Index].Name, Place, Radius, Elements[Index].Tint, Focus > 0.5f);
	}
	const FElementvalg& Now = Elements[Chosen];
	const FPen Words = Above(Pen, 40);
	RundeTegning::Put(Words, Now.Effect.IsEmpty() ? Now.Name : Now.Effect, Heading(63.f, 20), Middle.X, 545.f, EAlign::Center, Tint);
	PutLines(Words, Now.Text, Body(19.5f), Middle.X, 628.f, 400.f, 38.f, EAlign::Center, Cream());
	DrawKeys(Pen, { TEXT("A / D"), SideTekst::Element, TEXT("Esc"), SideTekst::Back });
}

TArray<FSidefelt> FElementside::GetFields() const
{
	TArray<FSidefelt> Fields;
	for (int32 Index = 0; Index < Elements.Num(); ++Index)
	{
		const float Reach = FMath::Lerp(Small, Large, GetFocus(Index)) * 0.72f;
		Fields.Add({ GetPlace(Index) - FVector2f(Reach, Reach), FVector2f(2.f * Reach, 2.f * Reach), 0, Index });
	}
	return Fields;
}

bool FElementside::Key(ESidetast Pressed)
{
	if (Elements.Num() < 2) { return false; }
	const int32 Step = Pressed == ESidetast::Left || Pressed == ESidetast::Previous ? -1 : Pressed == ESidetast::Right || Pressed == ESidetast::Next ? 1 : 0;
	if (Step == 0) { return false; }
	Choose((Chosen + Step + Elements.Num()) % Elements.Num());
	return true;
}
