#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Templates/Function.h"

/** Alle tallene for ilden i gresset. */
namespace Meadow
{
	inline constexpr int32 GridSize = 64;
	/** Rutenettet er litt stoerre enn slagfeltet, og ytterste rad er alltid uten gress. */
	inline constexpr float CellSize = 100.f;
	inline constexpr float HalfSize = GridSize * CellSize * 0.5f;

	/** Saa lenge brenner en rute, og saa lenge er gresset borte foer det vokser fram igjen. */
	inline constexpr float BurnTime = 2.0f;
	/** Gresset er svidd saa fort, saa det er svart like bak flammene. */
	inline constexpr float CharTime = 0.9f;
	inline constexpr float AshTime = 10.f;
	inline constexpr float GrowTime = 4.f;
	/** Fra en rute tar fyr til naboene kan ta fyr. */
	inline constexpr float SpreadDelay = 0.45f;
	/** Store sirkler tar fyr innenfra og utover, cm per sekund, og noen ruter hoppes over saa kanten ikke blir en sirkel. */
	inline constexpr float RollSpeed = 900.f;
	inline constexpr float WideRadius = 200.f;
	inline constexpr float WideShare = 0.72f;
	/** Sjansen for hver nabo rett i vinden. Mot vinden er den mindre. */
	inline constexpr float SpreadChance = 0.85f;
	inline constexpr float SpreadAgainstWind = 0.3f;

	/** Tak paa ruter som brenner. Spredning stopper foer, saa nye treff alltid har plass. */
	inline constexpr int32 MaxBurning = 150;
	inline constexpr int32 MaxSpreading = 90;
}

/** En flamme som staar der ilden spiser seg videre. */
struct FMeadowFlame
{
	FVector2f Place = FVector2f(0.f, 0.f);
	/** Ut fra det som er brent, mot friskt gress. */
	FVector2f Out = FVector2f(1.f, 0.f);
	/** 0..1. */
	float Strength = 0.f;
	/** Den samme hele tiden flammen lever, saa den ikke skifter form. */
	int32 Seed = 0;
	bool bSmall = false;
};

/** Ren simulering av gress som brenner, sprer seg, blir aske og vokser fram igjen. Kjenner verken fiender eller tegning. */
class FMeadowSim
{
public:
	enum class EStage : uint8
	{
		/** Stien og utenfor slagfeltet. Stopper ilden. */
		Bare,
		Grass,
		Burning,
		Ash,
		Growing,
	};

	explicit FMeadowSim(int32 Seed = 1);

	/** Hvor det vokser gress. Alt settes tilbake. */
	void SetGrass(TFunctionRef<bool(const FVector2f& Position)> HasGrass);
	/** Alt gresset staar igjen. */
	void Reset(int32 Seed);
	void Step(float DeltaSeconds);
	/** Tenner gresset i sirkelen, og alltid ruten i midten. Heat er hvor mange ruter ilden kan spre seg videre. Gir antall nye ruter. */
	int32 Ignite(const FVector2f& Center, float Radius, int32 Heat);

	EStage GetStage(int32 Cell) const { return Cells[Cell].Stage; }
	bool IsBurning(const FVector2f& Position) const;
	int32 GetBurningCount() const { return BurningCount; }
	/** Rutene som brenner, er aske eller vokser. */
	const TArray<int32>& GetActive() const { return Active; }

	/** Hvor mye av gresset som er borte, 0..1. */
	float GetBurnt(int32 Cell) const;
	/** Hvor sterkt det brenner, 0..1. */
	float GetFlame(int32 Cell) const;
	/** Hvor gammel asken er, 0..1. 0 mens det brenner, og 1 naar gresset begynner aa vokse. */
	float GetAge(int32 Cell) const;
	/** Flammene naermere Near enn Reach, inntil Most. De staar langs kanten mot friskt gress, saa antallet foelger lengden paa fronten. */
	void GetFlames(const FVector2f& Near, float Reach, int32 Most, TArray<FMeadowFlame>& Out) const;

	/** INDEX_NONE utenfor rutenettet. */
	static int32 CellAt(const FVector2f& Position);
	static FVector2f CellCenter(int32 Cell);
	/** Avstand til strekket fra Start til Start + Way. */
	static float DistanceToLane(const FVector2f& Position, const FVector2f& Start, const FVector2f& Way);

private:
	struct FCell
	{
		float Time = 0.f;
		EStage Stage = EStage::Bare;
		uint8 Heat = 0;
		bool bSpread = false;
	};

	/** Delay er sekunder til flammene kommer. */
	bool Light(int32 Cell, int32 Heat, int32 Limit, float Delay = 0.f);
	void Spread(int32 Cell);
	/** Det er noe igjen aa brenne her, saa en flamme ved siden av er i fronten. */
	bool IsFresh(int32 Cell) const { return Cells[Cell].Stage == EStage::Grass || (Cells[Cell].Stage == EStage::Burning && Cells[Cell].Time <= 0.f); }

	TArray<FCell> Cells;
	TArray<int32> Active;
	FRandomStream Random;
	int32 BurningCount = 0;
};
