#include "ProgressSaveGame.h"

#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"

DEFINE_LOG_CATEGORY_STATIC(LogProgress, Log, All);

namespace
{
	void KeepCopy(const FString& From, const FString& To)
	{
		TArray<uint8> Bytes;
		if (UGameplayStatics::LoadDataFromSlot(Bytes, From, 0)) { UGameplayStatics::SaveDataToSlot(Bytes, To, 0); }
	}

	UProgressSaveGame* Load(const FString& Slot)
	{
		TArray<uint8> Bytes;
		constexpr int32 SumSize = sizeof(uint32);
		if (!UGameplayStatics::DoesSaveGameExist(Slot, 0) || !UGameplayStatics::LoadDataFromSlot(Bytes, Slot, 0) || Bytes.Num() <= SumSize) { return nullptr; }
		uint32 Sum = 0;
		const int32 Length = Bytes.Num() - SumSize;
		FMemory::Memcpy(&Sum, Bytes.GetData() + Length, SumSize);
		Bytes.SetNum(Length);
		// Unreal leser hodet uten aa sjekke det, saa en halv eller oedelagt fil maa stoppes her.
		if (FCrc::MemCrc32(Bytes.GetData(), Length) != Sum) { return nullptr; }
		UProgressSaveGame* Save = Cast<UProgressSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
		return Save && Save->Version > 0 ? Save : nullptr;
	}
}

FWallet UProgressSaveGame::Read(const FString& Slot)
{
	// Filen framgangen faktisk ble lest fra.
	FString Source = Slot;
	const UProgressSaveGame* Save = Load(Source);
	if (!Save)
	{
		if (UGameplayStatics::DoesSaveGameExist(Slot, 0))
		{
			UE_LOG(LogProgress, Warning, TEXT("Framgangen i %s kan ikke leses. Proever kopien."), *Slot);
			KeepCopy(Slot, GetUnreadable(Slot));
		}
		Source = GetBackup(Slot);
		Save = Load(Source);
	}
	if (!Save) { return FWallet(); }
	if (Save->Version > CurrentVersion) { KeepCopy(Source, GetNewer(Slot, Save->Version)); }
	FWallet Wallet = Save->Wallet;
	Wallet.Limit();
	return Wallet;
}

bool UProgressSaveGame::Write(const FString& Slot, const FWallet& Wallet, int32 WrittenVersion)
{
	UProgressSaveGame* Save = NewObject<UProgressSaveGame>();
	Save->Version = WrittenVersion;
	Save->Wallet = Wallet;
	TArray<uint8> Bytes;
	const bool bPacked = UGameplayStatics::SaveGameToMemory(Save, Bytes);
	const uint32 Sum = FCrc::MemCrc32(Bytes.GetData(), Bytes.Num());
	Bytes.Append(reinterpret_cast<const uint8*>(&Sum), sizeof(Sum));
	if (!bPacked || !UGameplayStatics::SaveDataToSlot(Bytes, Slot, 0))
	{
		UE_LOG(LogProgress, Warning, TEXT("Framgangen kunne ikke lagres i %s."), *Slot);
		return false;
	}
	UGameplayStatics::SaveDataToSlot(Bytes, GetBackup(Slot), 0);
	return true;
}
