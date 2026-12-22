#include "GrafikkSammenlign.h"

FGrafikkplan::EStep FGrafikkplan::Update(float DeltaSeconds)
{
	if (IsDone()) { return EStep::Wait; }
	if (Level != INDEX_NONE)
	{
		Time += DeltaSeconds;
		if (!bAsked)
		{
			if (Time <= SettleSeconds) { return EStep::Wait; }
			++Frames;
			// Den foerste ruten starter klokka.
			if (Frames == 1) { Time = SettleSeconds + UE_SMALL_NUMBER; }
			const float Measured = Time - SettleSeconds;
			if (Measured < MeasureSeconds) { return EStep::Wait; }
			Fps[Level] = FMath::RoundToInt32((Frames - 1) / Measured);
			bAsked = true;
			Time = 0.f;
			return EStep::TakeImage;
		}
		if (!bImage && Time < ImageSeconds) { return EStep::Wait; }
	}
	++Level;
	Time = 0.f;
	Frames = 0;
	bAsked = false;
	bImage = false;
	return IsDone() ? EStep::Finish : EStep::SetLevel;
}

void FGrafikkplan::AddImage()
{
	if (bAsked) { bImage = true; }
}

void FGrafikkvalg::Change(int32 Side, int32 Step)
{
	if (Step == 0) { return; }
	constexpr int32 Num = FGrafikkplan::NumLevels;
	const int32 Way = Step > 0 ? 1 : -1;
	do { Sides[Side] = (Sides[Side] + Way + Num) % Num; } while (Sides[Side] == Sides[1 - Side]);
}
