#pragma once

#include "CoreMinimal.h"

/** Tidene for det som skjer med kortene uten at spilleren gjoer noe. Sekunder. */
namespace KortTider
{
	/** En powerup har naadd toppen. */
	inline constexpr float Maxed = 1.8f;
	/** De fem ruterne fylles en etter en. */
	inline constexpr float MaxedFirst = 0.25f;
	inline constexpr float MaxedBetween = 0.13f;
	/** Et kort med 5 stjerner snus. */
	inline constexpr float Reveal = 1.9f;
	inline constexpr float RevealTurn = 0.4f;
	inline constexpr float RevealTurned = 0.8f;
	inline constexpr float RevealBetween = 0.12f;
	/** Trykket som valgte kortet, skal ikke ogsaa hoppe over. */
	inline constexpr float NoSkip = 0.25f;
}

/** Et oeyeblikk som gaar av seg selv, og som kan hoppes over. Ren logikk, saa det kan testes. */
class FKortOeyeblikk
{
public:
	void Start(float InLength) { Length = InLength; Time = 0.f; }
	void Stop() { Length = 0.f; }
	bool IsOn() const { return Length > 0.f; }
	float GetTime() const { return Time; }
	/** true i det oeyeblikket det er ferdig. */
	bool Tick(float DeltaSeconds)
	{
		if (!IsOn()) { return false; }
		Time += DeltaSeconds;
		if (Time < Length) { return false; }
		Stop();
		return true;
	}
	/** Ferdig ved neste Tick. */
	void Skip() { if (IsOn() && Time >= KortTider::NoSkip) { Time = Length; } }
	/** 0..1 for noe som begynner ved From og er ferdig ved To. 1 naar oeyeblikket er over. */
	float GetPart(float From, float To) const { return IsOn() ? FMath::Clamp((Time - From) / (To - From), 0.f, 1.f) : 1.f; }

private:
	float Length = 0.f;
	float Time = 0.f;
};
