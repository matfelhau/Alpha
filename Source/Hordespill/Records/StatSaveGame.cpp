#include "StatSaveGame.h"

#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"

DEFINE_LOG_CATEGORY_STATIC(LogStatSave, Log, All);

namespace StatSavePriv
{
	constexpr int32 SumSize = sizeof(uint32);

	const UStatSaveGame* Load(const FString& Slot)
	{
		TArray<uint8> Bytes;
		if (!UGameplayStatics::DoesSaveGameExist(Slot, 0) || !UGameplayStatics::LoadDataFromSlot(Bytes, Slot, 0) || Bytes.Num() <= SumSize) { return nullptr; }
		uint32 Sum = 0;
		const int32 Length = Bytes.Num() - SumSize;
		FMemory::Memcpy(&Sum, Bytes.GetData() + Length, SumSize);
		Bytes.SetNum(Length);
		// Unreal leser hodet uten aa sjekke det, saa en halv eller oedelagt fil maa stoppes her.
		if (FCrc::MemCrc32(Bytes.GetData(), Length) != Sum) { return nullptr; }
		const UStatSaveGame* Save = Cast<UStatSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
		return Save && Save->Version > 0 ? Save : nullptr;
	}
}

FRunHistory UStatSaveGame::Read(const FString& Slot)
{
	const UStatSaveGame* Save = StatSavePriv::Load(Slot);
	if (!Save)
	{
		TArray<uint8> Bytes;
		if (UGameplayStatics::DoesSaveGameExist(Slot, 0) && UGameplayStatics::LoadDataFromSlot(Bytes, Slot, 0))
		{
			UE_LOG(LogStatSave, Warning, TEXT("Statistikken i %s kan ikke leses. Proever kopien."), *Slot);
			UGameplayStatics::SaveDataToSlot(Bytes, GetUnreadable(Slot), 0);
		}
		Save = StatSavePriv::Load(GetBackup(Slot));
	}
	if (!Save) { return FRunHistory(); }
	FRunHistory History{ Save->Records, Save->Stats };
	History.Records.Limit();
	History.Stats.Limit();
	return History;
}

bool UStatSaveGame::Write(const FString& Slot, const FRunHistory& History)
{
	UStatSaveGame* Save = NewObject<UStatSaveGame>();
	Save->Version = 1;
	Save->Records = History.Records;
	Save->Stats = History.Stats;
	TArray<uint8> Bytes;
	const bool bPacked = UGameplayStatics::SaveGameToMemory(Save, Bytes);
	const uint32 Sum = FCrc::MemCrc32(Bytes.GetData(), Bytes.Num());
	Bytes.Append(reinterpret_cast<const uint8*>(&Sum), sizeof(Sum));
	if (!bPacked || !UGameplayStatics::SaveDataToSlot(Bytes, Slot, 0))
	{
		UE_LOG(LogStatSave, Warning, TEXT("Statistikken kunne ikke lagres i %s."), *Slot);
		return false;
	}
	UGameplayStatics::SaveDataToSlot(Bytes, GetBackup(Slot), 0);
	return true;
}
