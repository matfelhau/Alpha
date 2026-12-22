#pragma once

#include "CoreMinimal.h"
#include "PoseSim.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FigurPositur.generated.h"

struct FRecordBook;

/** Posituren til hver figur. Figurene leser den selv, saa den synes i alle menyene. Varer til spillet lukkes. */
UCLASS()
class HORDESPILL_API UFigurPositur : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** null uten et spill, f.eks. i tester. */
	static UFigurPositur* Get(const UObject* WorldContext);
	/** Klippet figuren skal spille, eller uten verdi naar det ikke finnes noe spill aa spoerre. */
	static TOptional<int32> GetClip(const UObject* WorldContext, FName Figure);

	int32 GetPose(FName Figure) const { return Choice.Get(Figure); }
	bool Choose(FName Figure, int32 Pose);

private:
	FPoseValg Choice;
};

/** Tallene om en figur fra rundene som er spilt. Samlet her, saa rekordene kobles til ett sted. */
namespace FigurTall
{
	int32 GetRuns(const FRecordBook& Records, FName Figure);
	/** 0 uten et spill, f.eks. i tester. */
	int32 GetRuns(const UObject* WorldContext, FName Figure);
	/** Lengste runde i sekunder. 0 = ingen. */
	float GetBestTime(const UObject* WorldContext);
}
