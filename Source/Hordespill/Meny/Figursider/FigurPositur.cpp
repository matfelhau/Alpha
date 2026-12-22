#include "FigurPositur.h"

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
	return Poses ? TOptional<int32>(PoseRules::GetClip(Poses->GetPose(Figure))) : TOptional<int32>();
}

bool UFigurPositur::Choose(FName Figure, int32 Pose)
{
	return Choice.Choose(Figure, Pose, FigurTall::GetRuns(this, Figure));
}

// Rekordene (#62) er ikke flettet inn ennaa. Da leses begge fra UHordeProgress::GetRecords().
int32 FigurTall::GetRuns(const UObject*, FName) { return 0; }
float FigurTall::GetBestTime(const UObject*) { return 0.f; }
