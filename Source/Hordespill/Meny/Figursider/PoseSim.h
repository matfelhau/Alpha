#pragma once

#include "CoreMinimal.h"
#include "../../FigurHvile.h"
#include "BondSim.h"

namespace PoseRules
{
	/** Ready, til spilleren velger noe annet. */
	inline constexpr int32 Default = 1;
	/**
	 * Klippet posituren spiller mellom rundene av Idle, som plass i UHordeRoster::GetIdleActs.
	 * Calm staar bare rolig, Ready har det foerste klippet og Playful det andre.
	 */
	constexpr int32 GetClip(int32 Pose) { return Pose <= 0 || Pose >= BondRules::NumPoses ? FFigurHvile::Idle : Pose - 1; }
}

/** Posituren spilleren har valgt til hver figur. */
class HORDESPILL_API FPoseValg
{
public:
	int32 Get(FName Figure) const;
	/** false uten aa endre noe naar posituren er laast eller ikke finnes. */
	bool Choose(FName Figure, int32 Pose, int32 RunsPlayed);

private:
	TMap<FName, int32> Chosen;
};
