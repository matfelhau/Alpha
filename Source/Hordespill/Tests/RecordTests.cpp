#include "../Meny/FiendeRamme.h"
#include "../Meny/Figursider/FigurPositur.h"
#include "../Meny/MenyFigurer.h"
#include "../Meny/RekordValg.h"
#include "../Meny/RekordSide.h"
#include "../Meny/RekordVisning.h"
#include "../Meny/StatVisning.h"
#include "../Records/RecordBook.h"
#include "../Records/StatSaveGame.h"
#include "../Shop/HordeProgress.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#include <limits>

#if WITH_DEV_AUTOMATION_TESTS

namespace RecordTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FDateTime First(2026, 12, 22);
	const FDateTime Later(2027, 1, 3);

	FRunRecord Make(const TCHAR* Character, float Seconds, int32 Gloamlings, int32 Bellwethers)
	{
		FRunRecord Run;
		Run.Character = Character;
		Run.Seconds = Seconds;
		Run.Level = 7;
		Run.Kills = Gloamlings + Bellwethers;
		Run.KillsByKind[static_cast<int32>(EHordeKind::Gloamling)] = Gloamlings;
		Run.KillsByKind[static_cast<int32>(EHordeKind::Bellwether)] = Bellwethers;
		for (int32 Index = 0; Index < Bellwethers; ++Index) { Run.Fights.Add({ EHordeKind::Bellwether, 50.f - 9.f * Index, true }); }
		Run.bDied = true;
		return Run;
	}

	/** Filer i minnet. Refused lar seg ikke skrive, og Locked lar seg ikke lese. */
	class FLockedDisk : public FProgressDisk
	{
	public:
		virtual bool Exists(const FString& Name) const override { return Files.Contains(Name); }
		virtual bool Load(TArray<uint8>& Bytes, const FString& Name) const override
		{
			const TArray<uint8>* Found = Name == Locked ? nullptr : Files.Find(Name);
			if (Found) { Bytes = *Found; }
			return Found != nullptr;
		}
		virtual bool Save(const TArray<uint8>& Bytes, const FString& Name) override
		{
			if (Name == Refused) { return false; }
			Files.Add(Name, Bytes);
			return true;
		}

		TMap<FString, TArray<uint8>> Files;
		FString Refused;
		FString Locked;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordSumTest, "Hordespill.Records.Summer", RecordTest::Flags)
