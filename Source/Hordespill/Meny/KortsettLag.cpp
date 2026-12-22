#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../Upgrades/HordeUpgrades.h"
#include "HudLag.h"
#include "MenyActor.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "SMenyTegning.h"

using namespace MenyStil;

/** Card Sets: rutene ved kortvalget, og beskjeden naar et sett blir fullt. */
namespace
{
	const TCHAR* GetSetName(EHordeSet Set)
	{
		return Set == EHordeSet::Attack ? GameText::SetAttack : Set == EHordeSet::Speed ? GameText::SetSpeed : GameText::SetLife;
	}

	FString GetSetText(EHordeSet Set)
	{
		auto Percent = [](float Factor) { return FMath::RoundToInt32((Factor - 1.f) * 100.f); };
		switch (Set)
		{
		case EHordeSet::Attack: return GameText::SetAttackGives(Percent(SetRules::Damage));
		case EHordeSet::Speed: return GameText::SetSpeedGives(Percent(SetRules::AttackSpeed));
		default: return GameText::SetLifeGives(Percent(SetRules::MaxHealth));
		}
	}

	FLinearColor GetSetTint(EHordeSet Set)
	{
		return FLinearColor(Set == EHordeSet::Attack ? FColor(0xFF, 0x8A, 0x4C) : Set == EHordeSet::Speed ? FColor(0x74, 0xA6, 0xFF) : FColor(0x8F, 0xE8, 0x8A));
	}

	FName GetSetIcon(EHordeSet Set)
	{
		return Set == EHordeSet::Attack ? TEXT("Power") : Set == EHordeSet::Speed ? TEXT("Swift") : TEXT("Vitality");
	}

