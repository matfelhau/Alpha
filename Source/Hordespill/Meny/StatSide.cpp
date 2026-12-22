#include "StatSide.h"

#include "../GameText.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "RundeTegning.h"

using namespace MenyStil;
using RundeTegning::EAlign;
using RundeTegning::FPen;
using RundeTegning::Put;

double StatSide::GetPlace(int32 Column)
{
	// Fra punkter paa skjermen til cm i verdenen. 40 grader er synsfeltet til kameraet i menyen.
	const double Unit = Shot.X * FMath::Tan(FMath::DegreesToRadians(20.0)) / 960.0;
	return (FirstColumn + ColumnStep * Column - 960.0) * Unit;
}

const TCHAR* StatSide::GetName(EHordeStat Stat)
{
	switch (Stat)
	{
	case EHordeStat::Health: return GameText::Health;
	case EHordeStat::Attack: return GameText::Attack;
	case EHordeStat::AttackSpeed: return GameText::AttackSpeed;
	case EHordeStat::Reach: return GameText::Reach;
	case EHordeStat::MoveSpeed: return GameText::MoveSpeed;
	case EHordeStat::CritChance: return GameText::CritChance;
	case EHordeStat::CritDamage: return GameText::CritDamage;
	default: return TEXT("");
	}
}

FName StatSide::GetIcon(EHordeStat Stat)
{
	switch (Stat)
	{
	case EHordeStat::Health: return TEXT("Vitality");
	case EHordeStat::Attack: return TEXT("Power");
	case EHordeStat::AttackSpeed: return TEXT("Tempo");
	case EHordeStat::Reach: return TEXT("Reach");
	case EHordeStat::MoveSpeed: return TEXT("Swift");
	case EHordeStat::CritChance: return TEXT("CritChance");
	case EHordeStat::CritDamage: return TEXT("CritDamage");
	default: return NAME_None;
	}
}

FString StatSide::Format(EHordeStat Stat, float Value)
{
	switch (Stat)
	{
	case EHordeStat::AttackSpeed: return FString::Printf(TEXT("%.2f"), Value) + GameText::UnitPerSecond;
	case EHordeStat::Reach: return FString::Printf(TEXT("%.1f"), Value) + GameText::UnitMeters;
	case EHordeStat::MoveSpeed: return FString::Printf(TEXT("%.1f"), Value) + GameText::UnitSpeed;
	case EHordeStat::CritChance:
	case EHordeStat::CritDamage: return GameText::Percent(FMath::RoundToInt32(Value * 100.f));
	default: return FString::FromInt(FMath::RoundToInt32(Value));
	}
}

FString StatSide::FormatWeapon(const FHordeStatLine& Line)
{
	if (FMath::IsNearlyZero(Line.Weapon, 0.005f)) { return FString(); }
	return (Line.Weapon > 0.f ? TEXT("+") : TEXT("-")) + Format(Line.Stat, FMath::Abs(Line.Weapon));
}

TArray<int32> StatSide::GetComparable()
{
	TArray<int32> List;
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	for (int32 Index = 0; Index < Figures.Num(); ++Index) { if (!Figures[Index].bUndecided) { List.Add(Index); } }
	return List;
}

TArray<int32> StatSide::GetColumns(const TArray<int32>& Comparable, int32 Marked)
{
	const int32 Place = FMath::Max(Comparable.Find(Marked), 0);
	const int32 First = FMath::Clamp(Place - 1, 0, FMath::Max(0, Comparable.Num() - NumColumns));
	TArray<int32> Columns;
	for (int32 Index = First; Index < FMath::Min(First + NumColumns, Comparable.Num()); ++Index) { Columns.Add(Comparable[Index]); }
	return Columns;
}

int32 StatSide::Step(const TArray<int32>& Comparable, int32 Marked, int32 Direction)
{
	if (Comparable.Num() == 0 || Direction == 0) { return Marked; }
	const int32 Place = Comparable.Find(Marked);
	if (Place == INDEX_NONE) { return Comparable[0]; }
	return Comparable[(Place + (Direction > 0 ? 1 : -1) + Comparable.Num()) % Comparable.Num()];
}

TArray<FHordeStatLine> StatSide::Read(UHordeSelection* Selection, int32 Figure)
{
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	const FHordeCharacter* Character = Figures.IsValidIndex(Figure) ? UHordeRoster::Get().Find(Figures[Figure].Id) : nullptr;
	if (!Character) { return {}; }
	return CharacterStats::Read(*Character, MenyFigurer::GetElement(Selection, Figure), MenyFigurer::GetEquipped(Selection, Figure).Stats);
}

