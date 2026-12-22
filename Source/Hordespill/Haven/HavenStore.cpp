#include "HavenStore.h"

#include "../SaveFile.h"
#include "JsonObjectConverter.h"
#include "Misc/Paths.h"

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

FHavenBook HavenStore::Load(const FString& Path, bool* bLocked)
{
	FHavenBook Content;
	const ESaveFile Result = SaveFile::Load(Path, [&Content](const FString& Text) { return Read(Text, Content); });
	if (bLocked) { *bLocked = Result == ESaveFile::Locked; }
	return Content;
}

bool HavenStore::Save(const FString& Path, const FHavenBook& Content) { return SaveFile::Save(Path, Write(Content)); }
