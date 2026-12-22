#include "Vaapenside.h"

#include "SideTegning.h"
#include "SideTekst.h"

using namespace MenyStil;
using namespace SideTegning;

namespace
{
	constexpr float Left = 100.f;
	constexpr float Top = 206.f;
	constexpr float Height = 600.f;
	constexpr float Gap = 20.f;
	constexpr float Width = 1720.f;
	constexpr int32 MostShown = 7;
	const FVector2f ButtonPlace(1540.f, 856.f);
	const FVector2f ButtonSize(280.f, 74.f);
	const FVector2f InspectPlace(1540.f, 944.f);
}

void FVaapenside::Sort(TArray<FStativvaapen>& Weapons)
{
	Weapons.Sort([](const FStativvaapen& A, const FStativvaapen& B)
	{
		if (A.Order != B.Order) { return A.Order < B.Order; }
		if (A.Owner.IsEmpty() != B.Owner.IsEmpty()) { return !A.Owner.IsEmpty(); }
		if (A.Stars != B.Stars) { return A.Stars > B.Stars; }
		return A.Name < B.Name;
	});
}

FVaapenside::FVaapenside(const FString& InFigure, const TArray<FStativvaapen>& InWeapons, TFunction<bool(FName)> InEquip, TFunction<void(const FStativvaapen&)> InInspect)
	: Figure(InFigure), Weapons(InWeapons), OnEquip(MoveTemp(InEquip)), OnInspect(MoveTemp(InInspect))
{
	Sort(Weapons);
	Grid = { Weapons.Num(), FMath::Max(1, Weapons.Num()), FMath::Max(0, Weapons.IndexOfByPredicate([](const FStativvaapen& Weapon) { return Weapon.bEquipped; })) };
	ShowMarked();
}

float FVaapenside::GetStep() const { return Weapons.Num() <= MostShown - 1 ? 290.f : (Width + Gap) / MostShown; }

int32 FVaapenside::GetNumShown() const { return FMath::Min(Weapons.Num(), MostShown); }

float FVaapenside::GetX(int32 Index) const { return Left + GetStep() * (Index - First); }

void FVaapenside::ShowMarked()
{
	First = FMath::Clamp(First, Grid.Marked - GetNumShown() + 1, FMath::Max(0, Grid.Marked));
}

void FVaapenside::Scroll(float Steps) { First = FMath::Clamp(First + (Steps < 0.f ? 1 : -1), 0, FMath::Max(0, Weapons.Num() - GetNumShown())); }

bool FVaapenside::CanEquip() const
{
	const FStativvaapen* Weapon = GetMarked();
	return Weapon && Weapon->bOwned && Weapon->bUsable && !Weapon->bEquipped;
}

bool FVaapenside::CanInspect() const
{
	const FStativvaapen* Weapon = GetMarked();
	return Weapon && Weapon->bOwned && OnInspect;
}

void FVaapenside::MarkWeapon(FName Weapon)
{
	const int32 Index = Weapons.IndexOfByPredicate([Weapon](const FStativvaapen& Each) { return Each.Id == Weapon; });
	if (Index == INDEX_NONE) { return; }
	Grid.Marked = Index;
	ShowMarked();
}

void FVaapenside::EquipMarked()
{
	if (!CanEquip() || !OnEquip(Weapons[Grid.Marked].Id)) { return; }
	for (int32 Index = 0; Index < Weapons.Num(); ++Index) { Weapons[Index].bEquipped = Index == Grid.Marked; }
}

