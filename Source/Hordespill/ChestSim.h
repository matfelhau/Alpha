#pragma once

#include "CoreMinimal.h"
#include "Fiender/EnemyKinds.h"
#include "Math/RandomStream.h"

/** Kistene fra bossene. Tallene er forslag. */
namespace ChestRules
{
	/** Sjansen for tre og for fem powerups. Resten gir en. */
	inline constexpr float Three = 0.25f;
	inline constexpr float Five = 0.05f;
	/** Avstanden fra midten av spilleren til midten av kisten. */
	inline constexpr float OpenDistance = 240.f;
	/** Kisten faller ned foerst, og kan ikke aapnes foer den har landet. */
	inline constexpr float LandTime = 0.8f;
	inline constexpr float EdgeMargin = 220.f;

	// Skjermen, i sekunder.
	inline constexpr float FirstCard = 0.55f;
	inline constexpr float CardPause = 0.22f;
	/** Ekstra venting foer det beste kortet. */
	inline constexpr float BestPause = 0.35f;
	inline constexpr float CardTime = 0.35f;

	/** Sjansen for 4 og 5 stjerner paa hvert kort. Round er 0 for den foerste bossen i runden. */
	inline constexpr float GetFourStars(int32 Round) { return 0.20f + 0.05f * static_cast<float>(Round < 4 ? Round : 4); }
	inline constexpr float GetFiveStars(int32 Round) { return 0.05f + 0.05f * static_cast<float>(Round < 4 ? Round : 4); }
	/** Det samme i hele prosent, til skjermen. */
	inline int32 GetPercent(int32 Round, int32 Stars)
	{
		const int32 Middle = FMath::RoundToInt32(GetFourStars(Round) * 100.f);
		const int32 Top = FMath::RoundToInt32(GetFiveStars(Round) * 100.f);
		return Stars == 5 ? Top : Stars == 4 ? Middle : 100 - Middle - Top;
	}

	/** Tegneplassen vokser fire kister om gangen, og krymper aldri. */
	inline constexpr int32 GetDrawRoom(int32 Room, int32 Chests) { return Chests <= Room ? Room : (Chests + 3) / 4 * 4; }
}

struct FHordeChest
{
	FVector2f Position = FVector2f(0.f, 0.f);
	EHordeKind Boss = EHordeKind::Count;
	float Age = 0.f;
	/** Hvilken boss i runden den kom fra. 0 er den foerste. */
	int32 Round = 0;
};

/** Kistene paa bakken. Ren C++, saa den kan testes alene. XY i cm. */
class HORDESPILL_API FChestSim
{
public:
	explicit FChestSim(int32 Seed = 1) { Reset(Seed); }

	/** Fjerner alle kistene. */
	void Reset(int32 Seed);
	/** Der bossen doede, men aldri saa langt ute at den ikke kan naas. */
	void Drop(const FVector2f& Position, EHordeKind Boss);
	void Step(float DeltaSeconds);
	/** Aapner og fjerner en kiste spilleren staar ved. false hvis det ikke er noen. */
	bool TryOpen(const FVector2f& Player, int32& OutCount, FHordeChest& OutChest);
	/** 1, 3 eller 5. */
	int32 RollCount();
	const TArray<FHordeChest>& GetChests() const { return Chests; }

	/** Rekkefoelgen kortene staar i fra venstre: flest stjerner i midten, og faerre utover. Svaret er plasser i Stars. */
	static TArray<int32> Arrange(const TArray<int32>& Stars);
	/** Naar kortet paa denne plassen fra venstre vises, i sekunder. Ytterst foerst og det i midten sist. */
	static float GetCardTime(int32 Place, int32 Num);
	/** Naar alt er vist. */
	static float GetShowTime(int32 Num) { return GetCardTime(Num / 2, Num) + ChestRules::CardTime; }

private:
	TArray<FHordeChest> Chests;
	int32 Dropped = 0;
	FRandomStream Random;
};
