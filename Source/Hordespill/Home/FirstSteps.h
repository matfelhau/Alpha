#pragma once

#include "CoreMinimal.h"

/** Hintene i den foerste runden, i rekkefoelgen de vises. Rekkefoelgen er lagret som biter, saa nye legges sist. */
enum class EFirstStep : uint8 { Move, Collect, PickCard, UseAbility, Count };

/** Det spilleren har gjort saa langt i runden. */
struct FFirstStepsInput
{
	/** Hvor langt spilleren har gaatt, i cm. */
	float Moved = 0.f;
	/** EXP som er plukket opp. */
	int32 Exp = 0;
	/** Kort som er valgt. */
	int32 Cards = 0;
	/** Antall ganger en evne med egen tast er brukt. */
	int32 Abilities = 0;
	/** Figuren har en evne med egen tast. */
	bool bHasAbility = false;
};

/** Ett hint om gangen. Det forsvinner naar det er gjort, og kommer aldri igjen. */
class HORDESPILL_API FFirstSteps
{
public:
	static constexpr float MoveDistance = 350.f;
	/** Haken staar saa lenge, og saa er det tomt litt foer neste hint. */
	static constexpr float DoneSeconds = 1.2f;
	static constexpr float GapSeconds = 1.f;
	static constexpr float FadeSeconds = 0.25f;

	/** Done er FHomeBook::Steps. */
	void Start(int32 InDone);
	/** true naar et hint er gjort, og GetDone skal lagres. */
	bool Update(float DeltaSeconds, const FFirstStepsInput& Input);

	/** Count naar det ikke er noe hint. */
	EFirstStep GetStep() const { return Step; }
	bool IsStepDone() const { return DoneTime >= 0.f; }
	/** 0..1 */
	float GetShown() const { return Shown; }
	int32 GetDone() const { return Done; }
	/** Alt er gjort, og ingenting vises. */
	bool IsFinished() const { constexpr int32 All = (1 << static_cast<int32>(EFirstStep::Count)) - 1; return Step == EFirstStep::Count && (Done & All) == All; }
	/** 1 av 4. Uten evner er det tre. */
	int32 GetNumber() const { return static_cast<int32>(Step) + 1; }
	int32 GetTotal() const { return bAbility ? 4 : 3; }

private:
	static bool IsReached(EFirstStep Which, const FFirstStepsInput& Input);
	bool IsMarked(EFirstStep Which) const { return (Done >> static_cast<int32>(Which)) & 1; }

	EFirstStep Step = EFirstStep::Count;
	int32 Done = 0;
	/** Under null = ikke gjort ennaa. */
	float DoneTime = -1.f;
	float Gap = 0.f;
	float Shown = 0.f;
	bool bAbility = false;
};
