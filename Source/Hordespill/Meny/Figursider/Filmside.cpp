#include "Filmside.h"

#include "Evnefilm.h"
#include "SideTegning.h"
#include "SideTekst.h"

using namespace MenyStil;
using namespace SideTegning;

namespace
{
	/** Arket med bilder fra spillet: 6 bortover og 5 nedover, spilt av paa Evnefilm::Length sekunder. */
	constexpr int32 SheetColumns = 6;
	constexpr int32 SheetRows = 5;
	constexpr float Left = 100.f;
	constexpr float Top = 240.f;
	constexpr float RowStep = 200.f;
	const FVector2f Row(680.f, 176.f);
	const FVector2f Screen(840.f, 240.f);
	const FVector2f ScreenSize(980.f, 576.f);

}

void FFilmside::Show(int32 Index)
{
	if (!Abilities.IsValidIndex(Index) || Index == Shown) { return; }
	Shown = Index;
	Time = 0.f;
}

void FFilmside::Tick(float DeltaSeconds)
{
	FFigurside::Tick(DeltaSeconds);
	Time = FMath::Fmod(Time + DeltaSeconds, Evnefilm::Length);
}

void FFilmside::Draw(const RundeTegning::FPen& Pen) const
{
	using RundeTegning::Put;
	const FLinearColor Tint = Figure.Element.IsEmpty() ? Gold() : Figure.Tint;
	DrawTitle(Pen, Figure.Name, Gold());
	DrawKeys(Pen, { TEXT("W / S"), SideTekst::Select, TEXT("Esc"), SideTekst::Back });
	for (int32 Index = 0; Index < Abilities.Num(); ++Index)
	{
		const FFilmevne& Ability = Abilities[Index];
		const FVector2f Place(Left, Top + RowStep * Index);
		const float Middle = Place.Y + Row.Y * 0.5f;
		DrawPanel(Pen, Place, Row, Index == Shown ? 0.85f : IsHovered(0, Index) ? 0.4f : 0.f, Tint);
		DrawSign(Above(Pen, 3), SideTegning::GetAbilityIcon(Ability.Id), FVector2f(Place.X + 100.f, Middle), 68.f, Tint, Index == Shown);
		Put(Pen, Ability.Name, Heading(28.5f, 20), Place.X + 200.f, Ability.bReady ? Middle : Middle - 18.f, EAlign::Left, Cream());
		if (!Ability.bReady) { Put(Pen, SideTekst::InDevelopment, Body(16.5f), Place.X + 200.f, Middle + 28.f, EAlign::Left, Cream(0.6f)); }
	}
	if (!Abilities.IsValidIndex(Shown)) { return; }
	const FFilmevne& Now = Abilities[Shown];
	if (const FSlateBrush* Film = SideBilder::FindFilm(Now.Id, Figure.Element))
	{
		const int32 Cell = FMath::Clamp(FMath::FloorToInt32(Time / Evnefilm::Length * SheetColumns * SheetRows), 0, SheetColumns * SheetRows - 1);
		DrawCell(Pen, *Film, Cell, SheetColumns, SheetRows, Screen, ScreenSize);
	}
	else if (Evnefilm::Knows(Now.Id)) { Evnefilm::Draw(Pen, Now.Id, Time, Screen, ScreenSize, Tint); }
	else { DrawPanel(Pen, Screen, ScreenSize, 0.f, Tint); }
	DrawFrame(Above(Pen, 44), Screen, ScreenSize, 2.5f, Tint);
	DrawBar(Pen, Screen + FVector2f(0.f, ScreenSize.Y + 14.f), FVector2f(ScreenSize.X, 10.f), Time / Evnefilm::Length, Tint);
	const int32 Lines = PutLines(Pen, Now.Text, Body(19.f), Screen.X, 870.f, ScreenSize.X, 34.f, EAlign::Left, Cream());
	float X = Screen.X;
	for (const FEvnetall& Number : Now.Numbers)
	{
		X += Put(Pen, Number.Name, Body(18.f), X, 884.f + 34.f * Lines, EAlign::Left, Cream(0.7f)) + 10.f;
		X += Put(Pen, Number.Value, Body(18.f, EWeight::SemiBold), X, 884.f + 34.f * Lines, EAlign::Left, Tint) + 40.f;
	}
}

TArray<FSidefelt> FFilmside::GetFields() const
{
	TArray<FSidefelt> Fields;
	for (int32 Index = 0; Index < Abilities.Num(); ++Index) { Fields.Add({ FVector2f(Left, Top + RowStep * Index), Row, 0, Index }); }
	return Fields;
}

bool FFilmside::Key(ESidetast Pressed)
{
	const int32 Step = Pressed == ESidetast::Up || Pressed == ESidetast::Left ? -1 : Pressed == ESidetast::Down || Pressed == ESidetast::Right ? 1 : 0;
	if (Step == 0) { return false; }
	Show(FMath::Clamp(Shown + Step, 0, FMath::Max(0, Abilities.Num() - 1)));
	return true;
}
