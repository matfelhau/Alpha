#include "RecordBook.h"

namespace
{
	int32 Plus(int32 Now, int32 More)
	{
		return static_cast<int32>(FMath::Min<int64>(static_cast<int64>(Now) + FMath::Max(0, More), RecordRules::MaxAmount));
	}

	void Hold(int32& Number) { Number = FMath::Clamp(Number, 0, RecordRules::MaxAmount); }
	void Hold(float& Number) { Number = FMath::IsFinite(Number) ? FMath::Clamp(Number, 0.f, static_cast<float>(RecordRules::MaxAmount)) : 0.f; }
}

bool RecordRules::Counts(const FRunRecord& Run)
{
	return !Run.Character.IsNone() && FMath::IsFinite(Run.Seconds) && Run.Seconds >= MinSeconds;
}

TConstArrayView<int32> RecordRules::GetMarks(EHordeKind Kind)
{
	static const int32 Common[NumMarks] = { 100, 1000, 5000, 20000, 50000 };
	static const int32 Rare[NumMarks] = { 10, 100, 500, 1500, 5000 };
	static const int32 Boss[NumMarks] = { 1, 10, 25, 50, 100 };
	if (EnemyKinds::IsBoss(Kind)) { return Boss; }
	return Kind == EHordeKind::Gloamling || Kind == EHordeKind::Skitter ? Common : Rare;
}

int32 RecordRules::CountMarks(EHordeKind Kind, int32 Kills)
{
	int32 Count = 0;
	for (const int32 Needed : GetMarks(Kind)) { Count += Kills >= Needed ? 1 : 0; }
	return Count;
}

FName RecordRules::GetKey(EHordeKind Kind)
{
	switch (Kind)
	{
	case EHordeKind::Gloamling: return TEXT("Gloamling");
	case EHordeKind::Skitter: return TEXT("Skitter");
	case EHordeKind::Thornback: return TEXT("Thornback");
	case EHordeKind::Lancer: return TEXT("Lancer");
	case EHordeKind::Lampwisp: return TEXT("Lampwisp");
	case EHordeKind::Bellwether: return TEXT("Bellwether");
	case EHordeKind::MotherLantern: return TEXT("MotherLantern");
	default: return NAME_None;
	}
}

FName RecordRules::GetKey(EHordeElement Element)
{
	switch (Element)
	{
	case EHordeElement::Fire: return TEXT("Fire");
	case EHordeElement::Sound: return TEXT("Sound");
	case EHordeElement::Bloom: return TEXT("Bloom");
	case EHordeElement::Water: return TEXT("Water");
	case EHordeElement::Time: return TEXT("Time");
	case EHordeElement::Gravity: return TEXT("Gravity");
	case EHordeElement::Magnetism: return TEXT("Magnetism");
	case EHordeElement::Ink: return TEXT("Ink");
	default: return NAME_None;
	}
}

EHordeElement RecordRules::GetElement(FName Key)
{
	for (int32 Index = 0; Index <= static_cast<int32>(EHordeElement::Ink); ++Index)
	{
		if (GetKey(static_cast<EHordeElement>(Index)) == Key) { return static_cast<EHordeElement>(Index); }
	}
	return EHordeElement::Fire;
}

