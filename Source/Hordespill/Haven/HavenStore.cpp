#include "HavenStore.h"

#include "HAL/FileManager.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogHaven, Log, All);

FString HavenStore::GetPath() { return FPaths::ProjectSavedDir() / TEXT("SaveGames/Haven.json"); }

FString HavenStore::Write(const FHavenBook& Content)
{
	FString Text;
	FJsonObjectConverter::UStructToJsonObjectString(Content, Text);
	return Text;
}

bool HavenStore::Read(const FString& Text, FHavenBook& Out)
{
	FHavenBook Content;
	if (!FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Content)) { return false; }
	Content.Limit();
	Out = MoveTemp(Content);
	return true;
}

FHavenBook HavenStore::Load(const FString& Path)
{
	FHavenBook Content;
	FString Text;
	if (!FPaths::FileExists(Path)) { return Content; }
	if (!FFileHelper::LoadFileToString(Text, *Path) || !Read(Text, Content))
	{
		UE_LOG(LogHaven, Warning, TEXT("%s kan ikke leses, og legges til side."), *Path);
		IFileManager::Get().Move(*(Path + TEXT(".unreadable")), *Path);
	}
	return Content;
}

bool HavenStore::Save(const FString& Path, const FHavenBook& Content)
{
	const FString New = Path + TEXT(".new");
	const bool bSaved = FFileHelper::SaveStringToFile(Write(Content), *New, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) && IFileManager::Get().Move(*Path, *New);
	if (!bSaved) { UE_LOG(LogHaven, Warning, TEXT("%s kunne ikke lagres."), *Path); }
	return bSaved;
}
