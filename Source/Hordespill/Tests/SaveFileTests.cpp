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

	AddExpectedMessage(TEXT("legges til side"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	Put(Path, TEXT("bad one"));
	TestTrue(TEXT("Den foerste legges til side"), SaveFile::Load(Path, ReadGood) == ESaveFile::Damaged);
	Put(Path, TEXT("bad two"));
	TestTrue(TEXT("Den andre ogsaa"), SaveFile::Load(Path, ReadGood) == ESaveFile::Damaged);
	TestEqual(TEXT("uten aa skrive over den foerste"), Take(Path + TEXT(".unreadable")), FString(TEXT("bad one")));
	TestEqual(TEXT("som faar sitt eget navn"), Take(Path + TEXT(".unreadable2")), FString(TEXT("bad two")));

	Put(Path + TEXT(".new"), TEXT("good"));
	TestTrue(TEXT("Et avbrudd rett foer navnebyttet mister ingenting"), SaveFile::Load(Path, ReadGood) == ESaveFile::Read);
	TestTrue(TEXT("Lagres igjen"), SaveFile::Save(Path, TEXT("good again")) && Take(Path) == TEXT("good again"));
	Clean();
	return true;
}

#endif
