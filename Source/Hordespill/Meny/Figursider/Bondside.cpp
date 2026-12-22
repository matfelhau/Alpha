#include "Bondside.h"

#include "BondSim.h"
#include "SideTegning.h"
#include "SideTekst.h"

using namespace MenyStil;
using namespace SideTegning;

void FBondside::Draw(const RundeTegning::FPen& Pen) const
{
	using RundeTegning::Put;
	const FLinearColor Tint = Figure.Element.IsEmpty() ? Gold() : Figure.Tint;
	const FVector2f Center(480.f, 476.f);
	constexpr float Radius = 346.f;
	DrawGlow(Pen, Center, FVector2f(620.f, 560.f), Tint.CopyWithNewOpacity(0.35f));
	if (const FSlateBrush* Portrait = SideBilder::FindPortrait(Figure.Id, true)) { DrawPictureDiamond(Above(Pen, 1), *Portrait, Center, Radius, FVector2f(0.5f, 0.5f), 1.f); }
	else { DrawElementSign(Above(Pen, 1), Figure.Element, Center, Radius, Tint, true); }
	DrawDiamondLine(Pen.Out, Pen.Layer + 4, Pen.Geometry, Center, Radius, Tint.CopyWithNewOpacity(Pen.Fade), 5.f);
	const float Beat = 1.f + 0.05f * FMath::Square(FMath::Max(0.f, FMath::Sin(Clock * 2.6f)));
	const FVector2f Heart(Center.X, 864.f);
	const FPen Up = Above(Pen, 6);
	DrawSign(Up, FName(), Heart, 104.f, Tint, true);
	DrawMark(Above(Up, 1), TEXT("Heart"), Heart, 44.f * Beat, Tint, 5.f);

	constexpr float Left = 940.f;
	constexpr float Width = 860.f;
	const int32 Level = BondRules::GetLevel(Runs);
	Put(Pen, Figure.Name, Heading(48.f, 20), Left, 190.f, EAlign::Left, Cream());
	Put(Pen, SideTekst::Bond(Level), Heading(66.f, 20), Left, 292.f, EAlign::Left, Tint);
	DrawBar(Pen, FVector2f(Left, 372.f), FVector2f(Width, 22.f), BondRules::GetProgress(Runs), Tint);
	Put(Pen, Level >= BondRules::MaxLevel ? FString(SideTekst::BondMax) : SideTekst::RunsLeft(BondRules::GetRunsLeft(Runs, Level + 1), Figure.GetShortName()), Body(18.f), Left, 428.f, EAlign::Left, Cream(0.8f));

	float Y = 516.f;
	for (const FBondGift& Gift : BondRules::GetGifts())
	{
		const bool bOpen = Gift.Level <= Level;
		const FString Name = Gift.Kind == EBondGift::Pose ? SideTekst::PoseReward(SideTekst::PoseNames[Gift.Index]) : SideTekst::StoryReward(Gift.Index + 1);
		DrawSign(Pen, bOpen ? FName(TEXT("Check")) : FName(TEXT("Lock")), FVector2f(Left + 44.f, Y), 40.f, bOpen ? Tint : Gold(0.45f), bOpen);
		Put(Pen, Name, Body(21.f), Left + 112.f, Y, EAlign::Left, Cream(bOpen ? 1.f : 0.55f));
		Put(Pen, SideTekst::Bond(Gift.Level), Body(18.f), Left + Width, Y, EAlign::Right, bOpen ? Tint : Cream(0.45f));
		Y += 88.f;
	}
	Put(Pen, SideTekst::BondNote, Body(16.5f), Left, 962.f, EAlign::Left, Cream(0.65f));
	DrawKeys(Pen, { TEXT("Esc"), SideTekst::Back });
}
