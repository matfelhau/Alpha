#include "../Home/HomeStore.h"
#include "../SaveFile.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SaveFileTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Egen mappe, saa testene aldri roerer filene til spilleren. */
	FString GetFolder() { return FPaths::ProjectSavedDir() / TEXT("Automation/SaveFile"); }
	void Clean() { IFileManager::Get().DeleteDirectory(*GetFolder(), false, true); }
	void Put(const FString& Path, const TCHAR* Text) { FFileHelper::SaveStringToFile(FString(Text), *Path); }
	FString Take(const FString& Path)
	{
		FString Text;
		FFileHelper::LoadFileToString(Text, *Path);
		return Text;
	}
	bool ReadGood(const FString& Text) { return Text.StartsWith(TEXT("good")); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveFileLockedTest, "Hordespill.Lagring.LaastFilSkrivesAldriOver", SaveFileTest::Flags)
bool FSaveFileLockedTest::RunTest(const FString&)
{
	using namespace SaveFileTest;
	Clean();
	const FString Path = GetFolder() / TEXT("Home.json");
	FHomeSave Save;
	Save.Goals.Claimed = { TEXT("Runs1") };
	TestTrue(TEXT("Lagret"), HomeStore::Save(Path, Save));

	AddExpectedMessage(TEXT("kan ikke aapnes naa"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	bool bLocked = false;
	{
		// Uten deling kan ingen andre lese eller flytte filen.
		const TUniquePtr<FArchive> Hold(IFileManager::Get().CreateFileWriter(*Path, FILEWRITE_Append));
		TestTrue(TEXT("Filen holdes"), Hold.IsValid());
		TestTrue(TEXT("Det som er lest, er tomt"), HomeStore::Load(Path, &bLocked).Goals.Claimed.Num() == 0);
		TestTrue(TEXT("og vi faar vite at filen er laast"), bLocked);
	}
	const FHomeSave Again = HomeStore::Load(Path, &bLocked);
	TestTrue(TEXT("Naar den er ledig igjen, er alt der"), !bLocked && Again.Goals.Claimed.Contains(TEXT("Runs1")));
	TestFalse(TEXT("og filen er ikke lagt til side"), FPaths::FileExists(Path + TEXT(".unreadable")));
	Clean();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveFileDamagedTest, "Hordespill.Lagring.OedelagtFilTasVarePaa", SaveFileTest::Flags)
bool FSaveFileDamagedTest::RunTest(const FString&)
{
	using namespace SaveFileTest;
	Clean();
	const FString Path = GetFolder() / TEXT("Book.json");
	TestTrue(TEXT("Mangler filen, er alt tomt"), SaveFile::Load(Path, ReadGood) == ESaveFile::Missing);

	AddExpectedMessage(TEXT("legges til side"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 3);
	Put(Path, TEXT("bad one"));
	TestTrue(TEXT("Den foerste legges til side"), SaveFile::Load(Path, ReadGood) == ESaveFile::Damaged);
	Put(Path, TEXT("bad two"));
	TestTrue(TEXT("Den andre ogsaa"), SaveFile::Load(Path, ReadGood) == ESaveFile::Damaged);
	TestEqual(TEXT("uten aa skrive over den foerste"), Take(Path + TEXT(".unreadable")), FString(TEXT("bad one")));
	TestEqual(TEXT("som faar sitt eget navn"), Take(Path + TEXT(".unreadable2")), FString(TEXT("bad two")));

	Put(Path + TEXT(".new"), TEXT("bad three"));
	TestTrue(TEXT("En halv ny fil legges ogsaa til side"), SaveFile::Load(Path, ReadGood) == ESaveFile::Damaged && Take(Path + TEXT(".unreadable3")) == TEXT("bad three"));
	Clean();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSaveFileInterruptedTest, "Hordespill.Lagring.AvbruddMisterIngenting", SaveFileTest::Flags)
bool FSaveFileInterruptedTest::RunTest(const FString&)
{
	using namespace SaveFileTest;
	Clean();
	const FString Path = GetFolder() / TEXT("Book.json");
	const FString New = Path + TEXT(".new");
	IFileManager& Files = IFileManager::Get();
	AddExpectedMessage(TEXT("kunne ikke lagres"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);

	// Bare den nye filen er igjen etter et avbrutt navnebytte.
	Put(New, TEXT("good old"));
	TestTrue(TEXT("Den leses"), SaveFile::Load(Path, ReadGood) == ESaveFile::Read);
	TestTrue(TEXT("og faar det trygge navnet med en gang"), Take(Path) == TEXT("good old") && !FPaths::FileExists(New));
	// En mappe med samme navn gjoer at filen ikke kan skrives.
	Files.MakeDirectory(*New, true);
	TestFalse(TEXT("Neste skriving feiler"), SaveFile::Save(Path, TEXT("good new")));
	Files.DeleteDirectory(*New, false, true);
	Put(New, TEXT("ba"));
	TestTrue(TEXT("Etter en ny start er den gamle boken der"), SaveFile::Load(Path, ReadGood) == ESaveFile::Read && Take(Path) == TEXT("good old"));

	// Navnebyttet feilet mens spillet er aapent, saa det finnes bare en ny fil naar det lagres igjen.
	Files.Delete(*Path);
	Put(New, TEXT("good old"));
	Files.MakeDirectory(*(Path + TEXT(".tmp")), true);
	TestFalse(TEXT("Skrivingen ved siden av feiler"), SaveFile::Save(Path, TEXT("good new")));
	TestEqual(TEXT("og den eneste kopien er uroert"), Take(New), FString(TEXT("good old")));
	Files.DeleteDirectory(*(Path + TEXT(".tmp")), false, true);
	TestTrue(TEXT("Naar disken svarer igjen, lagres det"), SaveFile::Save(Path, TEXT("good new")) && Take(Path) == TEXT("good new"));

	// Kan den ikke faa navnet sitt tilbake, skal ingenting skrives.
	Files.Delete(*Path);
	Put(New, TEXT("good old"));
	Files.MakeDirectory(*Path, true);
	TestTrue(TEXT("Uten trygt navn er filen laast"), SaveFile::Load(Path, ReadGood) == ESaveFile::Locked);
	TestEqual(TEXT("og fortsatt hel"), Take(New), FString(TEXT("good old")));
	Clean();
	return true;
}

#endif
