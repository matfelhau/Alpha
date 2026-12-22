#include "ProgressSaveGame.h"

#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"

DEFINE_LOG_CATEGORY_STATIC(LogProgress, Log, All);

bool FProgressDisk::Exists(const FString& Slot) const { return UGameplayStatics::DoesSaveGameExist(Slot, 0); }
bool FProgressDisk::Load(TArray<uint8>& Bytes, const FString& Slot) const { return UGameplayStatics::LoadDataFromSlot(Bytes, Slot, 0); }
bool FProgressDisk::Save(const TArray<uint8>& Bytes, const FString& Slot) { return UGameplayStatics::SaveDataToSlot(Bytes, Slot, 0); }

UProgressSaveGame* FProgressStore::Load(const FString& From) const
{
	TArray<uint8> Bytes;
	constexpr int32 SumSize = sizeof(uint32);
	if (!Disk->Exists(From) || !Disk->Load(Bytes, From) || Bytes.Num() <= SumSize) { return nullptr; }
	uint32 Sum = 0;
	const int32 Length = Bytes.Num() - SumSize;
	FMemory::Memcpy(&Sum, Bytes.GetData() + Length, SumSize);
	Bytes.SetNum(Length);
	// Unreal leser hodet uten aa sjekke det, saa en halv eller oedelagt fil maa stoppes her.
	if (FCrc::MemCrc32(Bytes.GetData(), Length) != Sum) { return nullptr; }
	UProgressSaveGame* Save = Cast<UProgressSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
	return Save && Save->Version > 0 ? Save : nullptr;
}

bool FProgressStore::KeepCopies()
{
	for (int32 Index = Missing.Num() - 1; Index >= 0; --Index)
	{
		TArray<uint8> Bytes;
		if (Disk->Load(Bytes, Missing[Index].From) && Disk->Save(Bytes, Missing[Index].To)) { Missing.RemoveAt(Index); }
	}
	return Missing.Num() == 0;
}

FProgress FProgressStore::Read()
{
	Missing.Reset();
	// Filen framgangen faktisk ble lest fra.
	FString Source = Slot;
	const UProgressSaveGame* Save = Load(Source);
	if (!Save)
	{
		if (Disk->Exists(Slot))
		{
			UE_LOG(LogProgress, Warning, TEXT("Framgangen i %s kan ikke leses. Proever kopien."), *Slot);
			Missing.Add({ Slot, UProgressSaveGame::GetUnreadable(Slot) });
		}
		Source = UProgressSaveGame::GetBackup(Slot);
		Save = Load(Source);
		if (!Save && Disk->Exists(Source))
		{
			// Den kan vaere hel, men laast akkurat naa. Da er den det eneste som er igjen av framgangen.
			UE_LOG(LogProgress, Warning, TEXT("Kopien i %s kan heller ikke leses."), *Source);
			Missing.Add({ Source, UProgressSaveGame::GetUnreadable(Source) });
		}
	}
	if (Save && Save->Version > UProgressSaveGame::CurrentVersion) { Missing.Add({ Source, UProgressSaveGame::GetNewer(Slot, Save->Version) }); }
	KeepCopies();
	if (!Save) { return FProgress(); }
	FProgress Progress{ Save->Wallet, Save->Summons, Save->Talents, Save->Story, Save->Challenges };
	Recover(Progress, Save->Version);
	Progress.PaidGoals = Save->PaidGoals;
	Progress.Wallet.Limit();
	Progress.Summons.Limit();
	Progress.Talents.Limit();
	Progress.Story.Limit();
	Progress.Challenges.Limit();
	return Progress;
}

void FProgressStore::Recover(FProgress& Progress, int32 Version) const
{
	constexpr int32 FirstStory = 3;
	const UProgressSaveGame* Kept = nullptr;
	for (int32 Newer = UProgressSaveGame::CurrentVersion; !Kept && Newer >= FirstStory && Version < FirstStory; --Newer) { Kept = Load(UProgressSaveGame::GetNewer(Slot, Newer)); }
	if (!Kept) { return; }
	UE_LOG(LogProgress, Display, TEXT("Historien i %s er hentet fra kopien."), *Slot);
	Progress.Story = Kept->Story;
	// Ellers ville figurene fra historien blitt gitt en gang til.
	for (const FName Gift : Kept->Summons.Gifts) { Progress.Summons.Gifts.AddUnique(Gift); }
}

bool FProgressStore::Write(const FProgress& Progress, int32 Version)
{
	if (!KeepCopies())
	{
		UE_LOG(LogProgress, Warning, TEXT("Framgangen i %s er ikke tatt vare paa ennaa, saa ingenting skrives over den."), *Slot);
		return false;
	}
	UProgressSaveGame* Save = NewObject<UProgressSaveGame>();
	Save->Version = Version;
	Save->Wallet = Progress.Wallet;
	Save->Summons = Progress.Summons;
	Save->Talents = Progress.Talents;
	Save->Challenges = Progress.Challenges;
	Save->Story = Progress.Story;
	Save->PaidGoals = Progress.PaidGoals;
	TArray<uint8> Bytes;
	const bool bPacked = UGameplayStatics::SaveGameToMemory(Save, Bytes);
	const uint32 Sum = FCrc::MemCrc32(Bytes.GetData(), Bytes.Num());
	Bytes.Append(reinterpret_cast<const uint8*>(&Sum), sizeof(Sum));
	if (!bPacked || !Disk->Save(Bytes, Slot))
	{
		UE_LOG(LogProgress, Warning, TEXT("Framgangen kunne ikke lagres i %s."), *Slot);
		return false;
	}
	Disk->Save(Bytes, UProgressSaveGame::GetBackup(Slot));
	return true;
}
