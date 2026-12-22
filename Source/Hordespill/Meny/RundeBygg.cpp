#include "RundeBygg.h"

#include "../CrushedRules.h"
#include "../EchoRules.h"
#include "../ElementEffects.h"
#include "../GameText.h"
#include "../HordespillTypes.h"
#include "../InkedRules.h"
#include "../PickupSim.h"
#include "../ScrapSim.h"
#include "../SoakedRules.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "RundeResultat.h"
#include "RundeTegning.h"

using namespace MenyStil;

TArray<FRundeByggrad> RundeBygg::GetRows(const FUpgradeFactors& Factors, TFunctionRef<int32(EHordeUpgrade)> GetTaken, EHordeElement Element, const FHordeCharacterStats& Character)
{
	TArray<FRundeByggrad> Rows;
	auto Add = [&](EHordeUpgrade Card, const TCHAR* Icon, const TCHAR* Name, float Factor) -> FRundeByggrad&
	{
		FRundeByggrad& Row = Rows.AddDefaulted_GetRef();
		Row.Icon = Icon;
		Row.Name = Name;
		Row.Factor = Factor;
		Row.Level = GetTaken(Card);
		Row.MaxLevel = FUpgradeSim::GetMaxLevel(Card);
		return Row;
	};
	auto Measure = [](FRundeByggrad& Row, float Base, int32 Decimals, const TCHAR* Unit)
	{
		auto Number = [Decimals](float Value) { return Decimals > 0 ? FString::Printf(TEXT("%.1f"), Value) : FString::FromInt(FMath::RoundToInt32(Value)); };
		Row.Before = Number(Base);
		Row.Now = Number(Base * Row.Factor) + Unit;
	};
	Add(EHordeUpgrade::Power, TEXT("Power"), GameText::Attack, Factors.Damage);
	Add(EHordeUpgrade::Tempo, TEXT("Tempo"), GameText::AttackSpeed, Factors.AttackSpeed);
	Add(EHordeUpgrade::Reach, TEXT("Reach"), GameText::Reach, Factors.Area);
	FRundeByggrad& Potency = Add(EHordeUpgrade::Potency, TEXT("Potency"), MenyFigurer::GetEffectName(Element), Factors.EffectStrength);
	Potency.bElement = true;
	switch (Element)
	{
	case EHordeElement::Sound: Measure(Potency, ElementEffects::WaveDamage, 0, TEXT("")); break;
	case EHordeElement::Bloom: Measure(Potency, ElementEffects::RootTime, 1, GameText::UnitSeconds); break;
	case EHordeElement::Water:
		Measure(Potency, 100.f * SoakedRules::Slow, 0, GameText::UnitPercent);
		// Vann har et tak, og tallet skal ikke love mer enn det.
		Potency.Now = FString::FromInt(FMath::RoundToInt32(100.f * FMath::Min(SoakedRules::Slow * Potency.Factor, SoakedRules::MaxSlow))) + GameText::UnitPercent;
		break;
	case EHordeElement::Time: Measure(Potency, 100.f * EchoRules::Share, 0, GameText::UnitPercent); break;
	case EHordeElement::Gravity: Measure(Potency, 100.f * CrushedRules::BonusPerNeighbour, 0, GameText::UnitPercent); break;
	case EHordeElement::Ink: Measure(Potency, 100.f * InkedRules::Share, 0, GameText::UnitPercent); break;
	case EHordeElement::Magnetism: Measure(Potency, MagnetRules::ScrapDamage, 0, TEXT("")); break;
	default: Measure(Potency, ElementEffects::BurnPerSecond, 1, GameText::UnitPerSecond); break;
	}
	Measure(Add(EHordeUpgrade::Swift, TEXT("Swift"), GameText::MoveSpeed, Factors.MoveSpeed / FMath::Max(Character.MoveSpeed, 0.01f)), Hordespill::PlayerSpeed / 100.f * Character.MoveSpeed, 1, GameText::UnitSpeed);
	Measure(Add(EHordeUpgrade::Vitality, TEXT("Vitality"), GameText::Health, Factors.MaxHealth / FMath::Max(Character.Health, 0.01f)), Hordespill::PlayerMaxHealth * Character.Health, 0, TEXT(""));
	Measure(Add(EHordeUpgrade::Magnet, TEXT("Magnet"), GameText::PickupRange, Factors.PickupRadius), FPickupRules().AttractRadius / 100.f, 1, GameText::UnitMeters);
	Rows.StableSort([](const FRundeByggrad& A, const FRundeByggrad& B) { return A.IsChanged() && !B.IsChanged(); });
	return Rows;
}

FString RundeBygg::PerSecond(double Damage, float Seconds)
{
	const double Rate = Seconds > 0.f ? Damage / Seconds : 0.0;
	return Rate < 9.95 ? FString::Printf(TEXT("%.1f"), Rate) : RundeTekst::Grouped(FMath::RoundToInt32(Rate));
}

