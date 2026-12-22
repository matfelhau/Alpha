#include "HomeStore.h"

#include "HAL/FileManager.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogHome, Log, All);

FString HomeStore::GetPath() { return FPaths::ProjectSavedDir() / TEXT("SaveGames/Home.json"); }

FString HomeStore::Write(const FHomeSave& Save)
{
	FString Text;
	FJsonObjectConverter::UStructToJsonObjectString(Save, Text);
	return Text;
}

bool HomeStore::Read(const FString& Text, FHomeSave& Out)
{
	FHomeSave Save;
	if (!FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Save)) { return false; }
	Save.Home.Limit();
	Save.Goals.Limit();
	Out = MoveTemp(Save);
	return true;
}

FHomeSave HomeStore::Load(const FString& Path)
{
	FHomeSave Save;
	FString Text;
	if (!FPaths::FileExists(Path)) { return Save; }
	if (!FFileHelper::LoadFileToString(Text, *Path) || !Read(Text, Save))
	{
		UE_LOG(LogHome, Warning, TEXT("%s kan ikke leses, og legges til side."), *Path);
		IFileManager::Get().Move(*(Path + TEXT(".unreadable")), *Path);
	}
	return Save;
}

bool HomeStore::Save(const FString& Path, const FHomeSave& Save)
{
	const FString New = Path + TEXT(".new");
	const bool bSaved = FFileHelper::SaveStringToFile(Write(Save), *New, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) && IFileManager::Get().Move(*Path, *New);
	if (!bSaved) { UE_LOG(LogHome, Warning, TEXT("%s kunne ikke lagres."), *Path); }
	return bSaved;
}
