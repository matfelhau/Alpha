#pragma once

#include "CoreMinimal.h"
#include "../HordeSim.h"
#include "EnemyShotSim.h"

/** Alle tallene til de fire monstrene. Radius, liv og fart staar i EnemyKinds.h. cm og sekunder. */
namespace MonsterRules
{
	/** Kameraet ser kortest bakover (-X). Avstander den veien teller mer, saa ingen angriper utenfor bildet. */
	inline constexpr float BehindScale = 1.45f;

	// Skitter: flokken bukter seg fram, og gaar rett paa til slutt.
	inline constexpr float WeaveAngle = 0.7f;
	inline constexpr float WeaveRate = 4.f;
	inline constexpr float WeaveEnd = 250.f;

	// Thornback: stiller seg der spilleren er paa vei.
	inline constexpr float LeadTime = 1.3f;

	// Lancer: venter, sikter, stormer og puster ut.
	inline constexpr float LancerWait = 700.f;
	inline constexpr float LancerWaitSpread = 200.f;
	inline constexpr float LancerTooClose = 450.f;
	inline constexpr float LancerAimRange = 950.f;
	inline constexpr float LancerGiveUp = 1100.f;
	inline constexpr float LancerAimTime = 0.8f;
	/** Retningen er laast den siste biten, saa et steg til siden er nok. */
	inline constexpr float LancerLockTime = 0.25f;
	inline constexpr float LancerStormSpeed = 1000.f;
	/** Saa langt forbi der spilleren sto. */
	inline constexpr float LancerPast = 450.f;
	inline constexpr float LancerTiredTime = 1.2f;
	inline constexpr float LancerStormTouch = 2.2f;
	inline constexpr float LancerTiredHurt = 1.5f;
	/** Aldri flere som sikter samtidig, og aldri to som starter likt. */
	inline constexpr int32 LancerMaxAiming = 2;
	inline constexpr float LancerAimGap = 0.55f;

	// Lampwisp: kretser paa avstand og skyter en langsom kule.
	inline constexpr float WispNear = 600.f;
	inline constexpr float WispFar = 850.f;
	inline constexpr float WispShotRange = 950.f;
	inline constexpr float WispShotEvery = 3.f;
	inline constexpr float WispChargeTime = 0.7f;
	inline constexpr float WispShotGap = 0.15f;
	inline constexpr float WispWall = 250.f;
	inline constexpr float OrbSpeed = 330.f;
	inline constexpr float OrbDamage = 8.f;
	inline constexpr float OrbRadius = 24.f;
	inline constexpr float OrbLife = 4.5f;
}

/** Hjernen til de fire vanlige monstrene. Kjoeres en gang per bilde foer FHordeSim::Step. Bossene har sin egen. */
class FMonsterSim
{
public:
	void Reset();
	/** bChase = false: slipper styringen, saa alle vandrer som resten av horden. */
	void Step(float Dt, const FVector2f& Player, FHordeSim& Horde, FEnemyShotSim& Shots, bool bChase);

	// Til tegningen.
	static bool IsAiming(const FHordeEnemyState& State);
	static bool IsStorming(const FHordeEnemyState& State);
	static bool IsTired(const FHordeEnemyState& State);
	/** 0..1 mens en Lancer sikter eller en Lampwisp lader, ellers 0. 1 mens Lancer stormer. */
	static float GetCharge(const FHordeEnemyState& State);
	/** Avstanden til spilleren slik kameraet ser den. Offset er fienden minus spilleren. */
	static float SeenDistance(const FVector2f& Offset);

private:
	struct FView
	{
		FVector2f Position;
		/** Mot spilleren, lengde 1. */
		FVector2f Toward;
		float Distance;
		float Seen;
		float Speed;
		bool bRooted;
	};
	static void StepSkitter(FHordeEnemyState& State, const FView& View);
	void StepThornback(FHordeEnemyState& State, const FView& View, const FVector2f& Player) const;
	void StepLancer(float Dt, FHordeEnemyState& State, const FView& View, float ActualSpeed);
	void StepLampwisp(float Dt, FHordeEnemyState& State, const FView& View, FEnemyShotSim& Shots);

	FVector2f LastPlayer = FVector2f(0.f, 0.f);
	/** Jevnet ut over en kvart sekund. */
	FVector2f PlayerVelocity = FVector2f(0.f, 0.f);
	bool bHasLastPlayer = false;
	int32 NumAiming = 0;
	float AimPause = 0.f;
	float ShotPause = 0.f;
};
