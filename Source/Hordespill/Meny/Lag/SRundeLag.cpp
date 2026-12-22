#include "SRundeLag.h"

#include "../../GameText.h"
#include "../MenyFigurer.h"
#include "../MenyStil.h"
#include "../RundeTegning.h"
#include "../RundeVisning.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/RenderingCommon.h"
#include "Rendering/SlateRenderer.h"

namespace RundeLagPriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	/** Alt til hoeyre slutter her, som tallet paa drap i SRundeHud. */
	constexpr float Margin = 48.f;
	constexpr float MapRadius = 132.f;
	constexpr float MapTop = 100.f;
	constexpr float StreakHeight = 150.f;

	struct FMesh
	{
		TArray<FSlateVertex> Corners;
		TArray<SlateIndex> Faces;
		FSlateRenderTransform Transform;

		explicit FMesh(const FPen& Pen) : Transform(Pen.Geometry.ToPaintGeometry().GetAccumulatedRenderTransform()) {}
		void Add(const FVector2f& Place, const FVector2f& Image, const FLinearColor& Tint)
		{
			Corners.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, Place, Image, Tint.ToFColor(true)));
		}
		void Face(int32 A, int32 B, int32 C)
		{
			for (const int32 Corner : { A, B, C }) { Faces.Add(static_cast<SlateIndex>(Corner)); }
		}
		void Draw(const FPen& Pen, int32 Above, const FSlateBrush& Brush) const
		{
			const FSlateResourceHandle Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(Brush);
			if (Handle.IsValid()) { FSlateDrawElement::MakeCustomVerts(Pen.Out, Pen.Layer + Above, Handle, Corners, Faces, nullptr, 0, 0); }
		}
	};

	void DrawStreak(const FPen& Page, const FRundeLagVisning& View, float Top)
	{
		if (View.StreakShown <= 0.f) { return; }
		FPen Pen = Page;
		Pen.Fade *= View.StreakShown;
		const float Right = Pen.W - Margin;
		constexpr float Width = 200.f;
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Pen.W - 420.f, Top), FVector2f(420.f, StreakHeight - 12.f), Ink(0.f), Ink(0.62f * Pen.Fade), true);
		Put(Pen, RundeTekst::Grouped(View.Streak), Body(56.f * (1.f + 0.1f * View.StreakPop), EWeight::SemiBold), Right, Top + 42.f, EAlign::Right, Gold());
		Put(Pen, GameText::KillStreak, Heading(21.f, 20), Right, Top + 90.f, EAlign::Right, Cream());
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Right - Width, Top + 112.f), FVector2f(Width, 6.f), Ink(0.9f * Pen.Fade));
		// Tom mot hoeyre: tiden renner ut fra kanten av skjermen.
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Right - Width, Top + 112.f), FVector2f(Width * View.StreakLeft, 6.f), MenyFigurer::GetTint(View.Element).CopyWithNewOpacity(Pen.Fade));
	}

	void DrawRows(const FPen& Page, const FRundeLagVisning& View, float Top)
	{
		constexpr float Width = 330.f;
		constexpr float Height = 50.f;
		for (int32 Index = 0; Index < View.Rows.Num(); ++Index)
		{
			const FPlukkrad& Row = View.Rows[Index];
			FPen Pen = Page;
			Pen.Fade *= Row.GetShown();
			if (Pen.Fade <= 0.f) { continue; }
			const bool bExp = Row.Kind == EPlukk::Exp;
			const bool bHealth = Row.Kind == EPlukk::Health;
			const FLinearColor Tint = bExp ? FLinearColor(FColor(0x8C, 0xBA, 0xFF)) : bHealth ? FLinearColor(FColor(0x94, 0xE0, 0x9A)) : Gold();
			const float Y = Top + 60.f * Index + Height * 0.5f;
			const float Left = Pen.W - Width + 24.f * (1.f - Row.GetShown());
			DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Left, Y - Height * 0.5f), FVector2f(Pen.W - Left, Height), Ink(0.25f * Pen.Fade), Ink(0.8f * Pen.Fade), true);
			const FVector2f Center(Left + 26.f, Y);
			if (bHealth) { DrawUpgrade(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, 22.f, TEXT("Vitality"), Tint.CopyWithNewOpacity(Pen.Fade)); }
			else
			{
				DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, 22.f, Ink(0.9f * Pen.Fade));
				DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 22.f, Tint.CopyWithNewOpacity(Pen.Fade), 1.5f);
				if (bExp) { DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 8.f, Tint.CopyWithNewOpacity(Pen.Fade)); }
				else { DrawIcon(Pen, TEXT("Chest"), Center, 9.f, Tint.CopyWithNewOpacity(Pen.Fade), 1.8f); }
			}
			Put(Pen, bExp ? GameText::Exp : bHealth ? GameText::Health : GameText::BossChest, Heading(18.f, 20), Left + 62.f, Y, EAlign::Left, Cream());
			if (Row.Amount > 0) { Put(Pen, GameText::Gained(Row.Amount), Body(18.f, EWeight::SemiBold), Pen.W - Margin, Y, EAlign::Right, Tint); }
		}
	}

	void DrawMap(const FPen& Pen, const FRundeLagVisning& View)
	{
		const FVector2f Center(Pen.W - Margin - MapRadius, MapTop + MapRadius);
		DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, Center, MapRadius, FLinearColor(FColor(0x1E, 0x36, 0x30)).CopyWithNewOpacity(0.86f * Pen.Fade));

		// Ett nett med farge i hvert hjoerne gir myke flekker i en eneste tegning, uansett hvor stor horden er.
		constexpr int32 Side = FHordeKart::Side;
		const FLinearColor Horde(FColor(0xD8, 0x3E, 0x58));
		FMesh Mesh(Pen);
		Mesh.Corners.Reserve(Side * Side);
		Mesh.Faces.Reserve((Side - 1) * (Side - 1) * 6);
		for (int32 Y = 0; Y < Side; ++Y)
		{
			for (int32 X = 0; X < Side; ++X)
			{
				Mesh.Add(Center + FHordeKart::GetPoint(X, Y) * MapRadius, FVector2f(0.5f, 0.5f), Horde.CopyWithNewOpacity(0.92f * View.Map.GetShade(X, Y) * Pen.Fade));
				if (X == 0 || Y == 0) { continue; }
				const int32 Here = Y * Side + X;
				Mesh.Face(Here - Side - 1, Here - Side, Here);
				Mesh.Face(Here - Side - 1, Here, Here - 1);
			}
		}
		Mesh.Draw(Pen, 1, View.White);

		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, MapRadius, Gold(0.9f * Pen.Fade), 2.f);
		DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, 7.f, Cream(Pen.Fade));
		for (const FKartmerke& Mark : View.Marks)
		{
			// Litt innenfor kanten, saa ruteren ikke stikker ut.
			const FVector2f Place = Center + Mark.Place * (MapRadius - 20.f);
			FPen Above = Pen;
			Above.Layer += 3;
			DrawDiamond(Above.Out, Above.Layer, Above.Geometry, Place, 18.f, Ink(0.95f * Pen.Fade));
			DrawDiamondLine(Above.Out, Above.Layer + 1, Above.Geometry, Place, 18.f, Mark.Tint.CopyWithNewOpacity(Pen.Fade), 1.5f);
			DrawIcon(Above, Mark.Icon, Place, 7.5f, Mark.Tint.CopyWithNewOpacity(Pen.Fade), 1.5f);
		}
	}

	void DrawLine(const FPen& Page, const FRundeLagVisning& View)
	{
		if (View.LineShown <= 0.f) { return; }
		FPen Pen = Page;
		Pen.Fade *= View.LineShown;
		constexpr float Radius = 108.f;
		const FVector2f Center(158.f, Pen.H - 186.f);
		const FVector2f Box(Center.X, Center.Y - 52.f);
		// Slutter foer evnene i midten.
		const FVector2f Size(436.f, 118.f);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Box - FVector2f(1.5f, 1.5f), Size + FVector2f(3.f, 3.f), Gold(0.8f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Box, Size, Ink(Pen.Fade));
		DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Ink(Pen.Fade));
		if (View.bPortrait)
		{
			const FLinearColor Clear = FLinearColor::White.CopyWithNewOpacity(Pen.Fade);
			FMesh Mesh(Pen);
			for (const FVector2f& Corner : { FVector2f(0.f, -1.f), FVector2f(1.f, 0.f), FVector2f(0.f, 1.f), FVector2f(-1.f, 0.f) })
			{
				Mesh.Add(Center + Corner * Radius, FVector2f(0.5f, 0.5f) + Corner * 0.5f, Clear);
			}
			Mesh.Face(0, 1, 2);
			Mesh.Face(0, 2, 3);
			Mesh.Draw(Pen, 3, View.Portrait);
		}
		else { DrawElement(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, Radius * 0.7f, MenyFigurer::GetElementName(View.Element), MenyFigurer::GetTint(View.Element).CopyWithNewOpacity(Pen.Fade)); }
		DrawDiamondLine(Pen.Out, Pen.Layer + 5, Pen.Geometry, Center, Radius, Gold(Pen.Fade), 2.5f);

		const float X = Center.X + Radius + 24.f;
		Put(Pen, View.Speaker, Heading(19.f, 20), X, Box.Y + 25.f, EAlign::Left, Gold());
		TArray<FString> Lines;
		View.Line.ParseIntoArrayLines(Lines);
		for (int32 Index = 0; Index < Lines.Num(); ++Index) { Put(Pen, Lines[Index], Body(17.f), X, Box.Y + 58.f + 26.f * Index, EAlign::Left, Cream()); }
	}

	void DrawCountdown(const FPen& Pen, const FRundeLagVisning& View)
	{
		constexpr float Radius = 150.f;
		const FVector2f Center(Pen.W * 0.5f, Pen.H * 0.5f);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.28f));
		// Gjennomsiktig, saa fiendene rundt henne synes.
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Ink(0.62f));
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Gold(0.25f), 2.f);
		const TArray<FVector2f> Border = RundeForm::GetBorder(Center, Radius, View.CountdownLeft);
		if (Border.Num() > 1) { Stroke(Pen, Border, Gold(), 5.f); }
		Put(Pen, FString::FromInt(View.Countdown), Heading(120.f, 0), Center.X, Center.Y, EAlign::Center, Cream());
		Put(Pen, GameText::GetReady, Heading(26.f, 30), Center.X, Center.Y + Radius + 40.f, EAlign::Center, Cream());
	}
}

