#include "Unlocks.h"

#include "../Meny/Figursider/BondSim.h"
#include "CardList.h"
#include "RecordBook.h"
#include "StatBook.h"

FUnlockBase FUnlockBase::Read(const FRecordBook& Records, const FStatBook& Stats)
{
	FUnlockBase Base;
	for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
	{
		const EHordeKind Kind = static_cast<EHordeKind>(Index);
		const FEnemyRecord& Enemy = Records.GetEnemy(Kind);
		if (Enemy.Met.GetTicks() > 0) { Base.Met.Add(RecordRules::GetKey(Kind)); }
		if (EnemyKinds::IsBoss(Kind) && Enemy.Kills > 0) { Base.Beaten.Add(RecordRules::GetKey(Kind)); }
	}
	for (const TPair<FName, FCardRecord>& Entry : Stats.Cards)
	{
		if (Entry.Value.IsFound()) { Base.Cards.Add(Entry.Key); }
	}
	for (const TPair<FName, FCharacterRecord>& Entry : Records.Characters) { Base.Runs.Add(Entry.Key, Entry.Value.Runs); }
	return Base;
}

TArray<FUnlock> FUnlockBase::Compare(const FUnlockBase& Before, const FUnlockBase& After)
{
	TArray<FUnlock> New;
	auto AddNew = [&](EUnlock Type)
	{
		for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
		{
			const FName Key = RecordRules::GetKey(static_cast<EHordeKind>(Index));
			const bool bBeaten = After.Beaten.Contains(Key) && !Before.Beaten.Contains(Key);
			const bool bMet = After.Met.Contains(Key) && !Before.Met.Contains(Key);
			if (Type == EUnlock::Boss ? bBeaten : bMet && !bBeaten) { New.Add({ Type, Key }); }
		}
	};
	AddNew(EUnlock::Boss);
	AddNew(EUnlock::Enemy);
	for (const FCardId& Id : CardList::All())
	{
		const FName Key = CardList::GetKey(Id);
		if (After.Cards.Contains(Key) && !Before.Cards.Contains(Key)) { New.Add({ EUnlock::Card, Key }); }
	}
	for (const TPair<FName, int32>& Entry : After.Runs)
	{
		const int32 Old = Before.Runs.FindRef(Entry.Key);
		for (int32 Pose = 0; Pose < BondRules::NumPoses; ++Pose)
		{
			if (BondRules::IsOpen(EBondGift::Pose, Pose, Entry.Value) && !BondRules::IsOpen(EBondGift::Pose, Pose, Old)) { New.Add({ EUnlock::Pose, Entry.Key, Pose }); }
		}
	}
	return New;
}
