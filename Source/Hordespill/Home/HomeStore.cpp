#include "HomeStore.h"

#include "../SaveFile.h"
#include "JsonObjectConverter.h"
#include "Misc/Paths.h"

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

FHomeSave HomeStore::Load(const FString& Path, bool* bLocked)
{
	FHomeSave Content;
	const ESaveFile Result = SaveFile::Load(Path, [&Content](const FString& Text) { return Read(Text, Content); });
	if (bLocked) { *bLocked = Result == ESaveFile::Locked; }
	return Content;
}

bool HomeStore::Save(const FString& Path, const FHomeSave& Content) { return SaveFile::Save(Path, Write(Content)); }