void StatSide::DrawStats(const FPen& Pen, const TArray<FHordeStatLine>& Lines, const FString& Weapon)
{
	constexpr float Height = 58.f;
	const float Right = Pen.W;
	bool bWeapon = false;
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		const FHordeStatLine& Line = Lines[Index];
		const float Y = Height * (Index + 0.5f);
		DrawUpgrade(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(24.f, Y), 23.f, GetIcon(Line.Stat), Gold(Pen.Fade));
		Put(Pen, GetName(Line.Stat), Body(19.f), 66.f, Y, EAlign::Left, Cream(0.9f));
		Put(Pen, Format(Line.Stat, Line.GetTotal()), Body(21.f, EWeight::SemiBold), Right, Y, EAlign::Right, Cream());
		const FString Extra = FormatWeapon(Line);
		if (!Extra.IsEmpty())
		{
			bWeapon = true;
			Put(Pen, Extra, Body(17.f), Right - 118.f, Y, EAlign::Right, Gold());
		}
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(66.f, Y + Height * 0.5f), FVector2f(Right - 66.f, 1.f), Gold(0.35f * Pen.Fade), Gold(0.05f * Pen.Fade), true);
	}
	if (bWeapon) { Put(Pen, GameText::StatFrom(Weapon), Body(16.f), Right, Height * Lines.Num() + 22.f, EAlign::Right, Gold(0.9f)); }
}

void StatSide::DrawCompare(const FPen& Pen, UHordeSelection* Selection, int32 Marked)
{
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	const TArray<int32> Comparable = GetComparable();
	const TArray<int32> Columns = GetColumns(Comparable, Marked);
	constexpr float Top = 600.f;
	// Moerkt bak tallene, og litt oeverst for tittelen. Figurene staar fritt i midten.
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, 220.f), Ink(0.7f * Pen.Fade), Ink(0.f), false);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Top - 140.f), FVector2f(Pen.W, 140.f), Ink(0.f), Ink(0.9f * Pen.Fade), false);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Top), FVector2f(Pen.W, Pen.H - Top), Ink(0.9f * Pen.Fade));
	Put(Pen, GameText::Compare, Heading(48.f, 40), 100.f, 88.f, EAlign::Left, Cream());
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(107.f, 142.f), 7.f, Gold(Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(122.f, 141.f), FVector2f(240.f, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);

	// Strekene maales mot den beste av alle, ogsaa de som ikke vises, saa de ikke endrer seg naar man blar.
	float Best[static_cast<int32>(EHordeStat::Count)] = {};
	TMap<int32, TArray<FHordeStatLine>> All;
	for (const int32 Figure : Comparable)
	{
		const TArray<FHordeStatLine>& Lines = All.Add(Figure, Read(Selection, Figure));
		for (const FHordeStatLine& Line : Lines) { Best[static_cast<int32>(Line.Stat)] = FMath::Max(Best[static_cast<int32>(Line.Stat)], Line.GetTotal()); }
	}
	for (int32 Column = 0; Column < Columns.Num(); ++Column)
	{
		const int32 Figure = Columns[Column];
		const float Middle = FirstColumn + ColumnStep * Column;
		const float Left = Middle - ColumnWidth * 0.5f;
		const float Right = Left + ColumnWidth;
		const EHordeElement Element = MenyFigurer::GetElement(Selection, Figure);
		const FLinearColor Tint = MenyFigurer::GetTint(Element);
		const bool bMarked = Figure == Marked;
		if (bMarked)
		{
			DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left - 24.f, Top - 4.f), FVector2f(ColumnWidth + 48.f, 380.f), Gold(0.16f * Pen.Fade), Gold(0.02f * Pen.Fade), false);
			DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left - 24.f, Top - 4.f), FVector2f(ColumnWidth + 48.f, 1.5f), Gold(0.9f * Pen.Fade));
		}
		DrawElement(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 26.f, Top + 38.f), 26.f, MenyFigurer::GetElementName(Element), Tint.CopyWithNewOpacity(Pen.Fade));
		Put(Pen, Figures[Figure].Name, Heading(33.f, 20), Left + 66.f, Top + 38.f, EAlign::Left, bMarked ? Gold() : Cream());
		if (Selection && Selection->GetSelected().Id == Figures[Figure].Id) { Put(Pen, GameText::Selected, Body(14.f, EWeight::Medium), Right, Top + 40.f, EAlign::Right, Gold(0.9f)); }
		float Y = Top + 88.f;
		for (int32 Index = 0; Index < static_cast<int32>(EHordeStat::Count); ++Index, Y += RowHeight)
		{
			const EHordeStat Stat = static_cast<EHordeStat>(Index);
			const FHordeStatLine* Line = CharacterStats::Find(All[Figure], Stat);
			if (!Line) { continue; }
			const float Total = Line->GetTotal();
			const bool bBest = Total >= Best[Index] - KINDA_SMALL_NUMBER;
			Put(Pen, GetName(Stat), Body(16.f), Left, Y, EAlign::Left, Cream(bBest ? 1.f : 0.8f));
			Put(Pen, Format(Stat, Total), Body(17.5f, EWeight::SemiBold), Right, Y, EAlign::Right, bBest ? Tint : Cream());
			const float Share = Best[Index] > 0.f ? FMath::Clamp(Total / Best[Index], 0.f, 1.f) : 0.f;
			DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Y + 14.f), FVector2f(ColumnWidth, 3.f), Cream(0.15f * Pen.Fade));
			DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Left, Y + 14.f), FVector2f(ColumnWidth * Share, 3.f), (bBest ? Tint : Cream(0.65f)).CopyWithNewOpacity((bBest ? 1.f : 0.65f) * Pen.Fade));
		}
	}
}
