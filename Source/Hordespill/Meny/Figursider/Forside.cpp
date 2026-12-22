#include "Forside.h"

#include "SideTegning.h"
#include "SideTekst.h"

using namespace MenyStil;
using namespace SideTegning;

namespace
{
	constexpr float ArriveSeconds = 0.45f;
	/** Navnet er hoeyest saa stort, for korte navn. */
	constexpr float MostSize = 370.f;
	const FVector2f PlayPlace(1430.f, 816.f);
	const FVector2f PlaySize(400.f, 68.f);
	const FVector2f ArrowSize(110.f, 260.f);
	FVector2f GetArrowPlace(int32 Way) { return FVector2f(Way < 0 ? 0.f : 1920.f - ArrowSize.X, 400.f); }
	FLinearColor Shade(const FLinearColor& Color, float Strength) { return (Color * Strength).CopyWithNewOpacity(1.f); }
}

FForside::FForside(const TArray<FSidefigur>& InFigures, int32 InShown, TFunction<void(int32)> InShow, TFunction<void()> InPlay)
	: Figures(InFigures), Shown(Figures.IsValidIndex(InShown) ? InShown : 0), OnShow(MoveTemp(InShow)), OnPlay(MoveTemp(InPlay))
{
}

FForsidefarger FForside::GetColors(const FSidefigur& Figure)
{
	struct FKnown { const TCHAR* Id; FColor Left; FColor Right; };
	// Fargene er hentet fra haaret og klaerne.
	static const FKnown Known[] = {
		{ TEXT("aurora"), FColor(0x2F, 0x63, 0xC8), FColor(0xD9, 0xE2, 0xF5) },
		{ TEXT("lyric"), FColor(0xC2, 0x2E, 0x7E), FColor(0xF2, 0xC8, 0x3A) },
		{ TEXT("juniper"), FColor(0x1E, 0x5E, 0x4A), FColor(0xF2, 0x9C, 0x7E) },
		{ TEXT("tamsin"), FColor(0x8E, 0x24, 0x2C), FColor(0xF0, 0x8A, 0x3C) },
		{ TEXT("clementine"), FColor(0xD6, 0x5A, 0x4C), FColor(0xF3, 0xD9, 0x9B) },
		{ TEXT("isolde"), FColor(0x2F, 0x4C, 0x9E), FColor(0xB9, 0xCF, 0xF2) },
		{ TEXT("sable"), FColor(0x4B, 0x2A, 0x6E), FColor(0xC0, 0x9A, 0xE0) },
		{ TEXT("odette"), FColor(0xA3, 0x1C, 0x2A), FColor(0xE9, 0xE4, 0xDC) },
	};
	for (const FKnown& Each : Known) { if (Figure.Id == Each.Id) { return { FLinearColor(Each.Left), FLinearColor(Each.Right) }; } }
	return { Shade(Figure.Tint, 0.35f), FMath::Lerp(Figure.Tint, FLinearColor::White, 0.35f).CopyWithNewOpacity(1.f) };
}

float FForside::GetNameSize(const FString& Name, float Width)
{
	float Tall = 0.f;
	const float Wide = RundeTegning::Measure(Name, Heading(100.f, 0), Tall);
	return Wide > 0.f ? FMath::Min(MostSize, 100.f * Width / Wide) : MostSize;
}

float FForside::GetArrival() const
{
	const float Left = 1.f - FMath::Clamp(Since / ArriveSeconds, 0.f, 1.f);
	return 1.f - Left * Left * Left;
}

void FForside::Tick(float DeltaSeconds)
{
	FFigurside::Tick(DeltaSeconds);
	Since += DeltaSeconds;
}

void FForside::DrawBehind(const RundeTegning::FPen& Pen) const
{
	if (!Figures.IsValidIndex(Shown)) { return; }
	const FForsidefarger Colors = GetColors(Figures[Shown]);
	const FLinearColor Dark = Shade(Colors.Left, 0.42f);
	DrawShape(Pen, { FVector2f(0.f, 0.f), FVector2f(Pen.W, 0.f), FVector2f(Pen.W, Pen.H), FVector2f(0.f, Pen.H) }, { Dark, Colors.Left, Colors.Left, Dark });
	// Skraakanten glir inn med figuren.
	const float Edge = Pen.W * 0.5f + 400.f * (1.f - GetArrival());
	const float Lean = Pen.H * 0.21f;
	const FLinearColor Far = Shade(Colors.Right, 0.86f);
	DrawShape(Above(Pen, 1), { FVector2f(Edge + 2.f * Lean, 0.f), FVector2f(Pen.W, 0.f), FVector2f(Pen.W, Pen.H), FVector2f(Edge - Lean, Pen.H) }, { Colors.Right, Far, Far, Colors.Right });
}

