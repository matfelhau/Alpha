#include "HomeStore.h"

#include "HAL/FileManager.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogHome, Log, All);

FString HomeStore::GetPath() { return FPaths::ProjectSavedDir() / TEXT("SaveGames/Home.json"); }

FString HomeStore::Write(const FHomeSave& Content)
{
	FString Text;
	FJsonObjectConverter::UStructToJsonObjectString(Content, Text);
	return Text;
}

bool HomeStore::Read(const FString& Text, FHomeSave& Out)
{
	FHomeSave Content;
	if (!FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Content)) { return false; }
	Content.Home.Limit();
	Content.Goals.Limit();
	Out = MoveTemp(Content);
	return true;
}

FHomeSave HomeStore::Load(const FString& Path)
{
	FHomeSave Content;
	FString Text;
	if (!FPaths::FileExists(Path)) { return Content; }
	if (!FFileHelper::LoadFileToString(Text, *Path) || !Read(Text, Content))
	{
		UE_LOG(LogHome, Warning, TEXT("%s kan ikke leses, og legges til side."), *Path);
		IFileManager::Get().Move(*(Path + TEXT(".unreadable")), *Path);
	}
	return Content;
}

bool HomeStore::Save(const FString& Path, const FHomeSave& Content)
{
	const FString New = Path + TEXT(".new");
	const bool bSaved = FFileHelper::SaveStringToFile(Write(Content), *New, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) && IFileManager::Get().Move(*Path, *New);
	if (!bSaved) { UE_LOG(LogHome, Warning, TEXT("%s kunne ikke lagres."), *Path); }
	return bSaved;
}
