#include "HjelperBilder.h"

#include "MenyFigurer.h"
#include "MenyStil.h"
#include "Portrett.h"
#include "RundeVisning.h"

namespace
{
	constexpr float Radius = 78.f;
	constexpr float Top = 330.f;
	constexpr float Step = 268.f;
	constexpr float FromRight = 128.f;
}

void HjelperBilder::Draw(const RundeTegning::FPen& Pen, TConstArrayView<FRundeHjelper> Helpers)
{
	using namespace MenyStil;
	using namespace RundeTegning;
	for (int32 Index = 0; Index < Helpers.Num(); ++Index)
	{
		const FRundeHjelper& Helper = Helpers[Index];
		const bool bReady = Helper.Ability.IsReady();
		const FLinearColor Tint = MenyFigurer::GetTint(Helper.Element);
		const FVector2f Center(Pen.W - FromRight, Top + Step * Index);
		const float Size = Radius * (1.f + 0.08f * Helper.Helping);

		// Skinnet bak bildet mens hun hjelper til.
		for (int32 Ring = 1; Helper.Helping > 0.f && Ring <= 3; ++Ring)
		{
			DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, Center, Size + 11.f * Ring, Tint.CopyWithNewOpacity(0.24f * Helper.Helping * Pen.Fade));
		}
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Size, Ink(0.94f * Pen.Fade));
		const bool bLit = bReady || Helper.Helping > 0.f;
		if (!Portrett::Draw(Pen.Out, Pen.Layer + 2, Pen.Geometry, Helper.Id, Center, Size - 2.f, bLit ? 1.f : 0.6f, Pen.Fade))
		{
			DrawIcon(Pen, Helper.Ability.Icon, Center, Size * 0.4f, Tint.CopyWithNewOpacity((bLit ? 1.f : 0.45f) * Pen.Fade), 3.4f);
		}
		DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, Size, bReady ? Tint.CopyWithNewOpacity(Pen.Fade) : Cream(0.35f * Pen.Fade), 4.f);
		if (!bReady)
		{
			FPen Above = Pen;
			Above.Layer += 2;
			const TArray<FVector2f> Border = RundeForm::GetBorder(Center, Size, Helper.Ability.GetProgress());
			if (Border.Num() > 1) { Stroke(Above, Border, Tint.CopyWithNewOpacity(Pen.Fade), 5.f); }
		}

		const FVector2f Key = Center + FVector2f(-Size * 0.72f, -Size * 0.72f);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Key - FVector2f(15.f, 13.f), FVector2f(30.f, 26.f), Gold(0.75f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Key - FVector2f(13.5f, 11.5f), FVector2f(27.f, 23.f), Ink(Pen.Fade));
		Put(Pen, Helper.Ability.Key, Body(13.f, EWeight::SemiBold), Key.X, Key.Y, EAlign::Center, Gold());
		Put(Pen, Helper.AbilityName, Heading(24.f, 20), Center.X, Center.Y + Radius + 24.f, EAlign::Center, Cream());
		Put(Pen, Helper.GetStatus(), Body(17.f, EWeight::SemiBold), Center.X, Center.Y + Radius + 50.f, EAlign::Center, Tint);
	}
}