void FVaapenside::Draw(const RundeTegning::FPen& Pen) const
{
	using RundeTegning::Put;
	DrawTitle(Pen, SideTekst::Weapons, Gold());
	const FVector2f Size(GetStep() - Gap, Height);
	for (int32 Index = 0; Index < Weapons.Num(); ++Index)
	{
		if (!IsShown(Index)) { continue; }
		const FStativvaapen& Weapon = Weapons[Index];
		const FVector2f Place(GetX(Index), Top);
		const float Middle = Place.X + Size.X * 0.5f;
		const bool bMarked = Index == Grid.Marked;
		const float Lit = Weapon.bOwned ? 1.f : 0.45f;
		DrawPanel(Pen, Place, Size, bMarked ? 0.75f : IsHovered(Card, Index) ? 0.4f : 0.f, Gold());
		if (Weapon.bOwned) { DrawGlow(Above(Pen, 3), FVector2f(Middle, Top + 230.f), FVector2f(Size.X * 0.5f, 230.f), Rarity(Weapon.Stars, 0.62f)); }
		if (const FSlateBrush* Picture = SideBilder::FindWeapon(Weapon.Id)) { DrawWhole(Above(Pen, 5), *Picture, FVector2f(Middle, Top + 232.f), FVector2f(Size.X - 24.f, 400.f), Weapon.bOwned ? 1.f : 0.f); }
		else { DrawSign(Above(Pen, 5), TEXT("None"), FVector2f(Middle, Top + 232.f), 72.f, Rarity(Weapon.Stars, Lit)); }
		const FPen Up = Above(Pen, 6);
		for (int32 Star = 0; Star < Weapon.Stars; ++Star)
		{
			DrawStar(Up.Out, Up.Layer, Up.Geometry, FVector2f(Middle + 32.f * (Star - 0.5f * (Weapon.Stars - 1)), Top + 474.f), 14.f, Rarity(Weapon.Stars, Lit * Pen.Fade));
		}
		Put(Up, Weapon.Name, Heading(22.5f, 10), Middle, Top + 522.f, EAlign::Center, Cream(Lit));
		if (!Weapon.Owner.IsEmpty())
		{
			float Tall = 0.f;
			const float Wide = RundeTegning::Measure(Weapon.Owner, Body(16.5f), Tall);
			DrawMark(Up, TEXT("Heart"), FVector2f(Middle - 0.5f * Wide - 10.f, Top + 562.f), 9.f, Gold(Lit), 2.f);
			Put(Up, Weapon.Owner, Body(16.5f), Middle + 12.f, Top + 562.f, EAlign::Center, Gold(Lit));
		}
		if (Weapon.bEquipped) { DrawMark(Up, TEXT("Check"), Place + FVector2f(Size.X - 32.f, 32.f), 13.f, Gold(), 3.5f); }
	}
	// Merker for alle vaapnene, saa man ser at det er flere til siden.
	for (int32 Index = 0; Weapons.Num() > GetNumShown() && Index < Weapons.Num(); ++Index)
	{
		DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(960.f + 26.f * (Index - 0.5f * (Weapons.Num() - 1)), 824.f), IsShown(Index) ? 7.f : 4.5f, Gold((IsShown(Index) ? 1.f : 0.45f) * Pen.Fade));
	}
	if (const FStativvaapen* Weapon = GetMarked())
	{
		const FString Line = !Weapon->bOwned ? FString(SideTekst::NotOwned) : Weapon->bEquipped ? SideTekst::InUseBy(Figure) : Weapon->Kind;
		Put(Pen, Weapon->Name, Heading(27.f, 20), Left, 856.f, EAlign::Left, Cream());
		float Tall = 0.f;
		Put(Pen, Line, Body(18.f), Left + RundeTegning::Measure(Weapon->Name, Heading(27.f, 20), Tall) + 24.f, 859.f, EAlign::Left, Gold());
		if (Weapon->bOwned) { PutLines(Pen, Weapon->Passive, Body(18.f), Left, 906.f, 1380.f, 32.f, EAlign::Left, Cream(0.85f)); }
	}
	if (CanEquip()) { DrawButton(Pen, SideTekst::Equip, ButtonPlace, ButtonSize, 27.f, IsHovered(Equip, 0)); }
	if (CanInspect()) { DrawButton(Pen, SideTekst::Inspect, InspectPlace, ButtonSize, 27.f, IsHovered(Inspect, 0)); }
	TArray<FString> Keys = { TEXT("A / D"), SideTekst::Select };
	if (CanEquip()) { Keys.Append({ TEXT("Enter"), SideTekst::Equip }); }
	if (CanInspect()) { Keys.Append({ TEXT("E"), SideTekst::Inspect }); }
	Keys.Append({ TEXT("Esc"), SideTekst::Back });
	DrawKeys(Pen, Keys);
}

TArray<FSidefelt> FVaapenside::GetFields() const
{
	TArray<FSidefelt> Fields;
	for (int32 Index = 0; Index < Weapons.Num(); ++Index) { if (IsShown(Index)) { Fields.Add({ FVector2f(GetX(Index), Top), FVector2f(GetStep() - Gap, Height), Card, Index }); } }
	if (CanEquip()) { Fields.Add({ ButtonPlace, ButtonSize, Equip, 0 }); }
	if (CanInspect()) { Fields.Add({ InspectPlace, ButtonSize, Inspect, 0 }); }
	return Fields;
}

void FVaapenside::Press(const FSidefelt& Field)
{
	if (Field.Action == Equip) { EquipMarked(); }
	else if (Field.Action == Inspect) { OnInspect(Weapons[Grid.Marked]); }
	else { Grid.Marked = Field.Index; }
}

bool FVaapenside::Key(ESidetast Pressed)
{
	if (Pressed == ESidetast::Confirm) { EquipMarked(); return true; }
	if (Pressed == ESidetast::Next && CanInspect()) { OnInspect(Weapons[Grid.Marked]); return true; }
	if (!Grid.Move(Pressed)) { return false; }
	ShowMarked();
	return true;
}
