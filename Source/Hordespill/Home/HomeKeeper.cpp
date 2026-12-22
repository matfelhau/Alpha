#include "HomeKeeper.h"

#include "../HordeRoster.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyMelding.h"
#include "../Shop/HordeProgress.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HomeDrawing.h"
#include "HomeText.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	/** Prikken ved Characters og alle sidene i hovedmenyen. Gjoeres foerst naar spillet starter, for da er alle sidene meldt inn. */
	void AddDots()
	{
		static TArray<TUniquePtr<TMeldt<FMenyPrikk>>> Dots;
		if (Dots.Num() > 0) { return; }
		TArray<FName> Places = { News::Characters };
		for (const FMenySide& Page : TMeldt<FMenySide>::All())
		{
			if (!Page.Id.IsNone() && Page.In.Contains(EMenyside::Main)) { Places.AddUnique(Page.Id); }
		}
		for (const FName Place : Places)
		{
			Dots.Add(MakeUnique<TMeldt<FMenyPrikk>>(FMenyPrikk{ .Id = FName(TEXT("news.") + Place.ToString()), .Choice = Place,
				.Line = [Place](AMenyActor& Menu)
				{
					const UHomeKeeper* Keeper = UHomeKeeper::Get(&Menu);
					return Keeper ? Keeper->GetNews(Place) : FString();
				},
				.Draw = HomeDrawing::DrawNews }));
		}
	}
}

UHomeKeeper* UHomeKeeper::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return UGameInstance::GetSubsystem<UHomeKeeper>(World ? World->GetGameInstance() : nullptr);
}

void UHomeKeeper::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	AddDots();
	bSaving = !FParse::Param(FCommandLine::Get(), TEXT("MenyBilder"));
	if (bSaving)
	{
		Collection.InitializeDependency<UHordeProgress>();
		Load();
		return;
	}
	// Alle hintene er gjort, saa de ikke ligger over de andre bildene.
	Data.Home.Steps = MAX_int32;
	Data.Goals.Claimed = { TEXT("Runs1"), TEXT("Time1"), TEXT("Kills1") };
	Data.Goals.Pinned = TEXT("SkitterHunt");
}

void UHomeKeeper::Load()
{
	Data = HomeStore::Load(HomeStore::GetPath(), &bLocked);
	// Et avbrudd kan ha kommet etter at Starlight var betalt ut, men foer maalet ble krysset av.
	const UHordeProgress* Progress = UGameInstance::GetSubsystem<UHordeProgress>(GetGameInstance());
	if (!bLocked && Progress && GoalRules::Settle(Progress->GetPaidGoals(), Data.Goals)) { Save(); }
}

bool UHomeKeeper::Unlock()
{
	if (bLocked) { Load(); }
	return !bLocked;
}

bool UHomeKeeper::Save()
{
	return !bSaving || (!bLocked && HomeStore::Save(HomeStore::GetPath(), Data));
}

void UHomeKeeper::SetHome(const FHomeBook& Home)
{
	// Home bygger paa et tomt utgangspunkt naar filen var laast. Det som ligger i filen, gaar foran.
	const bool bWasLocked = bLocked;
	if (!Unlock() || !bWasLocked) { Data.Home = Home; }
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
	// Uten filen vet vi ikke hvilke maal som er hentet foer.
	if (!Progress || !Unlock()) { return false; }
	FGoalBook Next = Data.Goals;
	const int32 Starlight = GoalRules::Claim(Goal, GetFacts(), Next);
	// Starlight og kvitteringen lagres sammen. Blir ikke krysset lagret etterpaa, settes det fra kvitteringen ved neste start.
	if (Starlight <= 0 || !Progress->GrantGoal(Goal, Starlight)) { return false; }
	Data.Goals = Next;
	Save();
	return true;
}

void UHomeKeeper::TogglePin(FName Goal)
{
	Unlock();
	if (Data.Goals.TogglePin(Goal)) { Save(); }
}

void UHomeKeeper::RefreshNews()
{
	Unlock();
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
	if (!News::Start(Data.Home, Items)) { return; }
	Save();
	// I bildene er en figur og beloenningene nye, saa prikkene synes.
	if (!bSaving)
	{
		Data.Home.Seen.RemoveAll([](const FName& Id) { return Id == FName(TEXT("character.isolde")) || Id.ToString().StartsWith(TEXT("goal.")); });
	}
}

FString UHomeKeeper::GetNews(FName Place) const
{
	return HomeText::GetNews(Place, News::Count(Data.Home, Items, Place));
}

void UHomeKeeper::MarkSeen(FName Place)
{
	Unlock();
	if (News::MarkSeen(Data.Home, Items, Place)) { Save(); }
}
