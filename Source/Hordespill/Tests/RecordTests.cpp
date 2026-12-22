#include "../Meny/MenyFigurer.h"
#include "../Meny/MenyFlyt.h"
#include "../Meny/RekordSide.h"
#include "../Meny/RekordVisning.h"
#include "../Meny/StatVisning.h"
#include "../Records/RecordBook.h"
#include "../Shop/HordeProgress.h"
#include "../Shop/ProgressSaveGame.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"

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
	auto Clean = [&Slot] { for (const FString& Name : { Slot, UProgressSaveGame::GetBackup(Slot) }) { UGameplayStatics::DeleteGameInSlot(Name, 0); } };
	Clean();

	FProgressData Data;
	Data.Wallet.Starlight = 77;
	Data.Records.Add(Make(TEXT("aurora"), 300.f, 400, 2), First);
	TestTrue(TEXT("Lagres"), UProgressSaveGame::Write(Slot, Data));
	FProgressData Read = UProgressSaveGame::Read(Slot);
	TestTrue(TEXT("Summene er like"), Read.Wallet.Starlight == 77 && Read.Records.GetRuns() == 1 && Read.Records.GetKills() == 402 && Read.Records.Seconds == 300.0);
	TestTrue(TEXT("Lengste runde er lik"), Read.Records.Longest.Character == TEXT("aurora") && Read.Records.Longest.Bosses.Num() == 2);
	TestEqual(TEXT("Runder per element er like"), Read.Records.GetCompleted(TEXT("aurora"), EHordeElement::Fire), 1);
	const FEnemyRecord& Boss = Read.Records.GetEnemy(EHordeKind::Bellwether);
	TestTrue(TEXT("Bossen er lik"), Boss.Kills == 2 && Boss.Fastest == 41.f && Boss.Met == First);

	// En fil fra foer rekordene fantes: samme innhold, men uten feltet Records.
	UProgressSaveGame* Old = NewObject<UProgressSaveGame>();
	Old->Version = UProgressSaveGame::CurrentVersion;
	Old->Wallet.Starlight = 55;
	FProperty* Property = UProgressSaveGame::StaticClass()->FindPropertyByName(TEXT("Records"));
	if (!TestNotNull(TEXT("Feltet heter Records"), Property)) { Clean(); return false; }
	const EPropertyFlags Before = Property->GetPropertyFlags();
	Property->SetPropertyFlags(CPF_Transient);
	TArray<uint8> Bytes;
	UGameplayStatics::SaveGameToMemory(Old, Bytes);
	Property->ClearPropertyFlags(CPF_Transient);
	TestTrue(TEXT("Feltet er som foer"), Property->GetPropertyFlags() == Before);
	const uint32 Sum = FCrc::MemCrc32(Bytes.GetData(), Bytes.Num());
	Bytes.Append(reinterpret_cast<const uint8*>(&Sum), sizeof(Sum));
	UGameplayStatics::SaveDataToSlot(Bytes, Slot, 0);
	Read = UProgressSaveGame::Read(Slot);
	TestTrue(TEXT("Lommeboken overlever, og rekordene er tomme"), Read.Wallet.Starlight == 55 && Read.Records.GetRuns() == 0);

	Data.Records.Characters[TEXT("aurora")].Runs = -4;
	Data.Records.Characters[TEXT("aurora")].Best = std::numeric_limits<float>::infinity();
	Data.Records.Seconds = -1.0;
	Data.Records.Enemies[RecordRules::GetKey(EHordeKind::Gloamling)].Kills = MAX_int32;
	UProgressSaveGame::Write(Slot, Data);
	Read = UProgressSaveGame::Read(Slot);
	TestTrue(TEXT("Umulige tall holdes paa plass"), Read.Records.GetRuns() == 0 && Read.Records.Characters[TEXT("aurora")].Best == 0.f && Read.Records.Seconds == 0.0 && Read.Records.GetEnemy(EHordeKind::Gloamling).Kills == RecordRules::MaxAmount);
	Read.Records.Add(Make(TEXT("aurora"), 60.f, 400, 0), Later);
	TestEqual(TEXT("Stopper paa det hoeyeste"), Read.Records.GetEnemy(EHordeKind::Gloamling).Kills, RecordRules::MaxAmount);
	Clean();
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecordFlowTest, "Hordespill.Records.Menyen", RecordTest::Flags)
bool FRecordFlowTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	Flow.ShowRecordTab(EMenyrekord::FieldGuide);
	TestTrue(TEXT("Fanen finnes bare paa Records"), Flow.GetRecordTab() == EMenyrekord::Records);
	Flow.Confirm();
	Flow.Choose(EMenyvalg::Records);
	TestTrue(TEXT("Aapnes foer runden"), Flow.GetSide() == EMenyside::Records && Flow.IsBeforeRun() && !Flow.HasFigureBehind() && !Flow.IsHoldingRun());
	Flow.SetNumRecords(0);
	Flow.Move(1);
	Flow.ViewCharacter();
	TestTrue(TEXT("Uten rekorder er det ingenting aa velge"), Flow.GetMarked() == 0 && Flow.GetSide() == EMenyside::Records);
	Flow.SetNumRecords(3);
	Flow.Move(-1);
	TestEqual(TEXT("Rundt til den siste figuren"), Flow.GetMarked(), 2);
	Flow.MoveRecordTab(-1);
	TestTrue(TEXT("Stopper paa den foerste fanen"), Flow.GetRecordTab() == EMenyrekord::Records);
	Flow.MoveRecordTab(1);
	Flow.Move(-1);
	TestTrue(TEXT("Statistics har sine egne grupper"), Flow.GetRecordTab() == EMenyrekord::Statistics && Flow.GetMarked() == FStatVisning::NumGroups - 1);
	Flow.MoveRecordTab(1);
	Flow.MoveRecordTab(1);
	TestTrue(TEXT("og den siste er Field Guide"), Flow.GetRecordTab() == EMenyrekord::FieldGuide && Flow.GetMarked() == 0);
	Flow.Move(-1);
	TestEqual(TEXT("og til den siste fienden"), Flow.GetMarked(), EnemyKinds::Num - 1);
	Flow.ViewCharacter();
	TestTrue(TEXT("Fiender er ikke figurer"), Flow.GetSide() == EMenyside::Records);
	Flow.ShowRecordTab(EMenyrekord::Records);
	Flow.ViewCharacter();
	TestTrue(TEXT("Til figuren"), Flow.GetSide() == EMenyside::Characters);
	Flow.Back();
	Flow.Choose(EMenyvalg::Records);
	Flow.Back();
	TestTrue(TEXT("Tilbake med Records markert"), Flow.GetSide() == EMenyside::Main && FMenyFlyt::GetChoices(EMenyside::Main)[Flow.GetMarked()] == EMenyvalg::Records);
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
	const EHordeElement All[] = { EHordeElement::Fire, EHordeElement::Sound, EHordeElement::Bloom };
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

#endif