void FForside::Draw(const RundeTegning::FPen& Pen) const
{
	using RundeTegning::Put;
	if (!Figures.IsValidIndex(Shown)) { return; }
	const FSidefigur& Figure = Figures[Shown];
	const float Arrival = GetArrival();
	const float Away = (1.f - Arrival) * Way;
	const FString Big = Figure.GetShortName().ToUpper();
	Put(Pen, Big, Heading(GetNameSize(Big, 1660.f), 0), 960.f - 160.f * Away, 560.f, EAlign::Center, Ink(0.95f * Arrival), false);

	const FPen Lower = Above(Pen, 5);
	if (const FSlateBrush* Picture = SideBilder::FindCutout(Figure.Id))
	{
		const FVector2f Center(960.f + 240.f * Away, 540.f);
		DrawWhole(Lower, *Picture, Center + FVector2f(18.f, 14.f), FVector2f(1500.f, 1060.f), 0.f, 0.35f * Arrival);
		DrawWhole(Above(Pen, 6), *Picture, Center, FVector2f(1500.f, 1060.f), 1.f, Arrival);
	}
	else if (const FSlateBrush* Portrait = SideBilder::FindPortrait(Figure.Id, true))
	{
		const FVector2f Place(650.f + 240.f * Away, 110.f);
		DrawPicture(Lower, *Portrait, Place, FVector2f(620.f, 760.f), FVector2f(0.5f, 0.4f), 1.f, Arrival);
		DrawFrame(Above(Pen, 6), Place, FVector2f(620.f, 760.f), 4.f, Ink(Arrival));
	}
	else if (!Figure.Element.IsEmpty()) { DrawElementSign(Lower, Figure.Element, FVector2f(960.f + 240.f * Away, 470.f), 250.f, Figure.Tint, true); }

	const FPen Up = Above(Pen, 12);
	// Bredere enn siden, saa det ogsaa rekker over i brede vinduer.
	DrawGradient(Up.Out, Up.Layer, Up.Geometry, FVector2f(-1000.f, 830.f), FVector2f(3920.f, 110.f), Ink(0.f), Ink(0.93f * Pen.Fade), false);
	DrawBox(Up.Out, Up.Layer, Up.Geometry, FVector2f(-1000.f, 940.f), FVector2f(3920.f, 600.f), Ink(0.93f * Pen.Fade));
	const FPen Top = Above(Pen, 14);
	Put(Top, Figure.Name, Heading(45.f, 30), 98.f, 946.f, EAlign::Left, Cream());
	if (!Figure.Element.IsEmpty())
	{
		float Tall = 0.f;
		const float Wide = RundeTegning::Measure(Figure.Element, Heading(33.f, 20), Tall);
		Put(Top, Figure.Element, Heading(33.f, 20), 1830.f, 962.f, EAlign::Right, Cream());
		DrawElementSign(Top, Figure.Element, FVector2f(1830.f - Wide - 74.f, 962.f), 48.f, Figure.Tint);
		DrawButton(Top, SideTekst::HowToPlay(Figure.GetShortName()), PlayPlace, PlaySize, 21.f, IsHovered(Play, 0));
	}
	if (Figures.Num() > 1)
	{
		for (const int32 Side : { -1, 1 })
		{
			const bool bHot = IsHovered(Move, Side);
			const FVector2f Center = GetArrowPlace(Side) + ArrowSize * 0.5f;
			DrawDiamond(Top.Out, Top.Layer, Top.Geometry, Center, bHot ? 42.f : 36.f, Ink(0.75f * Pen.Fade));
			DrawMark(Above(Top, 1), Side < 0 ? TEXT("Previous") : TEXT("Next"), Center, 13.f, bHot ? Gold() : Cream(), 3.f);
		}
		// Hvor langt man er kommet.
		for (int32 Index = 0; Index < Figures.Num(); ++Index)
		{
			DrawDiamond(Top.Out, Top.Layer, Top.Geometry, FVector2f(960.f + 26.f * (Index - 0.5f * (Figures.Num() - 1)), 1000.f), Index == Shown ? 8.f : 5.f, Gold((Index == Shown ? 1.f : 0.45f) * Pen.Fade));
		}
	}
	TArray<FString> Keys;
	if (Figures.Num() > 1) { Keys.Append({ TEXT("A / D"), SideTekst::NextFigure }); }
	if (!Figure.Element.IsEmpty()) { Keys.Append({ TEXT("Enter"), SideTekst::HowToPlay(Figure.GetShortName()) }); }
	Keys.Append({ TEXT("Esc"), SideTekst::Back });
	DrawKeys(Top, Keys);
}

TArray<FSidefelt> FForside::GetFields() const
{
	TArray<FSidefelt> Fields;
	if (Figures.Num() > 1) { for (const int32 Side : { -1, 1 }) { Fields.Add({ GetArrowPlace(Side), ArrowSize, Move, Side }); } }
	if (Figures.IsValidIndex(Shown) && !Figures[Shown].Element.IsEmpty()) { Fields.Add({ PlayPlace, PlaySize, Play, 0 }); }
	return Fields;
}

void FForside::Step(int32 Side)
{
	if (Figures.Num() < 2) { return; }
	Shown = (Shown + Side + Figures.Num()) % Figures.Num();
	Way = static_cast<float>(Side);
	Since = 0.f;
	OnShow(Shown);
}

void FForside::Press(const FSidefelt& Field)
{
	if (Field.Action == Play) { OnPlay(); }
	else { Step(Field.Index); }
}

bool FForside::Key(ESidetast Pressed)
{
	switch (Pressed)
	{
	case ESidetast::Left:
	case ESidetast::Previous: Step(-1); return true;
	case ESidetast::Right:
	case ESidetast::Next: Step(1); return true;
	case ESidetast::Confirm:
		// Uten element er evnene ikke bestemt, og da er det ingenting aa vise.
		if (Figures.IsValidIndex(Shown) && !Figures[Shown].Element.IsEmpty()) { OnPlay(); }
		return true;
	default: return false;
	}
}
