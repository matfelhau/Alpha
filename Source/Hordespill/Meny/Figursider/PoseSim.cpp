#include "PoseSim.h"

int32 FPoseValg::Get(FName Figure) const
{
	const int32* Pose = Chosen.Find(Figure);
	return Pose ? *Pose : PoseRules::Default;
}

bool FPoseValg::Choose(FName Figure, int32 Pose, int32 RunsPlayed)
{
	if (Figure.IsNone() || Pose < 0 || Pose >= BondRules::NumPoses || !BondRules::IsOpen(EBondGift::Pose, Pose, RunsPlayed)) { return false; }
	Chosen.Add(Figure, Pose);
	return true;
}
