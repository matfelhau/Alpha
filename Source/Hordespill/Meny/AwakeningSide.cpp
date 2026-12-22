#include "AwakeningSide.h"

#include "../Awakening/AwakeningProgress.h"
#include "../GameText.h"
#include "../HordeRoster.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "RundeVisning.h"
#include "SMenyTegning.h"

namespace AwakeningSidePriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	constexpr float Radius = 75.f;
	constexpr float RowY = 126.f;
	constexpr float ListTop = 348.f;
	constexpr float ListStep = 82.f;

	struct FPlace
	{
		FString Element;
		FString Name;
		FString Text;
		FLinearColor Tint;
		int32 Done = 0;
		bool IsAwake() const { return AwakeningRules::IsAwake(Done); }
	};

	void DrawPlace(const FPen& Pen, const FPlace& Place, float X)
	{
		const FVector2f Center(X, RowY);
		const bool bAwake = Place.IsAwake();
		const bool bStarted = Place.Done > 0;
		const float Alpha = Pen.Fade * (bAwake ? 1.f : bStarted ? 0.75f : 0.5f);
		if (bAwake)
		{
			// Lag paa lag gir en myk gloed utenfor ruteren.
			for (int32 Ring = 4; Ring > 0; --Ring) { DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, Center, Radius + 9.f * Ring, Place.Tint.CopyWithNewOpacity(0.06f * Pen.Fade)); }
		}
		DrawElement(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Place.Element, Place.Tint.CopyWithNewOpacity(Alpha));
		if (bAwake)
		{
			DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Place.Tint.CopyWithNewOpacity(0.16f * Pen.Fade));
			DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, Radius, Place.Tint.CopyWithNewOpacity(Pen.Fade), 3.f);
			DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, Radius + 8.f, Place.Tint.CopyWithNewOpacity(0.7f * Pen.Fade), 1.5f);
		}
		else if (bStarted)
		{
			FPen Above = Pen;
			Above.Layer += 3;
			const TArray<FVector2f> Border = RundeForm::GetBorder(Center, Radius, static_cast<float>(Place.Done) / AwakeningRules::RunsNeeded);
			if (Border.Num() > 1) { Stroke(Above, Border, Place.Tint.CopyWithNewOpacity(Pen.Fade), 3.5f); }
		}
		Put(Pen, Place.Element, Heading(27.f, 20), X, RowY + 111.f, EAlign::Center, Cream(bAwake || bStarted ? 1.f : 0.7f));
		Put(Pen, bAwake ? FString(GameText::Awakened) : GameText::RunsOf(Place.Done, AwakeningRules::RunsNeeded), Body(20.f, EWeight::Medium), X, RowY + 146.f, EAlign::Center, bAwake || bStarted ? Place.Tint : Cream(0.65f));
	}

	void DrawLine(const FPen& Pen, const FPlace& Place, float Y)
	{
		const bool bAwake = Place.IsAwake();
		const FVector2f Mark(10.f, Y);
		DrawDiamondLine(Pen.Out, Pen.Layer + 1, Pen.Geometry, Mark, 9.f, Place.Tint.CopyWithNewOpacity(Pen.Fade), 1.5f);
		if (bAwake) { DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Mark, 5.5f, Place.Tint.CopyWithNewOpacity(Pen.Fade)); }
		Put(Pen, Place.Name, Body(26.f, EWeight::SemiBold), 34.f, Y, EAlign::Left, Cream(bAwake ? 1.f : 0.8f));
		Put(Pen, Place.Text, Body(20.f), 34.f, Y + 34.f, EAlign::Left, Cream(bAwake ? 0.92f : 0.7f));
	}

	void Draw(const FPen& Pen, const TArray<FPlace>& Places)
	{
		Put(Pen, GameText::AwakenAurora, Body(21.f), 2.f, 12.f, EAlign::Left, Cream(0.92f));
		constexpr float Step = 190.f;
		for (int32 Index = 0; Index < Places.Num(); ++Index)
		{
			const float X = Radius + 5.f + Step * Index;
			if (Index > 0) { DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X - Step + Radius, RowY - 1.f), FVector2f(Step - 2.f * Radius, 2.f), Places[Index - 1].Tint.CopyWithNewOpacity((Places[Index - 1].IsAwake() ? 0.9f : 0.4f) * Pen.Fade)); }
			DrawPlace(Pen, Places[Index], X);
			DrawLine(Pen, Places[Index], ListTop + ListStep * Index);
		}
	}
}

TSharedPtr<SWidget> AwakeningSide::Build(const UObject* WorldContext, FName Figure)
{
	using namespace AwakeningSidePriv;
	TArray<FPlace> Places;
	for (const FAwakeningRow& Row : AwakeningRules::GetRows(Figure))
	{
		Places.Add({ MenyFigurer::GetElementName(Row.Element), Row.Name, Row.Text, MenyFigurer::GetTint(Row.Element), AwakeningProgress::GetCompleted(WorldContext, Figure, Row.Element) });
	}
	if (Places.Num() == 0) { return nullptr; }
	return SNew(SMenyTegning).Size(FVector2D(560.0, 560.0)).Draw([Places](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
	{
		const FVector2f Size = Geometry.GetLocalSize();
		Draw(FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade }, Places);
	});
}
