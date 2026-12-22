// Entrance: navnet og elementet til figuren over hele skjermen, foer kameraet reiser inn i runden. Tidene staar i Inngang.h.
#include "../GameText.h"
#include "../HordeRoster.h"
#include "Figursider/SideTegning.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "SMenyTegning.h"

namespace InngangPriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	struct FInngangTekst
	{
		FString Name;
		/** Fornavnet, til de store bokstavene. */
		FString Short;
		/** Tom naar elementet ikke er bestemt. */
		FString Element;
		FString Tagline;
		FLinearColor Tint = FLinearColor::White;
	};

	void PutFitted(const FPen& Pen, const FString& Line, float Size, int32 Spacing, float Most, float X, float Y, const FLinearColor& Tint, bool bShadow)
	{
		float Height = 0.f;
		const float Width = Measure(Line, Heading(Size, Spacing), Height);
		Put(Pen, Line, Heading(Width > Most ? Size * Most / Width : Size, Spacing), X, Y, EAlign::Left, Tint, bShadow);
	}

	void DrawEntrance(const FPen& Whole, const FInngangTekst& Words, const FInngang& Entrance)
	{
		const float Shown = Entrance.GetShown();
		if (Shown <= 0.f) { return; }
		FPen Pen = Whole;
		Pen.Fade *= Shown;
		const float Part = Entrance.GetShowPart();
		// Figuren staar til hoeyre, saa der er det ingen skygge.
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W * 0.72f, Pen.H), Ink(0.82f * Pen.Fade), Ink(0.f), true);
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W * 0.5f, Pen.H), Words.Tint.CopyWithNewOpacity(0.2f * Pen.Fade), Words.Tint.CopyWithNewOpacity(0.f), true);

		// De store bokstavene glir sakte mot hoeyre, og resten kommer inn fra venstre.
		const float Slide = -70.f * FMath::Square(1.f - Shown);
		PutFitted(SideTegning::Above(Pen, 1), Words.Short, 300.f, 20, Pen.W * 0.9f, 60.f + 50.f * Part, Pen.H * 0.3f, Words.Tint.CopyWithNewOpacity(0.2f), false);
		const float X = 130.f + Slide;
		const float Y = Pen.H * 0.55f;
		PutFitted(SideTegning::Above(Pen, 2), Words.Name, 118.f, 20, Pen.W * 0.52f, X, Y, Cream(), true);
		DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(X, Y + 92.f), FVector2f(560.f * FMath::Clamp(Part * 3.f, 0.f, 1.f), 3.f), Words.Tint.CopyWithNewOpacity(Pen.Fade), Words.Tint.CopyWithNewOpacity(0.f), true);
		if (!Words.Element.IsEmpty())
		{
			SideTegning::DrawElementSign(SideTegning::Above(Pen, 2), Words.Element, FVector2f(X + 34.f, Y + 152.f), 32.f, Words.Tint);
			Put(SideTegning::Above(Pen, 2), Words.Element.ToUpper(), Body(32.f, EWeight::SemiBold, 220), X + 88.f, Y + 152.f, EAlign::Left, Words.Tint);
		}
		Put(SideTegning::Above(Pen, 2), Words.Tagline, Body(25.f), X, Y + (Words.Element.IsEmpty() ? 146.f : 222.f), EAlign::Left, Cream(0.85f));
		if (Entrance.IsShowing()) { Put(SideTegning::Above(Pen, 2), GameText::SkipEntrance, Body(17.f), Pen.W - 60.f, Pen.H - 50.f, EAlign::Right, Cream(0.6f)); }
	}

	TSharedRef<SWidget> Build(AMenyActor& Menu)
	{
		const int32 Figure = MenyFigurer::GetSelected(&Menu);
		const FMenyFigur& Shown = MenyFigurer::All()[Figure];
		const EHordeElement Element = MenyFigurer::GetElement(UHordeSelection::Get(&Menu), Figure);
		FInngangTekst Words;
		Words.Name = Shown.Name;
		if (!Shown.Name.Split(TEXT(" "), &Words.Short, nullptr)) { Words.Short = Shown.Name; }
		Words.Short = Words.Short.ToUpper();
		Words.Tagline = Shown.Tagline;
		if (!Shown.bUndecided) { Words.Element = MenyFigurer::GetElementName(Element); }
		Words.Tint = Shown.bUndecided ? Gold() : MenyFigurer::GetTint(Element);
		return SNew(SMenyTegning).Draw([Owner = TWeakObjectPtr<AMenyActor>(&Menu), Words](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			// Siden toner ut etter at runden har begynt, og da er inngangen over.
			if (!Owner.IsValid() || Owner->GetFlow().GetSide() != EMenyside::Entering) { return; }
			const FVector2f Size = Geometry.GetLocalSize();
			DrawEntrance(FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade }, Words, Owner->GetEntrance());
		});
	}

	static const TMeldt<FMenyTillegg> EntrancePart(FMenyTillegg{ .Id = TEXT("entrance"), .Side = EMenyside::Entering, .Build = &Build });
}
