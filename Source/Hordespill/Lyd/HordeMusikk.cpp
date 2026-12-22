#include "HordeMusikk.h"

#include "../BossManager.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../Meny/MenyActor.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "HordeLyd.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(LogMusikk, Log, All);

namespace
{
	/** Volum 0 kan stoppe en lyd helt. Dette hoeres ikke, og holder sporet i gang. */
	constexpr float Silent = 0.0001f;
}

FString UHordeMusikk::GetAssetPath(EMusikk InTrack)
{
	const TCHAR* Name = FMusikkRegler::GetName(InTrack);
	return Name ? FString(TEXT("/Game/Lyd/Musikk/")) + Name : FString();
}

bool UHordeMusikk::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UHordeMusikk::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHordeMusikk, STATGROUP_Tickables);
}

void UHordeMusikk::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	// Som UHordeLyd: bilder og maalinger kjoeres mens noen spiller eller jobber paa maskinen.
	const bool bPlayed = AMenyActor::IsWanted() && !AMenyActor::IsPhotographing();
	if (!bPlayed && !FParse::Param(FCommandLine::Get(), TEXT("HordeLyd"))) { return; }
	if (!World.GetAuthGameMode<AHordeGameMode>()) { return; }

	Songs.SetNum(static_cast<int32>(EMusikk::Count));
	for (int32 Index = static_cast<int32>(EMusikk::Menu); Index < Songs.Num(); ++Index)
	{
		const FString Path = GetAssetPath(static_cast<EMusikk>(Index));
		Songs[Index] = FPackageName::DoesPackageExist(Path) ? LoadObject<USoundBase>(nullptr, *Path) : nullptr;
		if (Songs[Index]) { bActive = true; }
		else { UE_LOG(LogMusikk, Warning, TEXT("MUSIKK mangler %s"), *Path); }
	}
}

void UHordeMusikk::Deinitialize()
{
	if (Leaving) { Leaving->Stop(); }
	if (Player) { Player->Stop(); }
	Leaving = nullptr;
	Player = nullptr;
	bActive = false;
	Super::Deinitialize();
}

bool UHordeMusikk::Read(FMusikkBilde& Out) const
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Horde) { return false; }
	if (const AMenyActor* Menu = GameMode->GetMenu())
	{
		Out.bBeforeRun = Menu->IsBeforeRun();
		Out.bResult = Menu->GetFlow().GetRoot() == EMenyside::Result;
		Out.bHeld = Menu->IsPaused();
	}
	Out.bRunOver = GameMode->IsRunOver();
	Out.Alive = Horde->GetAliveCount();
	if (const ABossManager* Bosses = Horde->GetBosses())
	{
		EHordeKind Kind;
		FVector2f Place;
		FString Text;
		Out.bBoss = Bosses->GetBossPlace(Kind, Place) || Bosses->GetAnnouncement(Text) > 0.f;
	}
	return true;
}

void UHordeMusikk::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FMusikkBilde Now;
	if (!Read(Now)) { return; }
	const EMusikk Wanted = Rules.Step(Now, GetWorld()->DeltaRealTimeSeconds);
	const float Loud = FMath::Max(Silent, FMusikkRegler::GetVolume(Now) * UHordeLyd::GetGroupVolume(ELydgruppe::Music));
	if (Wanted != Track)
	{
		Volume = Loud;
		Change(Wanted);
	}
	else if (!FMath::IsNearlyEqual(Loud, Volume, 0.001f))
	{
		Volume = Loud;
		if (Player) { Player->AdjustVolume(MusikkRules::VolumeFade, Volume); }
	}
}

double UHordeMusikk::GetPlace() const
{
	const USoundBase* Song = Songs.IsValidIndex(static_cast<int32>(Track)) ? Songs[static_cast<int32>(Track)] : nullptr;
	// En lyd i ring sier at den varer evig, saa lengden kommer fra slagene.
	return Song ? FPlatformTime::Seconds() - Started : 0.0;
}

double UHordeMusikk::GetBeatRate(double ClockBeats) const
{
	const bool bPlaying = Player && Track != EMusikk::None && Track != EMusikk::Menu;
	return bPlaying ? FMusikkRegler::GetBeatRate(ClockBeats, GetPlace() * MusikkRules::BeatsPerMinute / 60.0) : 1.0;
}

void UHordeMusikk::Change(EMusikk Wanted)
{
	const bool bSame = Player && FMusikkRegler::IsSameSong(Track, Wanted);
	const double Place = bSame ? FMath::Fmod(GetPlace(), FMusikkRegler::GetLoopSeconds(Wanted)) : 0.0;
	if (Player)
	{
		Player->bAutoDestroy = true;
		Player->FadeOut(bSame ? MusikkRules::SameSongFade : Wanted == EMusikk::None ? MusikkRules::StopFade : MusikkRules::ChangeFade, 0.f);
		Leaving = Player;
	}
	Player = nullptr;
	Track = Wanted;
	USoundBase* Song = Songs[static_cast<int32>(Wanted)];
	if (!Song) { return; }
	Player = UGameplayStatics::CreateSound2D(this, Song, 1.f, 1.f, 0.f, nullptr, false, false);
	if (!Player) { return; }
	// Skal aldri vike for lydene i en stor horde.
	Player->bOverridePriority = true;
	Player->Priority = 100.f;
	Player->FadeIn(bSame ? MusikkRules::SameSongFade : 0.02f, Volume, static_cast<float>(Place));
	Started = FPlatformTime::Seconds() - Place;
	UE_LOG(LogMusikk, Verbose, TEXT("MUSIKK %s fra %.1f"), FMusikkRegler::GetName(Wanted), Place);
}