	void DrawSetFrame(const RundeTegning::FPen& Pen, const FVector2f& Place, const FVector2f& Size, const FLinearColor& Edge)
	{
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place, Size, Edge);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place + FVector2f(1.5f, 1.5f), Size - FVector2f(3.f, 3.f), Ink(0.94f * Pen.Fade));
	}

	void DrawSet(const RundeTegning::FPen& Pen, const FCardSets& Sets, EHordeSet Set, const FVector2f& Place)
	{
		using namespace RundeTegning;
		const FVector2f Size(150.f, 176.f);
		const bool bDone = Sets.IsDone(Set);
		const FLinearColor Tint = GetSetTint(Set);
		DrawSetFrame(Pen, Place, Size, Tint.CopyWithNewOpacity((bDone ? 1.f : 0.35f) * Pen.Fade));
		if (bDone) { DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, Place + FVector2f(1.5f, 1.5f), FVector2f(Size.X - 3.f, 90.f), Tint.CopyWithNewOpacity(0.4f * Pen.Fade), Tint.CopyWithNewOpacity(0.f), false); }
		const float Middle = Place.X + Size.X * 0.5f;
		DrawUpgrade(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Middle, Place.Y + 46.f), 34.f, GetSetIcon(Set), Tint.CopyWithNewOpacity(Pen.Fade));
		const FPen Words{ Pen.Out, Pen.Layer + 5, Pen.Geometry, Pen.W, Pen.H, Pen.Fade };
		Put(Words, GetSetName(Set), Heading(21.f, 20), Middle, Place.Y + 98.f, EAlign::Center, Cream());
		for (int32 Pip = 0; Pip < SetRules::Need; ++Pip)
		{
			const FVector2f Center(Middle + 26.f * (Pip - 1), Place.Y + 126.f);
			if (Pip < Sets.GetCount(Set)) { DrawDiamond(Pen.Out, Pen.Layer + 5, Pen.Geometry, Center, 9.f, Tint.CopyWithNewOpacity(Pen.Fade)); }
			else { DrawDiamondLine(Pen.Out, Pen.Layer + 5, Pen.Geometry, Center, 9.f, Tint.CopyWithNewOpacity(0.8f * Pen.Fade), 1.5f); }
		}
		Put(Words, bDone ? GetSetText(Set) : GameText::MoreToGo(SetRules::Need - Sets.GetCount(Set)), Body(14.5f, bDone ? EWeight::SemiBold : EWeight::Regular), Middle, Place.Y + 154.f, EAlign::Center, bDone ? Tint : Cream(0.85f));
	}

	TSharedRef<SWidget> BuildSets(AMenyActor& Menu)
	{
		return SNew(SMenyTegning).Draw([Owner = TWeakObjectPtr<AMenyActor>(&Menu)](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			const AHordeGameMode* GameMode = Owner.IsValid() ? AHordeGameMode::Get(Owner.Get()) : nullptr;
			const UHordeUpgrades* Upgrades = GameMode ? GameMode->GetUpgrades() : nullptr;
			if (!Upgrades || Owner->GetMaxed().IsOn() || Owner->GetReveal().IsOn()) { return; }
			// Fusion-skjermen dekker alt.
			if (!Owner->IsFusionHidden() && Owner->GetOffer().ContainsByPredicate([](const FMenyKort& Card) { return Card.bFusion; })) { return; }
			const FVector2f Size = Geometry.GetLocalSize();
			const RundeTegning::FPen Pen{ Out, Layer, Geometry, Size.X, Size.Y, Fade };
			for (int32 Index = 0; Index < SetRules::Num; ++Index) { DrawSet(Pen, Upgrades->GetSets(), static_cast<EHordeSet>(Index), FVector2f(40.f + 162.f * Index, 40.f)); }
		});
	}

	/** Beskjeden under runden. */
	class FKortsettLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			Left = FMath::Max(0.f, Left - Source.DeltaSeconds);
			const UHordeUpgrades* Upgrades = Source.GameMode.GetUpgrades();
			const int32 Done = Upgrades ? Upgrades->GetSets().GetNumDone() : 0;
			if (Done > Seen)
			{
				Set = Upgrades->GetSets().GetLatest();
				Left = ShowSeconds;
			}
			// Ny runde starter paa null igjen.
			else if (Done < Seen) { Left = 0.f; }
			Seen = Done;
		}

		virtual void Draw(const RundeTegning::FPen& Pen, const FRundeVisning& View) const override
		{
			if (Left <= 0.f) { return; }
			using namespace RundeTegning;
			const float Shown = FMath::Min(1.f, FMath::Min(Left / 0.4f, (ShowSeconds - Left) / 0.2f));
			const FPen Soft{ Pen.Out, Pen.Layer, Pen.Geometry, Pen.W, Pen.H, Pen.Fade * Shown };
			const FLinearColor Tint = GetSetTint(Set);
			// Under ruten til Auto Pick.
			const FVector2f Place(40.f - 20.f * (1.f - Shown), 246.f);
			DrawSetFrame(Soft, Place, FVector2f(330.f, 84.f), Tint.CopyWithNewOpacity(0.9f * Soft.Fade));
			DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, Place + FVector2f(46.f, 42.f), 32.f, GetSetIcon(Set), Tint.CopyWithNewOpacity(Soft.Fade));
			const FPen Words{ Pen.Out, Pen.Layer + 3, Pen.Geometry, Pen.W, Pen.H, Soft.Fade };
			Put(Words, GameText::SetComplete(GetSetName(Set)), Heading(20.f, 10), Place.X + 92.f, Place.Y + 30.f, EAlign::Left, Cream());
			Put(Words, GetSetText(Set), Body(16.f, EWeight::SemiBold), Place.X + 92.f, Place.Y + 58.f, EAlign::Left, Tint);
		}

	private:
		static constexpr float ShowSeconds = 3.f;

		EHordeSet Set = EHordeSet::Attack;
		int32 Seen = 0;
		float Left = 0.f;
	};

	const TMeldt<FMenyTillegg> SetRow(FMenyTillegg{ .Id = TEXT("card-sets"), .Side = EMenyside::Upgrade, .Build = [](AMenyActor& Menu) { return BuildSets(Menu); } });
	const TMeldt<FRundeLag> SetLayer(FRundeLag{ .Id = TEXT("card-set-done"), .Order = 41, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FKortsettLag>(); } });
}
