#include "FigurPositur.h"

#include "../../Shop/HordeProgress.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UFigurPositur* UFigurPositur::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return UGameInstance::GetSubsystem<UFigurPositur>(World ? World->GetGameInstance() : nullptr);
}

TOptional<int32> UFigurPositur::GetClip(const UObject* WorldContext, FName Figure)
{
	const UFigurPositur* Poses = Get(WorldContext);
	return Poses ? TOptional<int32>(Poses->GetClipNow(Figure)) : TOptional<int32>();
}

int32 UFigurPositur::GetClipNow(FName Figure) const
{
	const bool bStrikes = Striking == Figure && StrikeWhile && StrikeWhile();
	return PoseRules::GetClip(bStrikes ? StrikePose : GetPose(Figure));
}

void UFigurPositur::Strike(FName Figure, int32 Pose, TFunction<bool()> While)
{
	Striking = Figure;
	StrikePose = Pose;
	StrikeWhile = MoveTemp(While);
}

bool UFigurPositur::Choose(FName Figure, int32 Pose)
{
	return Choice.Choose(Figure, Pose, FigurTall::GetRuns(this, Figure));
}

int32 FigurTall::GetRuns(const FRecordBook& Records, FName Figure)
{
	const FCharacterRecord* Record = Records.Characters.Find(Figure);
	return Record ? Record->Runs : 0;
}

int32 FigurTall::GetRuns(const UObject* WorldContext, FName Figure)
{
	const UHordeProgress* Progress = UHordeProgress::Get(WorldContext);
	return Progress ? GetRuns(Progress->GetRecords(), Figure) : 0;
}

float FigurTall::GetBestTime(const UObject* WorldContext)
{
	const UHordeProgress* Progress = UHordeProgress::Get(WorldContext);
	return Progress ? Progress->GetRecords().Longest.Seconds : 0.f;
}
