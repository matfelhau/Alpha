#pragma once

#include "CoreMinimal.h"
#include "RundeLogg.h"

namespace RundeTegning { struct FPen; }

/** Runden mot den beste tiden. Alt maales i hele sekunder, saa det alltid stemmer med klokken paa skjermen. */
namespace Rekordtid
{
	/** Best er den lengste runden foer denne. 0 = ingen rekord aa slaa. */
	HORDESPILL_API bool IsBeaten(float Time, float Best);
	/** Hele sekunder igjen til rekorden, eller 0 naar den er naadd. */
	HORDESPILL_API int32 GetMissing(float Time, float Best);

	/** Linja i resultatet: runden, rekorden og bossene. Punktene er 0..1 langs linja. */
	struct FLinje
	{
		float Run = 0.f;
		float Best = 0.f;
		struct FBoss
		{
			FString Name;
			float Time = 0.f;
			float At = 0.f;
			bool bDefeated = false;
		};
		TArray<FBoss> Bosses;
	};
	HORDESPILL_API FLinje MakeLine(float Time, float Best, const TArray<FRundeBosskamp>& Fights);
	/** Y er selve linja. Avstanden til rekorden staar over den, til hoeyre. */
	void Draw(const RundeTegning::FPen& Pen, const FVector2f& Place, float Width, float Time, float Best, const TArray<FRundeBosskamp>& Fights);
}

/** Beskjeden midt i runden naar rekorden blir slaatt. En gang per runde. */
struct HORDESPILL_API FRekordvarsel
{
	static constexpr float ShowSeconds = 3.5f;

	/** bBusy: et annet rop bruker plassen. Da venter beskjeden, og tiden dens staar stille. */
	void Update(float Time, float Best, float DeltaSeconds, bool bBusy);
	/** 0..1 */
	float GetShown() const { return Shown; }
	/** Rekorden som ble slaatt. */
	float GetBeaten() const { return Beaten; }

private:
	float LastTime = -1.f;
	float Beaten = 0.f;
	float Left = 0.f;
	float Shown = 0.f;
	bool bTold = false;
};
