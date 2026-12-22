#include "../Shop/HordeProgress.h"
#include "../Shop/ProgressSaveGame.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace StorySaveTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FString Slot(TEXT("AutomationStory"));

	/** Filer i minnet, saa testene aldri roerer framgangen til spilleren. */
	class FMemoryDisk : public FProgressDisk
	{
	public:
		virtual bool Exists(const FString& Name) const override { return Files.Contains(Name); }
		virtual bool Load(TArray<uint8>& Bytes, const FString& Name) const override
		{
			const TArray<uint8>* Found = Files.Find(Name);
			if (!Found || Locked == Name) { return false; }
			Bytes = *Found;
			return true;
		}
		virtual bool Save(const TArray<uint8>& Bytes, const FString& Name) override
		{
			if (bRefuse) { return false; }
			Files.Add(Name, Bytes);
			return true;
		}

		TMap<FString, TArray<uint8>> Files;
		bool bRefuse = false;
		/** Finnes, men kan ikke leses. */
		FString Locked;
	};

	UHordeProgress* Open(const TSharedRef<FMemoryDisk>& Disk)
	{
		UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
		Progress->Open(FProgressStore(Slot, Disk));
		return Progress;
	}

	FStoryResult Clear(UHordeProgress& Progress, int32 Run, int32 Stars)
	{
		FStoryResult Result;
		Result.Chapter = 0;
		Result.Run = Run;
		Result.bCleared = true;
		Result.Stars = Stars;
		Result.Seconds = 200.f;
		Progress.FinishStory(Result);
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryRewardTest, "Hordespill.Historie.Belonningen", StorySaveTest::Flags)
bool FStoryRewardTest::RunTest(const FString&)
{
	using namespace StorySaveTest;
	const TSharedRef<FMemoryDisk> Disk = MakeShared<FMemoryDisk>();
	const FStoryChapter& Chapter = *StoryData::FindChapter(0);
	const FName Figure(Chapter.Figure);
	const int32 Last = Chapter.Runs.Num() - 1;
	UHordeProgress* Progress = Open(Disk);
	for (int32 Run = 0; Run < Last; ++Run) { TestFalse(TEXT("Ingen figur ennaa"), Clear(*Progress, Run, StoryStars::Cleared).Gift.IsSet()); }
	FStoryResult Result = Clear(*Progress, Last, StoryStars::All);
	TestTrue(TEXT("Figuren og Starlight kommer sammen"), Result.Finish.bChapterDone && Result.Gift.IsSet() && Result.Gift->Id == Figure && Result.Gift->bNew && Progress->GetWallet().Starlight == Chapter.Starlight);
	Result = Clear(*Progress, Last, StoryStars::All);
	TestTrue(TEXT("Bare en gang"), !Result.Finish.bChapterDone && !Result.Gift.IsSet() && Progress->GetWallet().Starlight == Chapter.Starlight);

	Progress = Open(Disk);
	TestTrue(TEXT("Alt huskes etter omstart"), Progress->GetStory().IsChapterDone(0) && Progress->GetStory().GetStars(0, Last) == StoryStars::All && Progress->GetStory().GetBest(0, 0) == 200.f);
	TestEqual(TEXT("og hun er ikke gitt igjen"), Progress->GetSummons().Characters.FindRef(Figure), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryFailedSaveTest, "Hordespill.Historie.LagringSomFeiler", StorySaveTest::Flags)
bool FStoryFailedSaveTest::RunTest(const FString&)
{
	using namespace StorySaveTest;
	const TSharedRef<FMemoryDisk> Disk = MakeShared<FMemoryDisk>();
	const FStoryChapter& Chapter = *StoryData::FindChapter(0);
	const FName Figure(Chapter.Figure);
	UHordeProgress* Progress = Open(Disk);
	AddExpectedMessage(TEXT("kunne ikke lagres"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0);
	Disk->bRefuse = true;
	FStoryResult Result;
	for (int32 Run = 0; Run < Chapter.Runs.Num(); ++Run) { Result = Clear(*Progress, Run, StoryStars::Cleared); }
	TestTrue(TEXT("Stjernene beholdes, og spilleren faar vite det"), Progress->GetStory().IsChapterDone(0) && Progress->HasSaveFailed() && !Result.Gift.IsSet());
	Disk->bRefuse = false;
	TestTrue(TEXT("Neste endring lagrer alt"), Progress->GrantGoal(TEXT("Runs1"), 1));
	Progress = Open(Disk);
	TestTrue(TEXT("Figuren kommer senest ved neste start"), Progress->GetStory().IsChapterDone(0) && Progress->GetSummons().Characters.FindRef(Figure) == 1 && Progress->GetWallet().Starlight == Chapter.Starlight + 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryOlderGameTest, "Hordespill.Historie.EldreUtgaveOgTilbake", StorySaveTest::Flags)
bool FStoryOlderGameTest::RunTest(const FString&)
{
	using namespace StorySaveTest;
	const TSharedRef<FMemoryDisk> Disk = MakeShared<FMemoryDisk>();
	const FStoryChapter& Chapter = *StoryData::FindChapter(0);
	const FName Figure(Chapter.Figure);
	UHordeProgress* Progress = Open(Disk);
	for (int32 Run = 0; Run < Chapter.Runs.Num(); ++Run) { Clear(*Progress, Run, StoryStars::Cleared); }

	// Versjonen foer historien tar vare paa filen, og skriver sin egen uten historien.
	Disk->Files.Add(UProgressSaveGame::GetNewer(Slot, 3), TArray<uint8>(Disk->Files[Slot]));
	FProgress Older;
	Older.Wallet.Starlight = 50;
	Older.Summons = Progress->GetSummons();
	Older.Summons.Gifts.Reset();
	FProgressStore(Slot, Disk).Write(Older, 2);

	Progress = Open(Disk);
	TestTrue(TEXT("Historien er tilbake"), Progress->GetStory().IsChapterDone(0));
	TestEqual(TEXT("Saldoen er den nyeste"), Progress->GetWallet().Starlight, 50);
	TestEqual(TEXT("Figuren er ikke gitt en gang til"), Progress->GetSummons().Characters.FindRef(Figure), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryLockedCopyTest, "Hordespill.Historie.LaastKopiGlemmesIkke", StorySaveTest::Flags)
bool FStoryLockedCopyTest::RunTest(const FString&)
{
	using namespace StorySaveTest;
	const TSharedRef<FMemoryDisk> Disk = MakeShared<FMemoryDisk>();
	const FStoryChapter& Chapter = *StoryData::FindChapter(0);
	const FName Figure(Chapter.Figure);
	UHordeProgress* Progress = Open(Disk);
	for (int32 Run = 0; Run < Chapter.Runs.Num(); ++Run) { Clear(*Progress, Run, StoryStars::Cleared); }

	// Versjonen foer historien har tatt vare paa filen, og skrevet sin egen.
	const FString Newer = UProgressSaveGame::GetNewer(Slot, 3);
	Disk->Files.Add(Newer, TArray<uint8>(Disk->Files[Slot]));
	FProgress Older;
	Older.Wallet.Starlight = 500;
	Older.Summons = Progress->GetSummons();
	Older.Summons.Gifts.Reset();
	FProgressStore(Slot, Disk).Write(Older, 2);
	const TArray<uint8> Before = Disk->Files[Slot];

	AddExpectedMessage(TEXT("kan ikke hentes ennaa"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0);
	Disk->Locked = Newer;
	Progress = Open(Disk);
	TestTrue(TEXT("Spilleren faar vite at det ikke lagres"), Progress->HasSaveFailed());
	FRunRecord Run;
	Run.Seconds = 600.f;
	Progress->EndRun(Run);
	const int32 Reward = Progress->GetLastReward();
	TestTrue(TEXT("Premien beholdes"), Reward > 0 && Progress->GetWallet().Starlight == 500 + Reward);
	TestFalse(TEXT("Et kjoep maa vente"), Progress->Buy(EShopItem::BoonPower));
	TestTrue(TEXT("Filen er uroert"), Disk->Files[Slot] == Before);
	Clear(*Progress, 0, StoryStars::All);

	Disk->Locked.Reset();
	Progress->BeginRun();
	TestFalse(TEXT("Naar kopien kan leses, lagres alt"), Progress->HasSaveFailed());
	Progress = Open(Disk);
	TestTrue(TEXT("Historien er der etter en ny start"), Progress->GetStory().IsChapterDone(0));
	TestEqual(TEXT("sammen med det som ble gjort imens"), Progress->GetStory().GetStars(0, 0), static_cast<int32>(StoryStars::All));
	TestEqual(TEXT("og den nyeste saldoen"), Progress->GetWallet().Starlight, 500 + Reward);
	TestEqual(TEXT("Figuren er gitt en gang"), Progress->GetSummons().Characters.FindRef(Figure), 1);
	return true;
}

#endif
