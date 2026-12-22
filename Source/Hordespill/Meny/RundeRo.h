#pragma once

#include "CoreMinimal.h"

/** Livet hun nettopp har faatt: den groenne delen av livslinja, og tallet ved figuren. */
class HORDESPILL_API FRundeHeling
{
public:
	/** Saa lenge tallet staar etter siste paafyll. Flere paa rad slaas sammen. */
	static constexpr float Life = 1.2f;
	/** Den groenne delen staar stille saa lenge foer den fylles. */
	static constexpr float Hold = 0.35f;
	/** Saa lang tid hele livslinja bruker paa aa fylles. */
	static constexpr float FillSeconds = 4.f;

	/** Hver rute mens hun lever. */
	void Update(float Health, float MaxHealth, float DeltaSeconds);
	/** Livet foer den groenne delen. Aldri over livet hun har. */
	float GetSettled() const { return Settled; }
	/** I hele tall. */
	int32 GetAmount() const { return FMath::RoundToInt32(Amount); }
	/** 0..1. Alltid 0 for det som ikke blir et helt tall. */
	float GetShown() const;
	/** Hvor langt tallet har steget, 0..1. */
	float GetRise() const { return FMath::Clamp(Age / Life, 0.f, 1.f); }

private:
	float Last = -1.f;
	float Settled = 0.f;
	float Amount = 0.f;
	float Age = Life;
};

/** Toner tallene og linjene ut naar ingen er i naerheten, og henter dem fram naar kampen starter. */
class HORDESPILL_API FRundeRo
{
public:
	/** En fiende innenfor dette er en kamp, i cm. */
	static constexpr float Range = 1000.f;
	/** Saa lenge det maa vaere rolig foerst. */
	static constexpr float Wait = 2.5f;
	static constexpr float OutSeconds = 0.8f;
	static constexpr float InSeconds = 0.15f;

	/** bWanted er valget i Settings. */
	void Update(bool bFight, bool bWanted, float DeltaSeconds);
	/** Hvor synlig skjermen er, 0..1. */
	float GetShown() const { return Shown; }

private:
	float Calm = 0.f;
	float Shown = 1.f;
};

namespace RundeExp
{
	/** Linja begynner aa lyse naar saa mye er fylt. */
	inline constexpr float NearFrom = 0.75f;
	/** 0 til den er naer, saa jevnt opp til 1 ved nytt nivaa. */
	HORDESPILL_API float GetNear(float Fraction);
}
