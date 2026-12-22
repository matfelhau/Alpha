#include "../HordeGameMode.h"
#include "../HordeRoster.h"
#include "../Upgrades/HordeUpgrades.h"
#include "KortTegning.h"
#include "MenyActor.h"
#include "MenyMelding.h"
#include "RundeTegning.h"
#include "SMenyTegning.h"

/** Ruten med hva som mangler til neste Fusion, i pausen og paa kortskjermen. */
namespace
{
	TSharedRef<SWidget> BuildPath(AMenyActor& Menu, bool bRight)
	{
		return SNew(SMenyTegning).Draw([Owner = TWeakObjectPtr<AMenyActor>(&Menu), bRight](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			const AHordeGameMode* GameMode = Owner.IsValid() ? AHordeGameMode::Get(Owner.Get()) : nullptr;
			const UHordeUpgrades* Upgrades = GameMode ? GameMode->GetUpgrades() : nullptr;
			if (!Upgrades || Owner->GetMaxed().IsOn() || Owner->GetReveal().IsOn()) { return; }
			// Fusion-skjermen viser det samme, og stoerre.
			if (bRight && !Owner->IsFusionHidden() && Owner->GetOffer().ContainsByPredicate([](const FMenyKort& Card) { return Card.bFusion; })) { return; }
			const FFusionPath Path = Upgrades->GetFusionPath();
			const FHordeWeapon* Weapon = Path.Recipe ? UHordeRoster::Get().FindWeapon(Path.Recipe->Weapon) : nullptr;
			if (!Weapon) { return; }
			const FMenyKort Card = UHordeUpgrades::MakeCard(Path.Recipe->Needs, EHordeElement::Fire, Path.Level);
			const FVector2f Size = Geometry.GetLocalSize();
			const FVector2f Place = bRight ? FVector2f(Size.X - 500.f, 40.f) : FVector2f(130.f, Size.Y - 226.f);
			KortTegning::DrawFusionPath(RundeTegning::FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade }, Path, Card.Icon, Card.Name, Weapon->Hold, Place, Owner->GetSideTime());
		});
	}

	const TMeldt<FMenyTillegg> PausePath(FMenyTillegg{ .Id = TEXT("fusion-path-pause"), .Side = EMenyside::Paused, .Build = [](AMenyActor& Menu) { return BuildPath(Menu, false); } });
	const TMeldt<FMenyTillegg> CardPath(FMenyTillegg{ .Id = TEXT("fusion-path-cards"), .Side = EMenyside::Upgrade, .Build = [](AMenyActor& Menu) { return BuildPath(Menu, true); } });
}