void RundeBygg::Draw(const RundeTegning::FPen& Pen, const FRundeResultat& Result)
{
	using namespace RundeTegning;
	constexpr float Width = 700.f;
	const float Left = Pen.W - 820.f;
	const float Right = Left + Width;
	const FLinearColor Tint = MenyFigurer::GetTint(Result.Element);

	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Left - 260.f, 0.f), FVector2f(220.f, Pen.H), Ink(0.f), Ink(0.93f * Pen.Fade), true);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Left - 40.f, 0.f), FVector2f(Pen.W - Left + 40.f, Pen.H), Ink(0.93f * Pen.Fade));

	Put(Pen, GameText::YourBuild, Body(16.f, EWeight::Medium), Left + 2.f, 74.f, EAlign::Left, Gold());
	Put(Pen, Result.BuildName, Heading(37.f, 40), Left, 118.f, EAlign::Left, Cream());
	const FString Status = FString::Printf(TEXT("%s   %s   %s %s"), *RundeTekst::Clock(Result.Time), *GameText::LevelNumber(Result.Level), *RundeTekst::Grouped(Result.Kills), GameText::KillsAfter);
	Put(Pen, Status, Body(17.f), Right, 124.f, EAlign::Right, Cream(0.85f));
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 6.f, 172.f), 6.f, Gold(Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 20.f, 171.f), FVector2f(Width - 20.f, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);

	constexpr float Height = 68.f;
	float Y = 226.f;
	for (const FRundeByggrad& Row : Result.Build)
	{
		const bool bChanged = Row.IsChanged();
		const float Light = bChanged ? 1.f : 0.55f;
		const bool bMaxed = Row.MaxLevel > 0 && Row.Level >= Row.MaxLevel;
		const FLinearColor Color = Row.bElement && !bMaxed ? Tint : Gold();
		DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 30.f, Y), 28.f, Row.Icon, Color.CopyWithNewOpacity(Light * Pen.Fade), bMaxed ? 1.f : 0.f);
		Put(Pen, Row.Name, Body(18.f), Left + 82.f, Row.Level > 0 ? Y - 12.f : Y, EAlign::Left, Cream(Light));
		for (int32 Pip = 0; Row.Level > 0 && Pip < Row.MaxLevel; ++Pip)
		{
			const FVector2f Center(Left + 90.f + 21.f * Pip, Y + 16.f);
			if (Pip < Row.Level) { DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, 5.f, Color.CopyWithNewOpacity(Pen.Fade)); }
			DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, 7.f, Color.CopyWithNewOpacity(0.6f * Pen.Fade), 1.2f);
		}
		const bool bMeasured = !Row.Now.IsEmpty();
		if (bChanged) { Put(Pen, GameText::Bonus(Row.Factor), Body(19.5f, EWeight::SemiBold), bMeasured ? Right - 236.f : Right, Y, EAlign::Right, Color); }
		if (bMeasured)
		{
			Put(Pen, Row.Now, Body(19.5f, EWeight::SemiBold), Right, Y, EAlign::Right, Cream(Light));
			if (bChanged)
			{
				Put(Pen, Row.Before, Body(16.5f), Right - 146.f, Y, EAlign::Right, Cream(0.65f));
				Stroke(Pen, { FVector2f(Right - 132.f, Y - 6.f), FVector2f(Right - 126.f, Y), FVector2f(Right - 132.f, Y + 6.f) }, Gold(0.9f * Pen.Fade), 1.8f);
			}
		}
		Y += Height;
		DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left + 82.f, Y - Height * 0.5f), FVector2f(Width - 82.f, 1.f), Gold(0.3f * Pen.Fade), Gold(0.05f * Pen.Fade), true);
	}

	if (Result.Damage.Num() == 0) { return; }
	constexpr float Top = 742.f;
	Put(Pen, GameText::DamageThisRun, Heading(21.f, 30), Left, Top, EAlign::Left, Gold());
	Put(Pen, GameText::PerSecond, Body(15.f), Right, Top + 2.f, EAlign::Right, Cream(0.75f));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Top + 28.f), FVector2f(Width, 1.5f), Gold(0.5f * Pen.Fade), Gold(0.08f * Pen.Fade), true);
	for (int32 Index = 0; Index < Result.Damage.Num(); ++Index)
	{
		const FRundeAndel& Share = Result.Damage[Index];
		const float Line = Top + 58.f + 50.f * Index;
		Put(Pen, Share.Name, Body(16.5f), Left, Line, EAlign::Left, Cream());
		Put(Pen, GameText::Percent(Share.Percent), Body(16.5f), Right - 110.f, Line, EAlign::Right, Cream(0.75f));
		Put(Pen, PerSecond(Share.Amount, Result.Time), Body(16.5f, EWeight::SemiBold), Right, Line, EAlign::Right, Cream());
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Line + 19.f), FVector2f(Width, 4.f), Cream(0.13f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Left, Line + 19.f), FVector2f(Width * Share.Percent / 100.f, 4.f), Tint.CopyWithNewOpacity(Pen.Fade));
	}
}
