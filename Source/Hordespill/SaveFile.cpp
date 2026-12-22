#include "SaveFile.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogSaveFile, Log, All);

namespace
{
	FString GetNew(const FString& Path) { return Path + TEXT(".new"); }

	/** Et ledig navn, saa en fil som ble lagt til side foer, ikke blir skrevet over. */
	FString GetAside(const FString& Path)
	{
		FString Aside = Path + TEXT(".unreadable");
		for (int32 Number = 2; FPaths::FileExists(Aside); ++Number) { Aside = FString::Printf(TEXT("%s.unreadable%d"), *Path, Number); }
		return Aside;
	}
}

ESaveFile SaveFile::Load(const FString& Path, TFunctionRef<bool(const FString&)> Read)
{
	FString Text;
	if (!FPaths::FileExists(Path))
	{
		// Unreal sletter den gamle filen rett foer den nye faar navnet, saa et avbrudd der etterlater bare den nye.
		const FString New = GetNew(Path);
		if (!FPaths::FileExists(New)) { return ESaveFile::Missing; }
		if (!FFileHelper::LoadFileToString(Text, *New)) { return ESaveFile::Locked; }
		return Read(Text) ? ESaveFile::Read : ESaveFile::Missing;
	}
	if (!FFileHelper::LoadFileToString(Text, *Path))
	{
		UE_LOG(LogSaveFile, Warning, TEXT("%s kan ikke aapnes naa, saa ingenting skrives over den."), *Path);
		return ESaveFile::Locked;
	}
	if (Read(Text)) { return ESaveFile::Read; }
	UE_LOG(LogSaveFile, Warning, TEXT("%s kan ikke leses, og legges til side."), *Path);
	return IFileManager::Get().Move(*GetAside(Path), *Path, false) ? ESaveFile::Damaged : ESaveFile::Locked;
}

bool SaveFile::Save(const FString& Path, const FString& Text)
{
	const FString New = GetNew(Path);
	const bool bSaved = FFileHelper::SaveStringToFile(Text, *New, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) && IFileManager::Get().Move(*Path, *New);
	if (!bSaved) { UE_LOG(LogSaveFile, Warning, TEXT("%s kunne ikke lagres."), *Path); }
	return bSaved;
}
