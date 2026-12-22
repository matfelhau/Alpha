#include "FirstSteps.h"

void FFirstSteps::Start(int32 InDone)
{
	*this = FFirstSteps();
	Done = InDone;
}

bool FFirstSteps::IsReached(EFirstStep Which, const FFirstStepsInput& Input)
{
	switch (Which)
	{
	case EFirstStep::Move: return Input.Moved >= MoveDistance;
	case EFirstStep::Collect: return Input.Exp > 0;
	case EFirstStep::PickCard: return Input.Cards > 0;
	case EFirstStep::UseAbility: return Input.Abilities > 0;
	default: return false;
	}
}

bool FFirstSteps::Update(float DeltaSeconds, const FFirstStepsInput& Input)
{
	constexpr int32 Num = static_cast<int32>(EFirstStep::Count);
	bAbility = Input.bHasAbility;
	const int32 Before = Done;
	// Det spilleren finner ut av selv, trenger ikke noe hint senere.
	for (int32 Index = 0; Index < Num; ++Index) { if (IsReached(static_cast<EFirstStep>(Index), Input)) { Done |= 1 << Index; } }

	if (Step == EFirstStep::Count)
	{
		Gap -= DeltaSeconds;
		if (Gap <= 0.f)
		{
			for (int32 Index = 0; Index < Num; ++Index)
			{
				const EFirstStep Next = static_cast<EFirstStep>(Index);
				if (IsMarked(Next) || (Next == EFirstStep::UseAbility && !bAbility)) { continue; }
				Step = Next;
				DoneTime = -1.f;
				Shown = 0.f;
				break;
			}
		}
	}
	else if (DoneTime < 0.f)
	{
		Shown = FMath::Min(1.f, Shown + DeltaSeconds / FadeSeconds);
		if (IsMarked(Step)) { DoneTime = 0.f; }
	}
	else
	{
		DoneTime += DeltaSeconds;
		Shown = FMath::Clamp((DoneSeconds - DoneTime) / FadeSeconds, 0.f, Shown);
		if (DoneTime >= DoneSeconds)
		{
			Step = EFirstStep::Count;
			Shown = 0.f;
			Gap = GapSeconds;
		}
	}
	return Done != Before;
}
