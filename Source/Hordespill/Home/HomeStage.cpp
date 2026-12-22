#include "HomeStage.h"

#include "../Haven/HavenStage.h"
#include "../HordeGameMode.h"
#include "../LandskapActor.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyFigurer.h"
#include "../Meny/MenyMelding.h"
#include "../Meny/MenyVersjoner.h"
#include "Engine/World.h"
#include "HomeKeeper.h"
#include "HomePages.h"
#include "HomeTeam.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

namespace
{
	constexpr float LightSeconds = 0.8f;
	/** Hovedmenyen faar staa litt alene foer kortet kommer. */
	constexpr float VersionWait = 0.8f;

	/** Spillet er brukt foer, ogsaa i en versjon uten lagret framgang. */
	bool HasPlayedBefore()
	{
		int32 Volume = 0;
		return FPaths::FileExists(FPaths::ProjectSavedDir() / TEXT("SaveGames/Progress.sav")) || FPaths::FileExists(FPaths::ProjectSavedDir() / TEXT("SaveGames/Statistics.sav"))
			|| (GConfig && GConfig->GetInt(TEXT("/Script/Hordespill.InnstillingLagring"), TEXT("MasterVolume"), Volume, GGameUserSettingsIni));
	}
}

bool UHomeStage::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UHomeStage::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHomeStage, STATGROUP_Tickables);
}

void UHomeStage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(GetWorld());
	AMenyActor* Menu = GameMode ? GameMode->GetMenu() : nullptr;
	if (!Menu) { return; }
	UHavenStage* Haven = GetWorld()->GetSubsystem<UHavenStage>();
	bHaven = Haven && Haven->Follow(*Menu);
	TickLight(*Menu, DeltaSeconds);
	TickTeam(*Menu, DeltaSeconds);
	TickNews(*Menu);
}

void UHomeStage::TickLight(const AMenyActor& Menu, float DeltaSeconds)
{
	const UHomeKeeper* Keeper = UHomeKeeper::Get(this);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(GetWorld());
	ALandskapActor* Landscape = Cast<ALandskapActor>(GameMode->GetArena());
	if (!Keeper || !Landscape) { return; }
	// Resultatet hoerer til runden, og er om dagen.
	EMenuScene Wanted = Menu.IsBeforeRun() ? MenuScene::Find(Keeper->GetHome().Scene) : EMenuScene::Day;
	if (bHaven) { Wanted = GetWorld()->GetSubsystem<UHavenStage>()->GetScene(Wanted); }
	if (Scene != Wanted)
	{
		const bool bFirst = Scene == EMenuScene::Count;
		Scene = Wanted;
		From = Light;
		// Menyen kommer tilbake bak en svart skjerm, og der skal ikke lyset gli.
		Way = bFirst || !Menu.IsBeforeRun() || Menu.GetCurtain() > 0.f ? 1.f : 0.f;
	}
	else if (Way >= 1.f) { return; }
	else { Way = FMath::Min(1.f, Way + DeltaSeconds / LightSeconds); }
	Light = MenuScene::Blend(From, MenuScene::GetLight(Scene), FMath::SmoothStep(0.f, 1.f, Way));
	Landscape->SetMenuScene(Light);
}

void UHomeStage::TickTeam(const AMenyActor& Menu, float DeltaSeconds)
{
	if (!Menu.IsBeforeRun())
	{
		if (Team) { Team->SetShown(false); }
		return;
	}
	if (!Team) { Team = GetWorld()->SpawnActor<AHomeTeam>(); }
	if (bHaven && Team)
	{
		Team->UpdateCast(GetWorld()->GetSubsystem<UHavenStage>()->GetCast(), DeltaSeconds);
		return;
	}
	const EMenyside Side = Menu.GetFlow().GetSide();
	const bool bEntering = Side == EMenyside::Entering;
	// Paa sidene med eget utsnitt staar innholdet der laget ellers ville staatt.
	const FMenySide* Page = MenyMelding::FindSide(Side);
	const bool bMain = Side == EMenyside::Main || Side == EMenyside::Settings || Side == EMenyside::Updates || (Page && !Page->View && !Menu.GetFlow().IsBrowsing());
	// Fra tittelen byttes figuren mens skjermen er svart, og laget kommer samtidig.
	const bool bBehindBlack = Side == EMenyside::Main && Menu.GetCurtain() > 0.f && Menu.GetSideTime() < 0.11f;
	if (Team) { Team->UpdateTeam(MenyFigurer::GetSelected(&Menu), (bMain || bEntering) && !bBehindBlack, bEntering, DeltaSeconds); }
}

void UHomeStage::TickNews(AMenyActor& Menu)
{
	UHomeKeeper* Keeper = UHomeKeeper::Get(this);
	if (!Keeper) { return; }
	const EMenyside Side = Menu.GetFlow().GetSide();
	if (LastSide != static_cast<int32>(Side))
	{
		LastSide = static_cast<int32>(Side);
		if (Side == EMenyside::Main) { Keeper->RefreshNews(); }
		else if (Side == EMenyside::Characters) { Keeper->MarkSeen(News::Characters); }
		else if (const FMenySide* Page = MenyMelding::FindSide(Side)) { Keeper->MarkSeen(Page->Id); }
	}
	if (bVersionChecked || Side != EMenyside::Main || Menu.GetSideTime() < VersionWait || AMenyActor::IsPhotographing()) { return; }
	bVersionChecked = true;
	const FString Current = MenyVersjoner::GetCurrent();
	const FHomeBook& Home = Keeper->GetHome();
	const bool bShow = News::ShouldShowVersion(Home, Current, HasPlayedBefore());
	if (Home.Version.IsEmpty() || News::IsNewer(Current, Home.Version))
	{
		FHomeBook Next = Home;
		Next.Version = Current;
		Keeper->SetHome(Next);
	}
	if (bShow) { Menu.OpenPage(HomePages::WhatsNew); }
}
