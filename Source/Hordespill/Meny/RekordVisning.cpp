#include "RekordVisning.h"

#include "../GameText.h"
#include "MenyFigurer.h"
#include "RundeVisning.h"

FString Rekordtekst::GetName(EHordeKind Kind)
{
	switch (Kind)
	{
	case EHordeKind::Gloamling: return GameText::Gloamling;
	case EHordeKind::Skitter: return GameText::Skitter;
	case EHordeKind::Thornback: return GameText::Thornback;
	case EHordeKind::Lancer: return GameText::Lancer;
	case EHordeKind::Lampwisp: return GameText::Lampwisp;
	case EHordeKind::Bellwether: return GameText::Bellwether;
	case EHordeKind::MotherLantern: return GameText::MotherLantern;
	default: return GameText::Unknown;
	}
}

namespace
{
	FString GetAbout(EHordeKind Kind)
	{
		switch (Kind)
		{
		case EHordeKind::Gloamling: return GameText::AboutGloamling;
		case EHordeKind::Skitter: return GameText::AboutSkitter;
		case EHordeKind::Thornback: return GameText::AboutThornback;
		case EHordeKind::Lancer: return GameText::AboutLancer;
		case EHordeKind::Lampwisp: return GameText::AboutLampwisp;
		case EHordeKind::Bellwether: return GameText::AboutBellwether;
		case EHordeKind::MotherLantern: return GameText::AboutMotherLantern;
		default: return FString();
		}
	}
}

FString Rekordtekst::Played(double Seconds)
{
	const int64 Minutes = static_cast<int64>(FMath::Max(0.0, Seconds) / 60.0);
	return GameText::PlayedFor(static_cast<int32>(FMath::Min<int64>(Minutes / 60, MAX_int32)), static_cast<int32>(Minutes % 60));
}

FString Rekordtekst::Date(const FDateTime& When, int32 ThisYear)
{
	static const TCHAR* const Months[] = { TEXT("Jan"), TEXT("Feb"), TEXT("Mar"), TEXT("Apr"), TEXT("May"), TEXT("Jun"), TEXT("Jul"), TEXT("Aug"), TEXT("Sep"), TEXT("Oct"), TEXT("Nov"), TEXT("Dec") };
	const FString Day = FString::Printf(TEXT("%s %d"), Months[FMath::Clamp(When.GetMonth(), 1, 12) - 1], When.GetDay());
	return When.GetYear() == ThisYear ? Day : FString::Printf(TEXT("%s, %d"), *Day, When.GetYear());
}

FString Rekordtekst::GetCharacter(FName Id)
{
	const FMenyFigur* Figure = MenyFigurer::All().FindByPredicate([Id](const FMenyFigur& Entry) { return Entry.Id == Id; });
	return Figure ? Figure->Name : FString();
}

FRekordVisning FRekordVisning::Read(const FRecordBook& Book)
{
	FRekordVisning View;
	View.Longest = Book.Longest;
	View.Runs = Book.GetRuns();
	View.Kills = Book.GetKills();
	View.Bosses = Book.GetBosses();
	View.Seconds = Book.Seconds;

	const TArray<FMenyFigur>& All = MenyFigurer::All();
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		const FCharacterRecord* Record = Book.Characters.Find(All[Index].Id);
		if (Record && Record->Runs > 0) { View.Figures.Add({ Index, *Record }); }
	}
	View.Figures.StableSort([](const FRekordFigur& A, const FRekordFigur& B) { return A.Record.Runs > B.Record.Runs; });

	const int32 ThisYear = FDateTime::Now().GetYear();
	for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
	{
		FRekordFiende& Enemy = View.Enemies.AddDefaulted_GetRef();
		Enemy.Kind = static_cast<EHordeKind>(Index);
		const FEnemyRecord& Record = Book.GetEnemy(Enemy.Kind);
		Enemy.bMet = Record.Kills > 0 || Record.Met.GetTicks() > 0;
		if (!Enemy.bMet)
		{
			Enemy.Name = GameText::Unknown;
			Enemy.Text = GameText::NotMet;
			continue;
		}
		Enemy.Name = Rekordtekst::GetName(Enemy.Kind);
		Enemy.Text = GetAbout(Enemy.Kind);
		Enemy.Kills = Record.Kills;
		Enemy.Marks = RecordRules::CountMarks(Enemy.Kind, Record.Kills);
		Enemy.NextMark = Enemy.Marks < RecordRules::NumMarks ? RecordRules::GetMarks(Enemy.Kind)[Enemy.Marks] : 0;
		if (EnemyKinds::IsBoss(Enemy.Kind))
		{
			if (Record.Fastest > 0.f) { Enemy.Facts.Emplace(FString(GameText::FastestWin), RundeTekst::Countdown(FMath::RoundToInt32(Record.Fastest))); }
			if (Record.Losses > 0) { Enemy.Facts.Emplace(FString(GameText::WonAgainstYou), GameText::TimesCount(Record.Losses)); }
		}
		else { Enemy.Facts.Emplace(FString(GameText::MostInOneRun), RundeTekst::Grouped(Record.MostInRun)); }
		const FString Best = Rekordtekst::GetCharacter(Record.BestCharacter);
		if (!Best.IsEmpty()) { Enemy.Facts.Emplace(FString(GameText::YourBest), Best); }
		if (Record.Met.GetTicks() > 0) { Enemy.Facts.Emplace(FString(GameText::FirstMet), Rekordtekst::Date(Record.Met, ThisYear)); }
	}
	return View;
}
