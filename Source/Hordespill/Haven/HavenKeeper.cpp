#include "HavenKeeper.h"

#include "../Home/HomeKeeper.h"
#include "../HordeRoster.h"
#include "../Shop/HordeProgress.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HavenStore.h"
#include "HavenTalk.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

UHavenKeeper* UHavenKeeper::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return UGameInstance::GetSubsystem<UHavenKeeper>(World ? World->GetGameInstance() : nullptr);
}

void UHavenKeeper::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bSaving = !FParse::Param(FCommandLine::Get(), TEXT("MenyBilder"));
	if (bSaving) { Book = HavenStore::Load(HavenStore::GetPath(), &bLocked); }
	// Bildene viser et Haven der ett sted er bygget og det neste kan velges.
	else { Book.Built = { HavenRules::GetKey(EHavenPlace::Stage) }; }
}

FHavenFacts UHavenKeeper::GetFacts() const
{
	FHavenFacts Facts;
	for (const FHordeCharacter& Character : UHordeRoster::Get().GetCharacters())
	{
		if (UHordeRoster::IsPlayable(Character)) { Facts.Figures.Add(Character.Id); }
	}
	const UHomeKeeper* Home = UGameInstance::GetSubsystem<UHomeKeeper>(GetGameInstance());
	const UHordeProgress* Progress = UGameInstance::GetSubsystem<UHordeProgress>(GetGameInstance());
	if (!Home || !Progress) { return Facts; }
	const FRecordBook& Records = Progress->GetRecords();
	Facts.Runs = Records.GetRuns();
	Facts.LongestRun = Records.Longest.Seconds;
	Facts.bBothBossesInRun = Home->GetFacts().BossKindsInRun >= 2;
	Facts.Claimed = Home->GetGoals().Claimed;
	for (int32 Index = 0; Index < EnemyKinds::Num; ++Index) { Facts.WinsByKind[Index] = Records.GetEnemy(static_cast<EHordeKind>(Index)).Kills; }
	for (const FName& Figure : Facts.Figures)
	{
		if (const FCharacterRecord* Record = Records.Characters.Find(Figure)) { Facts.RunsWith.Add(Figure, Record->Runs); }
	}
	return Facts;
}

bool UHavenKeeper::Unlock()
{
	if (bLocked) { Book = HavenStore::Load(HavenStore::GetPath(), &bLocked); }
	return !bLocked;
}

bool UHavenKeeper::Commit(const FHavenBook& Next)
{
	if (bSaving && !HavenStore::Save(HavenStore::GetPath(), Next)) { return false; }
	Book = Next;
	return true;
}

bool UHavenKeeper::Build(EHavenPlace Place)
{
	if (!Unlock()) { return false; }
	FHavenBook Next = Book;
	return HavenRules::Build(Place, GetFacts().Runs, Next) && Commit(Next);
}

bool UHavenKeeper::Reply(const FHavenTalk& Talk, int32 Choice)
{
	if (!Unlock()) { return false; }
	FHavenBook Next = Book;
	return HavenTalk::Reply(Talk, Choice, Next) && Commit(Next);
}
