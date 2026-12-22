#include "HomeKeeper.h"

#include "../HordeRoster.h"
#include "../Meny/MenyMelding.h"
#include "../Shop/HordeProgress.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HomeText.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

UHomeKeeper* UHomeKeeper::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return UGameInstance::GetSubsystem<UHomeKeeper>(World ? World->GetGameInstance() : nullptr);
}

void UHomeKeeper::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bSaving = !FParse::Param(FCommandLine::Get(), TEXT("MenyBilder"));
	if (bSaving)
	{
		Data = HomeStore::Load(HomeStore::GetPath());
		return;
	}
	// Alle hintene er gjort, saa de ikke ligger over de andre bildene.
	Data.Home.Steps = MAX_int32;
	Data.Goals.Claimed = { TEXT("Runs1"), TEXT("Time1"), TEXT("Kills1") };
	Data.Goals.Pinned = TEXT("SkitterHunt");
}

bool UHomeKeeper::Save()
{
	return !bSaving || HomeStore::Save(HomeStore::GetPath(), Data);
}

void UHomeKeeper::SetHome(const FHomeBook& Home)
{
	Data.Home = Home;
	Save();
}

FGoalFacts UHomeKeeper::GetFacts() const
{
	FGoalFacts Facts;
	const UHordeProgress* Progress = UGameInstance::GetSubsystem<UHordeProgress>(GetGameInstance());
	if (!Progress) { return Facts; }
	const FRecordBook& Records = Progress->GetRecords();
	const FStatBook& Stats = Progress->GetStats();
	Facts.Runs = Records.GetRuns();
	Facts.LongestRun = Records.Longest.Seconds;
	for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
	{
		const FEnemyRecord& Enemy = Records.GetEnemy(static_cast<EHordeKind>(Index));
		Facts.KillsByKind[Index] = Enemy.Kills;
		Facts.MostInRun[Index] = Enemy.MostInRun;
	}
	Facts.BossKindsInRun = FMath::RoundToInt32(Stats.GetPeak(ERunPeak::Bosses).Value);
	Facts.Flowers = FMath::RoundToInt32(FMath::Min(Stats.Get(ERunSum::Flowers), static_cast<double>(GoalRules::MaxAmount)));
	return Facts;
}

bool UHomeKeeper::Claim(FName Goal)
{
	UHordeProgress* Progress = UGameInstance::GetSubsystem<UHordeProgress>(GetGameInstance());
	const FGoalBook Before = Data.Goals;
	const int32 Starlight = Progress ? GoalRules::Claim(Goal, GetFacts(), Data.Goals) : 0;
	if (Starlight <= 0) { return false; }
	// Maalet krysses av foerst, saa det aldri kan gi noe to ganger.
	if (Save() && Progress->Grant(Starlight)) { return true; }
	Data.Goals = Before;
	Save();
	return false;
}

void UHomeKeeper::TogglePin(FName Goal)
{
	if (Data.Goals.TogglePin(Goal)) { Save(); }
}

void UHomeKeeper::RefreshNews()
{
	Items.Reset();
	for (const FHordeCharacter& Character : UHordeRoster::Get().GetCharacters())
	{
		if (UHordeRoster::IsPlayable(Character)) { Items.Add({ News::Characters, FName(TEXT("character.") + Character.Id.ToString()) }); }
	}
	for (const FGoalStatus& Status : GoalRules::GetMilestones(GetFacts(), Data.Goals))
	{
		if (Status.State == EGoalState::Ready) { Items.Add({ News::Milestones, FName(FString(TEXT("goal.")) + Status.Goal->Id) }); }
	}
	for (const FMenySide& Page : TMeldt<FMenySide>::All())
	{
		if (Page.In.Contains(EMenyside::Main)) { Items.Add({ Page.Id, FName(TEXT("page.") + Page.Id.ToString()) }); }
	}
	if (News::Start(Data.Home, Items)) { Save(); }
}

FString UHomeKeeper::GetNews(FName Place) const
{
	return HomeText::GetNews(Place, News::Count(Data.Home, Items, Place));
}

void UHomeKeeper::MarkSeen(FName Place)
{
	if (News::MarkSeen(Data.Home, Items, Place)) { Save(); }
}