bool FRecordBook::Add(const FRunRecord& Run, const FDateTime& Now)
{
	if (!RecordRules::Counts(Run)) { return false; }

	int32 Bosses = 0;
	for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
	{
		const EHordeKind Kind = static_cast<EHordeKind>(Index);
		const int32 Count = Run.KillsByKind[Index];
		if (Count <= 0) { continue; }
		FEnemyRecord& Enemy = Enemies.FindOrAdd(RecordRules::GetKey(Kind));
		if (Enemy.Met.GetTicks() == 0) { Enemy.Met = Now; }
		Enemy.Kills = Plus(Enemy.Kills, Count);
		if (EnemyKinds::IsBoss(Kind)) { Bosses += Count; }
		if (Count > Enemy.MostInRun)
		{
			Enemy.MostInRun = Count;
			if (!EnemyKinds::IsBoss(Kind)) { Enemy.BestCharacter = Run.Character; }
		}
	}
	TArray<FName> Beaten;
	for (const FBossFight& Fight : Run.Fights)
	{
		const FName Key = RecordRules::GetKey(Fight.Kind);
		if (Key.IsNone()) { continue; }
		FEnemyRecord& Enemy = Enemies.FindOrAdd(Key);
		if (Enemy.Met.GetTicks() == 0) { Enemy.Met = Now; }
		if (Fight.bDefeated)
		{
			Beaten.Add(Key);
			if (Fight.Seconds > 0.f && (Enemy.Fastest <= 0.f || Fight.Seconds < Enemy.Fastest))
			{
				Enemy.Fastest = Fight.Seconds;
				Enemy.BestCharacter = Run.Character;
			}
		}
		else if (Run.bDied) { Enemy.Losses = Plus(Enemy.Losses, 1); }
	}

	FCharacterRecord& Character = Characters.FindOrAdd(Run.Character);
	Character.Runs = Plus(Character.Runs, 1);
	if (!Run.bStory) { Character.Best = FMath::Max(Character.Best, Run.Seconds); }
	Character.Kills = Plus(Character.Kills, Run.Kills);
	Character.Bosses = Plus(Character.Bosses, Bosses);
	const FName Element = RecordRules::GetKey(Run.Element);
	if (Run.bDied && Run.Seconds >= RecordRules::CompletedSeconds && !Element.IsNone())
	{
		int32& Completed = Character.Completed.FindOrAdd(Element);
		Completed = Plus(Completed, 1);
	}
	Seconds += Run.Seconds;
	if (!Run.bStory && Run.Seconds > Longest.Seconds) { Longest = FBestRun{ Run.Character, Run.Seconds, Run.Level, Run.Kills, Beaten }; }
	return true;
}

int32 FRecordBook::GetRuns() const
{
	int32 Sum = 0;
	for (const TPair<FName, FCharacterRecord>& Entry : Characters) { Sum = Plus(Sum, Entry.Value.Runs); }
	return Sum;
}

int32 FRecordBook::GetKills() const
{
	int32 Sum = 0;
	for (const TPair<FName, FCharacterRecord>& Entry : Characters) { Sum = Plus(Sum, Entry.Value.Kills); }
	return Sum;
}

int32 FRecordBook::GetBosses() const
{
	int32 Sum = 0;
	for (const TPair<FName, FCharacterRecord>& Entry : Characters) { Sum = Plus(Sum, Entry.Value.Bosses); }
	return Sum;
}

int32 FRecordBook::GetCompleted(FName Character, EHordeElement Element) const
{
	const FCharacterRecord* Found = Characters.Find(Character);
	const int32* Completed = Found ? Found->Completed.Find(RecordRules::GetKey(Element)) : nullptr;
	return Completed ? *Completed : 0;
}

const FEnemyRecord& FRecordBook::GetEnemy(EHordeKind Kind) const
{
	static const FEnemyRecord None;
	const FEnemyRecord* Enemy = Enemies.Find(RecordRules::GetKey(Kind));
	return Enemy ? *Enemy : None;
}

void FRecordBook::Limit()
{
	for (TPair<FName, FCharacterRecord>& Entry : Characters)
	{
		Hold(Entry.Value.Runs);
		Hold(Entry.Value.Best);
		Hold(Entry.Value.Kills);
		Hold(Entry.Value.Bosses);
		for (TPair<FName, int32>& Element : Entry.Value.Completed) { Hold(Element.Value); }
	}
	for (TPair<FName, FEnemyRecord>& Entry : Enemies)
	{
		Hold(Entry.Value.Kills);
		Hold(Entry.Value.MostInRun);
		Hold(Entry.Value.Fastest);
		Hold(Entry.Value.Losses);
		const int64 Ticks = Entry.Value.Met.GetTicks();
		if (Ticks < 0 || Ticks > FDateTime::MaxValue().GetTicks()) { Entry.Value.Met = FDateTime(0); }
	}
	Hold(Longest.Seconds);
	Hold(Longest.Level);
	Hold(Longest.Kills);
	Rush.Limit();
	Seconds = FMath::IsFinite(Seconds) ? FMath::Clamp(Seconds, 0.0, 1.0e12) : 0.0;
}