void SRundeLag::Construct(const FArguments& Args, const TSharedRef<const FRundeLagVisning>& InView)
{
	View = InView;
	SetVisibility(EVisibility::HitTestInvisible);
}

int32 SRundeLag::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	using namespace RundeLagPriv;
	const FVector2f Size = Geometry.GetLocalSize();
	if (!View || Size.X < 1.f || Size.Y < 1.f || (View->Shown <= 0.f && View->Countdown == 0)) { return Layer; }
	// Samme skala som SRundeHud.
	const float Scale = FMath::Clamp(FMath::Min(Size.X / 1920.f, Size.Y / 1080.f), 0.3f, 4.f);
	const FGeometry Page = Geometry.MakeChild(Size / Scale, FSlateLayoutTransform(Scale));
	const FPen Pen{ Out, Layer, Page, Size.X / Scale, Size.Y / Scale, View->Shown };
	if (View->Shown > 0.f)
	{
		// Uten kart rykker resten opp. Plassen til rekken staar fast, saa listen ikke hopper.
		const float Top = View->bMap ? MapTop + 2.f * MapRadius + 24.f : MapTop;
		if (View->bMap) { DrawMap(Pen, *View); }
		DrawStreak(Pen, *View, Top);
		DrawRows(Pen, *View, Top + StreakHeight);
		DrawLine(Pen, *View);
	}
	if (View->Countdown > 0)
	{
		const FPen Above{ Out, Layer + 10, Page, Pen.W, Pen.H, 1.f };
		DrawCountdown(Above, *View);
	}
	return Layer + 16;
}
