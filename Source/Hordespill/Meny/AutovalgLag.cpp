#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../Upgrades/HordeUpgrades.h"
#include "HudLag.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyStil.h"

using namespace MenyStil;

/** Viser kortet Auto Pick tok, mens runden gaar videre. */
class FAutovalgLag : public IRundeLag
{
public:
	virtual void Read(const FRundeLagKilde& Source) override
	{
		Left = FMath::Max(0.f, Left - Source.DeltaSeconds);
		const UHordeUpgrades* Upgrades = Source.GameMode.GetUpgrades();
		if (!Upgrades || Upgrades->GetAutoPicks() == Seen) { return; }
		Seen = Upgrades->GetAutoPicks();
		if (Seen == 0) { return; }
		Card = Upgrades->GetAutoPicked();
		Left = ShowSeconds;
	}

	virtual void Draw(const RundeTegning::FPen& Pen, const FRundeVisning& View) const override
	{
		if (Left <= 0.f) { return; }
		using namespace RundeTegning;
		const float Shown = FMath::Min(1.f, FMath::Min(Left / 0.4f, (ShowSeconds - Left) / 0.2f));
		const float Fade = Pen.Fade * Shown;
		const FPen Soft{ Pen.Out, Pen.Layer + 2, Pen.Geometry, Pen.W, Pen.H, Fade };
		// Under raden med powerups.
		const FVector2f Place(40.f - 20.f * (1.f - Shown), 150.f);
		const FVector2f Size(330.f, 84.f);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place, Size, (Card.Stars > 0 ? Rarity(Card.Stars) : Gold()).CopyWithNewOpacity(0.8f * Fade));
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place + FVector2f(1.5f, 1.5f), Size - FVector2f(3.f, 3.f), Ink(0.95f * Fade));
		const FVector2f Icon = Place + FVector2f(46.f, 42.f);
		if (Card.Element.IsSet()) { DrawElement(Pen.Out, Pen.Layer + 2, Pen.Geometry, Icon, 32.f, MenyFigurer::GetElementName(*Card.Element), MenyFigurer::GetTint(*Card.Element).CopyWithNewOpacity(Fade)); }
		else { DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, Icon, 32.f, Card.Icon, Gold(Fade)); }
		Put(Soft, GameText::PickedForYou, Body(14.f, EWeight::SemiBold), Place.X + 92.f, Place.Y + 24.f, EAlign::Left, Gold());
		const bool bLevels = Card.MaxLevel > 1;
		Put(Soft, bLevels ? FString::Printf(TEXT("%s  %s"), *Card.Name, *GameText::LevelNumber(Card.Level + Card.Gain)) : Card.Name, Heading(21.f, 10), Place.X + 92.f, Place.Y + 54.f, EAlign::Left, Cream());
	}

private:
	static constexpr float ShowSeconds = 2.6f;

	FMenyKort Card;
	int32 Seen = 0;
	float Left = 0.f;
};

namespace
{
	const TMeldt<FRundeLag> AutoPickLayer(FRundeLag{ .Id = TEXT("auto-pick"), .Order = 40, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FAutovalgLag>(); } });
}