bool FRecordSumTest::RunTest(const FString&)
{
	using namespace RecordTest;
	FRecordBook Book;
	TestTrue(TEXT("Foerste runde teller"), Book.Add(Make(TEXT("aurora"), 300.f, 400, 1), First));
	TestTrue(TEXT("Andre figur"), Book.Add(Make(TEXT("lyric"), 200.f, 900, 2), Later));
	TestTrue(TEXT("Aurora igjen"), Book.Add(Make(TEXT("aurora"), 100.f, 50, 0), Later));
	TestTrue(TEXT("Summene"), Book.GetRuns() == 3 && Book.GetKills() == 1353 && Book.GetBosses() == 3);
	TestEqual(TEXT("Tiden"), Book.Seconds, 600.0);
	const FCharacterRecord& Aurora = Book.Characters[TEXT("aurora")];
	TestTrue(TEXT("Bond og positurene teller de samme rundene"), FigurTall::GetRuns(Book, TEXT("aurora")) == 2 && FigurTall::GetRuns(Book, TEXT("lyric")) == 1 && FigurTall::GetRuns(Book, TEXT("juniper")) == 0);
	TestTrue(TEXT("Uten et spill er alt 0"), FigurTall::GetRuns(nullptr, TEXT("aurora")) == 0 && FigurTall::GetBestTime(nullptr) == 0.f);
	TestTrue(TEXT("Aurora alene"), Aurora.Runs == 2 && Aurora.Best == 300.f && Aurora.Kills == 451 && Aurora.Bosses == 1);
	TestTrue(TEXT("Lengste runde"), Book.Longest.Character == TEXT("aurora") && Book.Longest.Seconds == 300.f && Book.Longest.Level == 7 && Book.Longest.Kills == 401 && Book.Longest.Bosses.Num() == 1);

	const FEnemyRecord& Common = Book.GetEnemy(EHordeKind::Gloamling);
	TestTrue(TEXT("Vanlig fiende"), Common.Kills == 1350 && Common.MostInRun == 900 && Common.BestCharacter == TEXT("lyric") && Common.Met == First && Common.Fastest == 0.f);
	const FEnemyRecord& Boss = Book.GetEnemy(EHordeKind::Bellwether);
	TestTrue(TEXT("Raskeste seier"), Boss.Kills == 3 && Boss.Fastest == 41.f && Boss.BestCharacter == TEXT("lyric") && Boss.Losses == 0);
	TestEqual(TEXT("Ikke moett"), Book.GetEnemy(EHordeKind::Lampwisp).Met.GetTicks(), static_cast<int64>(0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordAbortTest, "Hordespill.Records.AvbrutteRunder", RecordTest::Flags)
bool FRecordAbortTest::RunTest(const FString&)
{
	using namespace RecordTest;
	FRecordBook Book;
	TestFalse(TEXT("For kort"), Book.Add(Make(TEXT("aurora"), RecordRules::MinSeconds - 0.1f, 3, 0), First));
	TestFalse(TEXT("Uten figur"), Book.Add(Make(TEXT(""), 60.f, 3, 0), First));
	TestFalse(TEXT("Ugyldig tid"), Book.Add(Make(TEXT("aurora"), std::numeric_limits<float>::quiet_NaN(), 3, 0), First));
	TestTrue(TEXT("Ingenting er endret"), Book.GetRuns() == 0 && Book.Enemies.Num() == 0 && Book.Seconds == 0.0);

	FRunRecord Run = Make(TEXT("aurora"), 90.f, 10, 0);
	Run.Fights.Add({ EHordeKind::MotherLantern, 20.f, false });
	Run.bDied = false;
	TestTrue(TEXT("En avbrutt runde teller"), Book.Add(Run, First));
	TestTrue(TEXT("Bossen er moett, men har ikke vunnet"), Book.GetEnemy(EHordeKind::MotherLantern).Met == First && Book.GetEnemy(EHordeKind::MotherLantern).Losses == 0);
	Run.bDied = true;
	Book.Add(Run, Later);
	const FEnemyRecord& Boss = Book.GetEnemy(EHordeKind::MotherLantern);
	TestTrue(TEXT("Doeden gir bossen en seier"), Boss.Losses == 1 && Boss.Kills == 0 && Boss.Fastest == 0.f && Boss.Met == First);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordMarkTest, "Hordespill.Records.Merker", RecordTest::Flags)
bool FRecordMarkTest::RunTest(const FString&)
{
	for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
	{
		const EHordeKind Kind = static_cast<EHordeKind>(Index);
		const TConstArrayView<int32> Marks = RecordRules::GetMarks(Kind);
		TestEqual(TEXT("Fem merker"), Marks.Num(), RecordRules::NumMarks);
		for (int32 Mark = 0; Mark < Marks.Num(); ++Mark)
		{
			TestTrue(TEXT("Stigende"), Marks[Mark] > (Mark > 0 ? Marks[Mark - 1] : 0));
			TestEqual(TEXT("Rett foer"), RecordRules::CountMarks(Kind, Marks[Mark] - 1), Mark);
			TestEqual(TEXT("Akkurat"), RecordRules::CountMarks(Kind, Marks[Mark]), Mark + 1);
		}
		TestFalse(TEXT("Alle har en noekkel"), RecordRules::GetKey(Kind).IsNone());
		for (int32 Other = 0; Other < Index; ++Other) { TestTrue(TEXT("og ingen deler den"), RecordRules::GetKey(Kind) != RecordRules::GetKey(static_cast<EHordeKind>(Other))); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordSaveTest, "Hordespill.Records.Lagring", RecordTest::Flags)
bool FRecordSaveTest::RunTest(const FString&)
{
	using namespace RecordTest;
	// Egen fil, saa testen aldri roerer framgangen til spilleren.
	const FString Slot = TEXT("AutomationRecords");
	auto Clean = [&Slot] { for (const FString& Name : { Slot, UStatSaveGame::GetBackup(Slot), UStatSaveGame::GetUnreadable(Slot) }) { UGameplayStatics::DeleteGameInSlot(Name, 0); } };
	Clean();
	FStatStore Store(Slot);

	FRunHistory Data;
	Data.Records.Add(Make(TEXT("aurora"), 300.f, 400, 2), First);
	TestTrue(TEXT("Lagres"), Store.Write(Data));
	FRunHistory Read = Store.Read();
	TestTrue(TEXT("Summene er like"), Read.Records.GetRuns() == 1 && Read.Records.GetKills() == 402 && Read.Records.Seconds == 300.0);
	TestTrue(TEXT("Lengste runde er lik"), Read.Records.Longest.Character == TEXT("aurora") && Read.Records.Longest.Bosses.Num() == 2);
	TestEqual(TEXT("Runder per element er like"), Read.Records.GetCompleted(TEXT("aurora"), EHordeElement::Fire), 1);
	const FEnemyRecord& Boss = Read.Records.GetEnemy(EHordeKind::Bellwether);
	TestTrue(TEXT("Bossen er lik"), Boss.Kills == 2 && Boss.Fastest == 41.f && Boss.Met == First);

	// En oedelagt fil: kopien brukes, og den oedelagte tas vare paa.
	TArray<uint8> Broken = { 1, 2, 3, 4, 5, 6, 7, 8 };
	UGameplayStatics::SaveDataToSlot(Broken, Slot, 0);
	AddExpectedMessage(TEXT("kan ikke leses"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Read = Store.Read();
	TestEqual(TEXT("Kopien er hel"), Read.Records.GetKills(), 402);
	TestTrue(TEXT("Den oedelagte er tatt vare paa"), UGameplayStatics::DoesSaveGameExist(UStatSaveGame::GetUnreadable(Slot), 0));

	Data.Records.Characters[TEXT("aurora")].Runs = -4;
	Data.Records.Characters[TEXT("aurora")].Best = std::numeric_limits<float>::infinity();
	Data.Records.Seconds = -1.0;
	Data.Records.Enemies[RecordRules::GetKey(EHordeKind::Gloamling)].Kills = MAX_int32;
	Store.Write(Data);
	Read = Store.Read();
	TestTrue(TEXT("Umulige tall holdes paa plass"), Read.Records.GetRuns() == 0 && Read.Records.Characters[TEXT("aurora")].Best == 0.f && Read.Records.Seconds == 0.0 && Read.Records.GetEnemy(EHordeKind::Gloamling).Kills == RecordRules::MaxAmount);
	Read.Records.Add(Make(TEXT("aurora"), 60.f, 400, 0), Later);
	TestEqual(TEXT("Stopper paa det hoeyeste"), Read.Records.GetEnemy(EHordeKind::Gloamling).Kills, RecordRules::MaxAmount);
	Clean();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordNewerTest, "Hordespill.Records.NyereFilSkrivesAldriOver", RecordTest::Flags)
bool FRecordNewerTest::RunTest(const FString&)
{
	using namespace RecordTest;
	const TSharedRef<FLockedDisk> Disk = MakeShared<FLockedDisk>();
	const FString Main = TEXT("Main");
	const FString Newer = UStatSaveGame::GetNewer(Main, 7);
	FRunHistory Data;
	Data.Records.Add(Make(TEXT("aurora"), 300.f, 400, 2), First);
	FStatStore(Main, Disk).Write(Data, 7);
	const TArray<uint8> Original = Disk->Files[Main];

	AddExpectedMessage(TEXT("ikke tatt vare paa"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Disk->Refused = Newer;
	FStatStore Store(Main, Disk);
	FRunHistory Read = Store.Read();
	TestEqual(TEXT("Det den forstaar, leses"), Read.Records.GetRuns(), 1);
	Read.Records.Add(Make(TEXT("aurora"), 60.f, 1, 0), Later);
	TestFalse(TEXT("Uten kopi av den nyere filen skrives ingenting"), Store.Write(Read));
	TestTrue(TEXT("Filen og kopien er urort"), Disk->Files[Main] == Original && Disk->Files[UStatSaveGame::GetBackup(Main)] == Original);
	Disk->Refused.Reset();
	TestTrue(TEXT("Neste gang gaar det"), Store.Write(Read) && Disk->Files[Newer] == Original);
	TestEqual(TEXT("og runden er med"), FStatStore(Main, Disk).Read().Records.GetRuns(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordRushTest, "Hordespill.Records.BossRushOverleverEldreUtgave", RecordTest::Flags)
bool FRecordRushTest::RunTest(const FString&)
{
	using namespace RecordTest;
	const TSharedRef<FLockedDisk> Disk = MakeShared<FLockedDisk>();
	const FString Main = TEXT("Main");
	UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	Progress->OpenHistory(FStatStore(Main, Disk));
	TestTrue(TEXT("Stengt for en ny spiller"), !Progress->IsRushOpen() && Progress->GetRushBosses().Num() == 0);
	FRunRecord Run = Make(TEXT("aurora"), 300.f, 400, 0);
	for (const EHordeKind Boss : RushRules::GetBosses())
	{
		Run.KillsByKind[static_cast<int32>(Boss)] = 1;
		Run.Fights.Add({ Boss, 60.f, true, 250.f });
	}
	Progress->BeginRun();
	Progress->EndRun(Run);
	TestTrue(TEXT("Aapen naar begge er slaatt"), Progress->IsRushOpen() && Progress->GetRushBosses() == RushRules::GetBosses());

	FRushResult Result;
	Result.bCleared = true;
	for (const EHordeKind Boss : RushRules::GetBosses()) { Result.Times.Add({ Boss, 50.f, true }); }
	Progress->FinishRush(Result, TEXT("juniper"));
	const float Best = 50.f * Result.Times.Num();
	TestTrue(TEXT("Ny rekord"), Result.bNewBest && Result.Before.Best == 0.f && Progress->GetRecords().Rush.Best == Best);
	FRunHistory Read = FStatStore(Main, Disk).Read();
	TestTrue(TEXT("Den er lagret"), Read.Records.Rush.Best == Best && Read.Records.Rush.GetTime(RecordRules::GetKey(EHordeKind::Bellwether)) == 50.f);

	// En utgave uten Boss Rush tar vare paa filen, og skriver sin egen uten rekordene.
	const FString Newer = UStatSaveGame::GetNewer(Main, UStatSaveGame::CurrentVersion);
	const TArray<uint8> Kept = Disk->Files[Main];
	Disk->Files.Add(Newer, Kept);
	Read.Records.Rush = FRushRecord();
	Read.Records.Add(Make(TEXT("lyric"), 60.f, 5, 0), Later);
	TestTrue(TEXT("Den eldre skriver"), FStatStore(Main, Disk).Write(Read, UStatSaveGame::FirstRush - 1));
	Read = FStatStore(Main, Disk).Read();
	TestTrue(TEXT("Rekordene kommer tilbake"), Read.Records.Rush.Best == Best && Read.Records.Rush.Character == TEXT("juniper"));
	TestEqual(TEXT("og runden fra den eldre er med"), Read.Records.GetRuns(), 2);

	// Kopien er laast naar spilleren kommer tilbake. Runden venter i minnet til rekordene er hentet.
	const TArray<uint8> Older = Disk->Files[Main];
	AddExpectedMessage(TEXT("kan ikke hentes ennaa"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0);
	Disk->Locked = Newer;
	Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	Progress->OpenHistory(FStatStore(Main, Disk));
	Progress->BeginRun();
	Progress->EndRun(Make(TEXT("aurora"), 120.f, 10, 0));
	TestTrue(TEXT("Ingenting skrives mens kopien er laast"), Progress->HasSaveFailed() && Disk->Files[Main] == Older);
	Disk->Locked.Reset();
	Progress->BeginRun();
	TestFalse(TEXT("Naar den kan leses, lagres alt"), Progress->HasSaveFailed());
	Read = FStatStore(Main, Disk).Read();
	TestTrue(TEXT("Baade rekorden og runden er der etter en ny start"), Read.Records.Rush.Best == Best && Read.Records.GetRuns() == 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordLockedTest, "Hordespill.Records.LaastFilSkrivesAldriOver", RecordTest::Flags)
bool FRecordLockedTest::RunTest(const FString&)
{
	using namespace RecordTest;
	const TSharedRef<FLockedDisk> Disk = MakeShared<FLockedDisk>();
	const FString Main = TEXT("Main");
	const FString Backup = UStatSaveGame::GetBackup(Main);
	FRunHistory Data;
	Data.Records.Add(Make(TEXT("aurora"), 300.f, 400, 2), First);
	FStatStore(Main, Disk).Write(Data);
	const TArray<uint8> Original = Disk->Files[Main];

	// Filen er oedelagt, og kopien er laast en stund. Da er kopien den eneste hele.
	AddExpectedMessage(TEXT("kan ikke leses"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	AddExpectedMessage(TEXT("ikke tatt vare paa"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Disk->Files[Main].SetNum(10);
	Disk->Locked = Backup;
	FStatStore Store(Main, Disk);
	TestEqual(TEXT("Ingenting aa lese"), Store.Read().Records.GetRuns(), 0);
	TestFalse(TEXT("Tom historikk skrives ikke over"), Store.Write(FRunHistory()));
	TestTrue(TEXT("Kopien er urort"), Disk->Files[Backup] == Original);
	Disk->Locked.Reset();
	TestTrue(TEXT("Naar den kan leses, tas den vare paa foerst"), Store.Write(FRunHistory()) && Disk->Files[UStatSaveGame::GetUnreadable(Backup)] == Original);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordRetryTest, "Hordespill.Records.LagringSomFeilerProevesIgjen", RecordTest::Flags)
bool FRecordRetryTest::RunTest(const FString&)
{
	using namespace RecordTest;
	const TSharedRef<FLockedDisk> Disk = MakeShared<FLockedDisk>();
	const FString Main = TEXT("Main");
	UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	Progress->OpenHistory(FStatStore(Main, Disk));
	AddExpectedMessage(TEXT("kunne ikke lagres"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Disk->Refused = Main;
	Progress->BeginRun();
	Progress->EndRun(Make(TEXT("aurora"), 300.f, 400, 1));
	TestTrue(TEXT("Spilleren faar vite det"), Progress->HasSaveFailed() && !Disk->Files.Contains(Main));
	Disk->Refused.Reset();
	Progress->BeginRun();
	TestFalse(TEXT("Lagret foer neste runde"), Progress->HasSaveFailed());
	const FRunHistory Read = FStatStore(Main, Disk).Read();
	TestTrue(TEXT("og runden er talt en gang"), Read.Records.GetRuns() == 1 && Read.Stats.Runs == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordViewTest, "Hordespill.Records.Visning", RecordTest::Flags)
bool FRecordViewTest::RunTest(const FString&)
{
	using namespace RecordTest;
	const TArray<FMenyFigur>& All = MenyFigurer::All();
	FRecordBook Book;
	Book.Add(Make(*All[0].Id.ToString(), 300.f, 400, 1), First);
	Book.Add(Make(*All.Last().Id.ToString(), 200.f, 10, 0), First);
	Book.Add(Make(*All.Last().Id.ToString(), 200.f, 10, 0), First);
	Book.Add(Make(TEXT("borte"), 50.f, 10, 0), First);
	const FRekordVisning View = FRekordVisning::Read(Book);
	TestTrue(TEXT("Mest spilt foerst, uten ukjente"), View.Figures.Num() == 2 && View.Figures[0].Figure == All.Num() - 1 && View.Figures[1].Figure == 0);
	TestEqual(TEXT("men summen har alle"), View.Runs, 4);
	TestEqual(TEXT("Alle fiendene"), View.Enemies.Num(), EnemyKinds::Num);
	const FRekordFiende& Common = View.Enemies[static_cast<int32>(EHordeKind::Gloamling)];
	TestTrue(TEXT("Neste merke"), Common.bMet && Common.Marks == 1 && Common.NextMark == 1000);
	const FRekordFiende& Hidden = View.Enemies[static_cast<int32>(EHordeKind::Lancer)];
	TestTrue(TEXT("Navnet avsloeres ikke"), !Hidden.bMet && Hidden.Facts.Num() == 0 && Hidden.Name != Rekordtekst::GetName(EHordeKind::Lancer));

	TestEqual(TEXT("Under en time"), Rekordtekst::Played(3599.0), FString(TEXT("59 m")));
	TestEqual(TEXT("Timer"), Rekordtekst::Played(22320.0), FString(TEXT("6 h 12 m")));
	TestEqual(TEXT("I aar"), Rekordtekst::Date(First, 2026), FString(TEXT("Dec 22")));
	TestEqual(TEXT("I fjor"), Rekordtekst::Date(First, 2027), FString(TEXT("Dec 22, 2026")));

	TestTrue(TEXT("Alt faar plass"), RekordSide::GetFirstRow(3, 4) == 0);
	for (int32 Marked = 0; Marked < 12; ++Marked)
	{
		const int32 Row = Marked - RekordSide::GetFirstRow(Marked, 12);
		TestTrue(TEXT("Den markerte er synlig"), Row >= 0 && Row < RekordSide::NumRows);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordFlowTest, "Hordespill.Records.Siden", RecordTest::Flags)
bool FRecordFlowTest::RunTest(const FString&)
{
	FRekordValg Choice;
	Choice.Move(1);
	Choice.Mark(0);
	TestTrue(TEXT("Uten rekorder er det ingenting aa velge"), Choice.GetTab() == ERekordfane::Records && Choice.GetMarked() == 0 && Choice.GetNumRows() == 0);
	Choice.NumFigures = 3;
	Choice.Move(-1);
	TestEqual(TEXT("Rundt til den siste figuren"), Choice.GetMarked(), 2);
	Choice.Mark(3);
	TestEqual(TEXT("En rad som ikke finnes, kan ikke markeres"), Choice.GetMarked(), 2);
	Choice.MoveTab(-1);
	TestTrue(TEXT("Stopper paa den foerste fanen, uten aa miste markeringen"), Choice.GetTab() == ERekordfane::Records && Choice.GetMarked() == 2);
	Choice.MoveTab(1);
	TestEqual(TEXT("Ny fane starter oeverst"), Choice.GetMarked(), 0);
	Choice.Move(-1);
	TestTrue(TEXT("Statistics har sine egne grupper"), Choice.GetTab() == ERekordfane::Statistics && Choice.GetMarked() == FStatVisning::NumGroups - 1);
	Choice.MoveTab(1);
	TestTrue(TEXT("Uten runder er historikken tom"), Choice.GetTab() == ERekordfane::History && Choice.GetNumRows() == 0);
	Choice.Move(1);
	Choice.NumRuns = 12;
	Choice.Move(-1);
	TestEqual(TEXT("Rundt til den eldste runden"), Choice.GetMarked(), 11);
	Choice.MoveTab(1);
	Choice.MoveTab(1);
	TestTrue(TEXT("Den siste er Field Guide"), Choice.GetTab() == ERekordfane::FieldGuide && Choice.GetMarked() == 0);
	Choice.Move(-1);
	TestEqual(TEXT("Rundt til den siste fienden"), Choice.GetMarked(), EnemyKinds::Num - 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordElementTest, "Hordespill.Records.RunderPerElement", RecordTest::Flags)
bool FRecordElementTest::RunTest(const FString&)
{
	using namespace RecordTest;
	FRecordBook Book;
	FRunRecord Run = Make(TEXT("aurora"), RecordRules::CompletedSeconds, 10, 0);
	Run.Element = EHordeElement::Sound;
	Book.Add(Run, First);
	Book.Add(Run, Later);
	TestEqual(TEXT("Teller elementet"), Book.GetCompleted(TEXT("aurora"), EHordeElement::Sound), 2);
	TestEqual(TEXT("Ikke de andre elementene"), Book.GetCompleted(TEXT("aurora"), EHordeElement::Fire), 0);
	TestEqual(TEXT("Ikke de andre figurene"), Book.GetCompleted(TEXT("lyric"), EHordeElement::Sound), 0);
	Run.Seconds = RecordRules::CompletedSeconds - 0.1f;
	Book.Add(Run, Later);
	Run.Seconds = RecordRules::CompletedSeconds;
	Run.bDied = false;
	Book.Add(Run, Later);
	TestEqual(TEXT("For korte og avbrutte runder er ikke fullfoert"), Book.GetCompleted(TEXT("aurora"), EHordeElement::Sound), 2);
	TestEqual(TEXT("men de er spilt"), Book.GetRuns(), 4);
	const EHordeElement All[] = { EHordeElement::Fire, EHordeElement::Sound, EHordeElement::Bloom, EHordeElement::Water, EHordeElement::Time, EHordeElement::Gravity, EHordeElement::Magnetism };
	for (const EHordeElement Element : All)
	{
		TestFalse(TEXT("Alle har en noekkel"), RecordRules::GetKey(Element).IsNone());
		for (const EHordeElement Other : All) { TestTrue(TEXT("og ingen deler den"), Element == Other || RecordRules::GetKey(Element) != RecordRules::GetKey(Other)); }
	}
	Book.Characters[TEXT("aurora")].Completed[TEXT("Sound")] = -4;
	Book.Limit();
	TestEqual(TEXT("Aldri minus"), Book.GetCompleted(TEXT("aurora"), EHordeElement::Sound), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordBeforeRunTest, "Hordespill.Records.FoerRunden", RecordTest::Flags)
bool FRecordBeforeRunTest::RunTest(const FString&)
{
	using namespace RecordTest;
	UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	TestEqual(TEXT("Ingen rekord ennaa"), Progress->GetBestBeforeRun(), 0.f);
	// Eksempeltallene slaar ogsaa av lagringen, saa testen aldri skriver til disk.
	Progress->ShowSample();
	const float Old = Progress->GetRecords().Longest.Seconds;
	Progress->BeginRun();
	Progress->EndRun(Make(TEXT("aurora"), Old + 60.f, 400, 1));
	TestEqual(TEXT("Rekorden er ny med en gang"), Progress->GetRecords().Longest.Seconds, Old + 60.f);
	TestEqual(TEXT("Den gamle staar til neste runde"), Progress->GetBestBeforeRun(), Old);
	Progress->BeginRun();
	TestEqual(TEXT("Neste runde maales mot den nye"), Progress->GetBestBeforeRun(), Old + 60.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldGuideFrameTest, "Hordespill.Records.RammenIFieldGuide", RecordTest::Flags)

bool FFieldGuideFrameTest::RunTest(const FString& Parameters)
{
	// Hoey, bred, lang og bitteliten: alle faar plass og fyller minst en av grensene.
	for (const FVector& Size : { FVector(100.0, 80.0, 400.0), FVector(80.0, 300.0, 100.0), FVector(600.0, 60.0, 90.0), FVector(2.0, 2.0, 2.0) })
	{
		const double Scale = FiendeRamme::GetScale(Size);
		const double Tall = Size.Z * Scale / FiendeRamme::MaxHeight;
		const double Wide = FiendeRamme::GetWidest(Size) * Scale / FiendeRamme::MaxWidth;
		const double Long = FMath::Max(Size.X, Size.Y) * Scale / FiendeRamme::MaxLength;
		TestTrue(TEXT("Faar plass"), Tall <= 1.0001 && Wide <= 1.0001 && Long <= 1.0001);
		TestTrue(TEXT("Er saa stor som mulig"), FMath::Max3(Tall, Wide, Long) > 0.9999);
	}
	for (double Angle = FiendeRamme::Turn - FiendeRamme::Swing; Angle <= FiendeRamme::Turn + FiendeRamme::Swing; Angle += 1.0)
	{
		const double Radians = FMath::DegreesToRadians(Angle);
		TestTrue(TEXT("Aldri bredere mens den snur seg"), 3.0 * FMath::Sin(Radians) + 2.0 * FMath::Cos(Radians) <= FiendeRamme::GetWidest(FVector(3.0, 2.0, 1.0)) + 0.0001);
	}

	// Fienden staar midt i rammen, og rammen staar bak den.
	const double Middle = 960.0 * (1.0 + FiendeRamme::Shot.Y);
	const double Feet = 540.0 + FiendeRamme::Shot.Z * FiendeRamme::GetPixels(0.0);
	TestTrue(TEXT("Beina er i origo"), FiendeRamme::GetPlace(FVector2D(Middle, Feet), 0.0).IsNearlyZero(0.01));
	TestTrue(TEXT("Rammen gaar klar av den lengste fienden"), FiendeRamme::Behind > 0.5 * FiendeRamme::MaxLength);
	TestTrue(TEXT("Beina staar over kortene"), Feet < RekordSide::CardTop - RekordSide::CardLift);
	TestTrue(TEXT("Rammen gaar ikke ned i kortene"), FiendeRamme::CenterY + FiendeRamme::Radius <= RekordSide::CardTop - RekordSide::CardLift);

	ElementRom::FFlate Frame;
	FiendeRamme::Build(Frame, FLinearColor::White);
	TestEqual(TEXT("To ruter"), Frame.Places.Num(), 16);
	TestEqual(TEXT("En farge til hvert punkt"), Frame.Colors.Num(), Frame.Places.Num());
	TestEqual(TEXT("To trekanter til hver side"), Frame.Triangles.Num(), 2 * 4 * 6);
	for (const FVector& Place : Frame.Places) { TestEqual(TEXT("Alle punktene er bak fienden"), Place.X, FiendeRamme::Behind); }
	for (const int32 Index : Frame.Triangles) { TestTrue(TEXT("Punktet finnes"), Frame.Places.IsValidIndex(Index)); }

	const int32 Count = EnemyKinds::Num;
	TestTrue(TEXT("Kortene fyller bredden"), FMath::IsNearlyEqual(Count * RekordSide::GetCardWidth(Count) + (Count - 1) * RekordSide::CardGap, 1720.f, 0.1f));
	return true;
}

#endif
