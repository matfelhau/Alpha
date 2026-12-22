#pragma once

#include "CoreMinimal.h"

/** Det som vises foer tallene paa resultatet. */
enum class ERundeScene : uint8
{
	/** Ny lengste runde. */
	Record,
	/** Starlight fra runden. */
	Count,
	/** Det spilleren fikk for foerste gang. */
	Unlocked,
	None
};

/** Stjernene som faller ned i en haug, en bunke av gangen. Ren logikk, saa den kan testes. */
class HORDESPILL_API FStjernehaug
{
public:
	/** Saa mange tegnes, uansett hvor mye runden ga. */
	static constexpr int32 MaxStars = 90;
	static constexpr float FallSeconds = 0.55f;
	/** Haugen staar litt foer resultatet kommer. */
	static constexpr float RestSeconds = 1.1f;

	struct FStar
	{
		/** Plassen i haugen: X er -1 til 1 over hele bredden, og Y er 0 paa bakken og 1 paa toppen. */
		FVector2f Place = FVector2f(0.f, 0.f);
		float Start = 0.f;
		float Turn = 0.f;
	};

	/**
	 * Hver boss avslutter en bunke, med det som var tjent siden den forrige. Resten av runden blir den siste.
	 * Bossene gir ikke noe ekstra: summen er alltid Reward.
	 */
	static TArray<int32> GetBunches(int32 Reward, float Seconds, const TArray<float>& BossTimes);

	void Start(const TArray<int32>& Bunches);
	const TArray<FStar>& GetStars() const { return Stars; }
	/** Tallet paa skjermen. Vokser naar stjernene lander, og slutter paa hele summen. */
	int32 GetCounted(float Time) const;
	float GetLength() const { return Length; }

private:
	TArray<FStar> Stars;
	/** Det som er talt naar hver stjerne har landet. */
	TArray<int32> Counted;
	int32 Total = 0;
	float Length = 0.f;
};

/** Rekkefoelgen paa det som vises, og tiden. Ett trykk gaar rett til resultatet. */
class HORDESPILL_API FRundeShow
{
public:
	static constexpr float RecordSeconds = 3.2f;
	static constexpr float UnlockedSeconds = 3.8f;
	/** Saa lenge teller ikke trykk, for spilleren kan holde paa med en evne da runden sluttet. */
	static constexpr float DeafSeconds = 0.35f;

	/** Bare en runde som slo en tidligere rekord. Den foerste runden har ingenting aa slaa. */
	static bool IsRecord(float Seconds, float Before) { return Before > 0.f && FMath::FloorToInt32(Seconds) > FMath::FloorToInt32(Before); }

	void Start(bool bRecord, const TArray<int32>& Bunches, bool bUnlocked);
	void Tick(float DeltaSeconds);
	/** true naar trykket ble brukt opp her. */
	bool Press();
	bool IsOn() const { return Scene != ERundeScene::None; }
	ERundeScene GetScene() const { return Scene; }
	/** Sekunder ut i det som vises. */
	float GetTime() const { return Time; }
	/** 0..1: toner inn og ut. */
	float GetShown() const;
	/** 1 til det siste som vises, toner ut. Teppet over resultatet, saa tallene ikke blinker fram foer eller imellom. */
	float GetCover() const;
	const FStjernehaug& GetStars() const { return Stars; }

private:
	float GetLength() const { return Scene == ERundeScene::Record ? RecordSeconds : Scene == ERundeScene::Count ? Stars.GetLength() : UnlockedSeconds; }
	/** Det neste som har noe aa vise. */
	ERundeScene FindNext(ERundeScene After) const;

	ERundeScene Scene = ERundeScene::None;
	FStjernehaug Stars;
	bool bRecordWanted = false;
	bool bUnlockedWanted = false;
	float Time = 0.f;
	float Total = 0.f;
};
