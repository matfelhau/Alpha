#include "StatSaveGame.h"

#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"

DEFINE_LOG_CATEGORY_STATIC(LogStatSave, Log, All);

UStatSaveGame* FStatStore::Load(const FString& From, bool* bLocked) const
{
	TArray<uint8> Bytes;
	constexpr int32 SumSize = sizeof(uint32);
	if (!Disk->Exists(From)) { return nullptr; }
	if (!Disk->Load(Bytes, From))
	{
		if (bLocked) { *bLocked = true; }
		return nullptr;
	}
	if (Bytes.Num() <= SumSize) { return nullptr; }
	uint32 Sum = 0;
	const int32 Length = Bytes.Num() - SumSize;
	FMemory::Memcpy(&Sum, Bytes.GetData() + Length, SumSize);
	Bytes.SetNum(Length);
	// Unreal leser hodet uten aa sjekke det, saa en halv eller oedelagt fil maa stoppes her.
	if (FCrc::MemCrc32(Bytes.GetData(), Length) != Sum) { return nullptr; }
	UStatSaveGame* Save = Cast<UStatSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
	return Save && Save->Version > 0 ? Save : nullptr;
}

bool FStatStore::KeepCopies()
{
	for (int32 Index = Missing.Num() - 1; Index >= 0; --Index)
	{
		TArray<uint8> Bytes;
		if (Disk->Load(Bytes, Missing[Index].From) && Disk->Save(Bytes, Missing[Index].To)) { Missing.RemoveAt(Index); }
	}
	return Missing.Num() == 0;
}

FRunHistory FStatStore::Read()
{
	Missing.Reset();
	bWaiting = false;
	const FString Backup = UStatSaveGame::GetBackup(Slot);
	// Filen statistikken faktisk ble lest fra.
	FString Source = Slot;
	const UStatSaveGame* Save = Load(Source);
	if (!Save)
	{
		if (Disk->Exists(Slot))
		{
			UE_LOG(LogStatSave, Warning, TEXT("Statistikken i %s kan ikke leses. Proever kopien."), *Slot);
			Missing.Add({ Slot, UStatSaveGame::GetUnreadable(Slot) });
		}
		Source = Backup;
		Save = Load(Source);
		// Kopien kan vaere den eneste hele, selv om den ikke lot seg lese akkurat naa.
		if (!Save && Disk->Exists(Backup)) { Missing.Add({ Backup, UStatSaveGame::GetUnreadable(Backup) }); }
	}
	if (Save && Save->Version > UStatSaveGame::CurrentVersion) { Missing.Add({ Source, UStatSaveGame::GetNewer(Slot, Save->Version) }); }
	KeepCopies();
	if (!Save) { return FRunHistory(); }
	FRunHistory History{ Save->Records, Save->Stats };
	bWaiting = Save->Version < UStatSaveGame::FirstRush;
	Recover(History);
	History.Records.Limit();
	History.Stats.Limit();
	return History;
}

bool FStatStore::Recover(FRunHistory& History)
{
	const UStatSaveGame* Kept = nullptr;
	for (int32 Newer = UStatSaveGame::CurrentVersion; bWaiting && !Kept && Newer >= UStatSaveGame::FirstRush; --Newer)
	{
		bool bLocked = false;
		Kept = Load(UStatSaveGame::GetNewer(Slot, Newer), &bLocked);
		// Skrives filen i det nye formatet naa, blir rekordene aldri hentet.
		if (bLocked)
		{
			UE_LOG(LogStatSave, Warning, TEXT("Boss Rush i %s kan ikke hentes ennaa."), *Slot);
			return false;
		}
	}
	bWaiting = false;
	if (!Kept) { return true; }
	UE_LOG(LogStatSave, Display, TEXT("Boss Rush i %s er hentet fra kopien."), *Slot);
	History.Records.Rush.Merge(Kept->Records.Rush);
	return true;
}

bool FStatStore::Write(const FRunHistory& History, int32 Version)
{
	if (bWaiting || !KeepCopies())
	{
		UE_LOG(LogStatSave, Warning, TEXT("Statistikken i %s er ikke tatt vare paa ennaa, saa ingenting skrives over den."), *Slot);
		return false;
	}
	UStatSaveGame* Save = NewObject<UStatSaveGame>();
	Save->Version = Version;
	Save->Records = History.Records;
	Save->Stats = History.Stats;
	TArray<uint8> Bytes;
	const bool bPacked = UGameplayStatics::SaveGameToMemory(Save, Bytes);
	const uint32 Sum = FCrc::MemCrc32(Bytes.GetData(), Bytes.Num());
	Bytes.Append(reinterpret_cast<const uint8*>(&Sum), sizeof(Sum));
	if (!bPacked || !Disk->Save(Bytes, Slot))
	{
		UE_LOG(LogStatSave, Warning, TEXT("Statistikken kunne ikke lagres i %s."), *Slot);
		return false;
	}
	Disk->Save(Bytes, UStatSaveGame::GetBackup(Slot));
	return true;
}
