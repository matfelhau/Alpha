#include "MenyVersjoner.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogVersjoner, Log, All);

TArray<FMenyVersjon> MenyVersjoner::Parse(const FString& Json)
{
	TArray<FMenyVersjon> Versions;
	TArray<TSharedPtr<FJsonValue>> Entries;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Entries)) { return Versions; }
	for (const TSharedPtr<FJsonValue>& Entry : Entries)
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		if (!Entry.IsValid() || !Entry->TryGetObject(Object)) { continue; }
		FMenyVersjon Version;
		(*Object)->TryGetStringField(TEXT("version"), Version.Version);
		if (Version.Version.IsEmpty()) { continue; }
		(*Object)->TryGetStringField(TEXT("date"), Version.Date);
		(*Object)->TryGetStringField(TEXT("title"), Version.Title);
		(*Object)->TryGetStringArrayField(TEXT("changes"), Version.Changes);
		Versions.Add(MoveTemp(Version));
	}
	return Versions;
}

const TArray<FMenyVersjon>& MenyVersjoner::All()
{
	static const TArray<FMenyVersjon> Versions = []
	{
		const FString File = FPaths::ProjectConfigDir() / TEXT("Versions.json");
		FString Json;
		TArray<FMenyVersjon> Read;
		if (FFileHelper::LoadFileToString(Json, *File)) { Read = Parse(Json); }
		// Loggen er bare til aa lese, saa spillet gaar som vanlig uten den.
		if (Read.Num() == 0) { UE_LOG(LogVersjoner, Warning, TEXT("Fant ingen versjoner i %s"), *File); }
		return Read;
	}();
	return Versions;
}

FString MenyVersjoner::GetCurrent()
{
	return All().Num() > 0 ? All()[0].Version : FString();
}
