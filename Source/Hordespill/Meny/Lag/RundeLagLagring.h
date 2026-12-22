#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "RundeLagLagring.generated.h"

/** Delene av skjermen under runden som kan slaas av. */
enum class ERundedel : uint8 { KillStreak, Countdown, PickupFeed, Minimap, Callouts, Rings, QuietHud, Reactions, BigPull, NearMiss, Count };

/** Hvilke deler spilleren vil ha. Egen seksjon i GameUserSettings.ini, saa resten av innstillingene ikke roeres. */
UCLASS(Config = GameUserSettings)
class HORDESPILL_API URundeLagLagring : public UObject
{
	GENERATED_BODY()

public:
	static constexpr int32 Num = static_cast<int32>(ERundedel::Count);

	static URundeLagLagring& Get();
	/** Navnet i Settings, paa engelsk. */
	static const TCHAR* GetName(ERundedel Part);
	bool IsOn(ERundedel Part) const;
	/** Gjelder med en gang. Lagres foerst med Save. */
	void Set(ERundedel Part, bool bOn);
	void Save() { SaveConfig(); }

private:
	UPROPERTY(Config) bool bKillStreak = true;
	UPROPERTY(Config) bool bCountdown = true;
	UPROPERTY(Config) bool bPickupFeed = true;
	UPROPERTY(Config) bool bMinimap = true;
	UPROPERTY(Config) bool bCallouts = true;
	UPROPERTY(Config) bool bRings = true;
	UPROPERTY(Config) bool bQuietHud = true;
	UPROPERTY(Config) bool bReactions = true;
	UPROPERTY(Config) bool bBigPull = true;
	UPROPERTY(Config) bool bNearMiss = true;
};
