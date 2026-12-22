#include "MenyActor.h"

#include "Algo/Sort.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "../ChestSim.h"
#include "../FireballManager.h"
#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../Home/MainPlaces.h"
#include "../HordeRoster.h"
#include "../IldriFigure.h"
#include "../IldriPawn.h"
#include "../LandskapActor.h"
#include "../PickupManager.h"
#include "../Shop/HordeProgress.h"
#include "../Upgrades/HordeUpgrades.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ImageUtils.h"
#include "InnstillingLagring.h"
#include "Engine/Texture2D.h"
#include "Lag/RundeLagLagring.h"
#include "Framework/Application/SlateApplication.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "MenyNavigasjon.h"
#include "MenyPeker.h"
#include "MenyStil.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RundeResultat.h"
#include "RundeVisning.h"
#include "Figursider/RomScene.h"
#include "ProceduralMeshComponent.h"
#include "VaapenRute.h"
#include "SMenyRot.h"
#include "UnrealClient.h"
#include "Widgets/SViewport.h"

DEFINE_LOG_CATEGORY_STATIC(LogMeny, Log, All);

namespace MenyActorPriv
{
	constexpr float Fov = MainPlaces::Fov;
	static_assert(FMenyInnstillinger::NumParts == URundeLagLagring::Num, "Radene i Settings og ERundedel maa ha det samme");
	/** Doeden skal synes foer resultatet kommer. */
	constexpr float FallSeconds = 1.1f;
	/** Et trykk som var paa vei da kortene kom, skal ikke velge et av dem. */
	constexpr float CardLock = 0.35f;
	constexpr float CurtainSeconds = 0.7f;
	constexpr float OpenSeconds = 1.4f;
	/** Mellom tittelen og hovedmenyen blir skjermen svart et oeyeblikk mens figuren paa forsiden byttes med den valgte. */
	constexpr float CoverSwap = 0.22f;

	/** Avstand, plass paa skjermen (-1 = venstre kant, 1 = hoeyre) og hoeyden kameraet ser paa. */
	FVector GetShot(EMenyside Side)
	{
		switch (Side)
		{
		// Stor til hoeyre, med plass til tittelen og valgene.
		case EMenyside::Title:
		case EMenyside::Main: return MainPlaces::Shot;
		case EMenyside::Characters: return FVector(840.0, 0.03, 112.0); // midt mellom listen og fanene
		// Figuren i hele hoeyden til hoeyre, med plass til tallene.
		case EMenyside::Result: return FVector(610.0, 0.62, 106.0);
		// Tett paa, til hoeyre for navnet.
		case EMenyside::Entering: return FVector(470.0, 0.42, 116.0);
		default: return FVector(660.0, 0.36, 106.0);
		}
	}

	struct FPhoto
	{
		FString Name;
		float Wait;
		/** false = ikke klar, proev igjen neste rute. */
		TFunction<bool(AMenyActor&)> Before;
		/** Kommer det kort mens bildet venter, tas det foerste, og ventetiden begynner paa nytt. */
		bool bWithoutCards = false;
	};

	/** Ekte kort fra logikken, etter at spilleren har faatt minst Taken nivaaer. bFive venter til et kort har 5 stjerner. */
	bool OfferCards(AMenyActor& Menu, int32 Taken, bool bFive)
	{
		const AHordeGameMode* GameMode = AHordeGameMode::Get(&Menu);
		UHordeUpgrades* Upgrades = GameMode ? GameMode->GetUpgrades() : nullptr;
		if (!Upgrades) { return true; }
		if (Menu.GetMaxed().IsOn()) { Menu.Confirm(); return false; }
		const bool bShown = Menu.GetFlow().GetSide() == EMenyside::Upgrade;
		if (!bShown) { Upgrades->AddLevels(1); }
		const bool bHasFive = Menu.GetOffer().ContainsByPredicate([](const FMenyKort& Card) { return Card.Stars == 5; });
		if (Upgrades->GetTotalTaken() >= Taken && (bHasFive || !bFive)) { return Menu.GetFlow().GetSide() == EMenyside::Upgrade; }
		if (bShown) { Menu.PickCard(0); }
		return false;
	}

	/** Ett steg om gangen tilbake til hovedmenyen. true naar den er oppe. */
	bool GoToMain(AMenyActor& Menu)
	{
		if (Menu.GetFlow().GetSide() == EMenyside::Main) { return true; }
		if (Menu.GetFlow().GetDepth() > 0) { Menu.Back(); }
		return false;
	}

	/** Bildene til det som er meldt inn i MenyMelding.h. */
	void AddRegistered(TArray<FPhoto>& Photos)
	{
		for (const FMenySide& Page : TMeldt<FMenySide>::All())
		{
			if (!Page.In.Contains(EMenyside::Main)) { continue; }
			Photos.Add(FPhoto{ TEXT("20_") + Page.Id.ToString(), 2.f, [Id = Page.Id](AMenyActor& Menu)
				{
					if (!GoToMain(Menu)) { return false; }
					Menu.OpenPage(Id);
					return Menu.GetFlow().GetSide() != EMenyside::Main;
				} });
		}
		for (const FMenyFane& Tab : TMeldt<FMenyFane>::All())
		{
			if (Tab.Id.IsNone()) { continue; }
			Photos.Add(FPhoto{ TEXT("21_tab_") + Tab.Id.ToString(), 2.f, [Id = Tab.Id](AMenyActor& Menu)
				{
					if (!GoToMain(Menu)) { return false; }
					Menu.Choose(EMenyvalg::Characters);
					const TOptional<EMenyfane> Wanted = MenyMelding::GetTab(Id);
					if (Wanted.IsSet()) { Menu.ShowTab(Wanted.GetValue()); }
					return true;
				} });
		}
		for (const FMenyBilde& Extra : TMeldt<FMenyBilde>::All())
		{
			if (!Extra.Before) { continue; }
			const int32 After = Photos.IndexOfByPredicate([&Extra](const FPhoto& Photo) { return Photo.Name == Extra.After; });
			Photos.Insert(FPhoto{ Extra.Id.ToString(), Extra.Wait, Extra.Before }, After == INDEX_NONE ? Photos.Num() : After + 1);
		}
	}

	TArray<FPhoto> MakePhotos()
	{
		TArray<FPhoto> Photos = {
			// Shaderne maa bli ferdige foer det foerste bildet.
			{ TEXT("01_title"), 25.f, [](AMenyActor&) { return true; } },
			{ TEXT("02_main"), 3.f, [](AMenyActor& Menu) { Menu.Confirm(); return true; } },
			// Midt i den foerste bevegelsen.
			{ TEXT("03_characters_1"), 2.2f, [](AMenyActor& Menu) { Menu.Choose(EMenyvalg::Characters); return true; } },
			{ TEXT("04_characters_2"), 2.2f, [](AMenyActor& Menu) { Menu.ShowFigure(1); return true; } },
			{ TEXT("05_characters_3"), 3.f, [](AMenyActor& Menu) { Menu.ShowFigure(2); return true; } },
			{ TEXT("05_characters_4"), 3.f, [](AMenyActor& Menu) { Menu.ShowFigure(3); return true; } },
			{ TEXT("05_characters_5"), 3.f, [](AMenyActor& Menu) { Menu.ShowFigure(4); return true; } },
			{ TEXT("05_characters_6"), 3.f, [](AMenyActor& Menu) { Menu.ShowFigure(5); return true; } },
			{ TEXT("05_characters_7"), 3.f, [](AMenyActor& Menu) { Menu.ShowFigure(6); return true; } },
			{ TEXT("05_characters_8"), 3.f, [](AMenyActor& Menu) { Menu.ShowFigure(7); return true; } },
			{ TEXT("05_characters_9"), 3.f, [](AMenyActor& Menu) { Menu.ShowFigure(8); return true; } },
			{ TEXT("05_characters_10"), 3.f, [](AMenyActor& Menu) { Menu.ShowFigure(9); return true; } },
			{ TEXT("05_tab_weapon_0"), 3.f, [](AMenyActor& Menu) { Menu.ShowFigure(0); Menu.ShowTab(EMenyfane::Weapon); return true; } },
			{ TEXT("05_tab_weapon"), 3.f, [](AMenyActor& Menu) { Menu.ShowFigure(1); return true; } },
			{ TEXT("05_tab_weapon_2"), 3.f, [](AMenyActor& Menu) { Menu.ShowFigure(2); return true; } },
			{ TEXT("05_element_before"), 2.f, [](AMenyActor& Menu) { Menu.ShowFigure(0); Menu.ShowTab(EMenyfane::Overview); return true; } },
			// Uten ventetid: samme bilde som byttet skjer i.
			{ TEXT("05_element_switch"), 0.f, [](AMenyActor& Menu) { Menu.MoveOption(1); return true; } },
			{ TEXT("05_element_sound"), 1.5f, [](AMenyActor&) { return true; } },
			{ TEXT("05_element_bloom"), 1.5f, [](AMenyActor& Menu) { Menu.MoveOption(1); return true; } },
			{ TEXT("05_tab_talents"), 3.f, [](AMenyActor& Menu) { Menu.MoveOption(1); Menu.ShowTab(EMenyfane::Talents); return true; } },
			{ TEXT("05_tab_talents_lyric"), 2.f, [](AMenyActor& Menu) { Menu.ShowFigure(1); Menu.MoveOption(1); return true; } },
			// Slik siden blir naar talents kan kjoepes. Tallene er eksempler.
			{ TEXT("05_tab_talents_sample"), 2.f, [](AMenyActor& Menu) { Menu.ShowFigure(0); Menu.ShowSampleTalents({ 3, 2, 1 }, 240); return true; } },
			{ TEXT("05_tab_talents_bought"), 0.5f, [](AMenyActor& Menu) { Menu.Confirm(); return true; } },
			{ TEXT("05_tab_talents_max"), 0.5f, [](AMenyActor& Menu) { Menu.ShowSampleTalents({ 3, 5, 1 }, 0); return true; } },
			{ TEXT("05_tab_awakening"), 1.5f, [](AMenyActor& Menu) { Menu.ShowTab(EMenyfane::Awakening); return true; } },
			// Hovedmenyen skal vise den som er valgt, ikke startfiguren.
			{ TEXT("05_main_lyric"), 2.f, [](AMenyActor& Menu) { Menu.ShowFigure(1); Menu.SelectShownFigure(); Menu.Back(); return true; } },
			{ TEXT("05_main_juniper"), 2.f, [](AMenyActor& Menu) { Menu.ShowFigure(2); Menu.SelectShownFigure(); return true; } },
			{ TEXT("05_main_clementine"), 2.f, [](AMenyActor& Menu) { Menu.ShowFigure(6); Menu.SelectShownFigure(); return true; } },
			{ TEXT("06_entering"), 0.9f, [](AMenyActor& Menu) { Menu.ShowFigure(0); Menu.SelectShownFigure(); Menu.StartRun(); return true; } },
			{ TEXT("06_survive"), 1.55f, [](AMenyActor&) { return true; } },
			{ TEXT("07_run"), 7.f, [](AMenyActor&) { return true; } },
			{ TEXT("08_upgrade"), 1.5f, [](AMenyActor& Menu) { return OfferCards(Menu, 0, false); } },
			// Midt i at kortet med 5 stjerner er snudd, og naar alle ligger der.
			{ TEXT("08_reveal"), 1.45f, [](AMenyActor& Menu) { return OfferCards(Menu, 9, true); } },
			{ TEXT("08_upgrade_later"), 1.2f, [](AMenyActor&) { return true; } },
			{ TEXT("08_flip"), 0.6f, [](AMenyActor& Menu) { Menu.SetFlipping(true); return true; } },
			{ TEXT("08_maxed"), 1.4f, [](AMenyActor& Menu)
				{
					Menu.SetFlipping(false);
					if (Menu.GetMaxed().IsOn()) { return true; }
					const AHordeGameMode* GameMode = AHordeGameMode::Get(&Menu);
					if (Menu.GetFlow().GetSide() == EMenyside::Upgrade) { Menu.PickCard(0); }
					else if (GameMode && GameMode->GetUpgrades()) { GameMode->GetUpgrades()->AddLevels(1); }
					return false;
				} },
			{ TEXT("08_run_later"), 1.f, [](AMenyActor& Menu)
				{
					if (Menu.GetFlow().GetSide() == EMenyside::Upgrade) { Menu.PickCard(0); return false; }
					return true;
				}, true },
			// Rett etter et treff, med lite liv.
			{ TEXT("08_low_health"), 0.35f, [](AMenyActor& Menu)
				{
					if (Menu.GetFlow().GetSide() == EMenyside::Upgrade) { Menu.PickCard(0); return false; }
					const AHordeGameMode* GameMode = AHordeGameMode::Get(&Menu);
					AIldriPawn* Player = GameMode ? GameMode->GetIldri() : nullptr;
					if (Player && !Player->IsAlive()) { return true; }
					return Player && Player->TakeHit(FMath::Max(1.f, Player->GetHealth() - 0.18f * Player->GetMaxHealth()), Player->GetActorLocation() + FVector(-80.0, 100.0, 0.0), EHordeKind::Gloamling);
				}, true },
			// Mens det beste kortet er paa vei, og naar alle er framme.
			{ TEXT("08_chest_opening"), 1.6f, [](AMenyActor& Menu)
				{
					if (Menu.GetFlow().GetSide() == EMenyside::Upgrade) { Menu.PickCard(0); return false; }
					const AHordeGameMode* GameMode = AHordeGameMode::Get(&Menu);
					if (GameMode && GameMode->GetUpgrades()) { Menu.ShowChest(GameMode->GetUpgrades()->GrantRandom(5), GameText::Bellwether); }
					return true;
				} },
			{ TEXT("08_chest"), 2.f, [](AMenyActor&) { return true; } },
			{ TEXT("08_paused"), 1.5f, [](AMenyActor& Menu)
				{
					if (Menu.GetFlow().GetSide() == EMenyside::Chest) { Menu.Confirm(); return false; }
					if (Menu.GetFlow().GetSide() == EMenyside::Upgrade) { Menu.PickCard(0); return false; }
					Menu.Back();
					return true;
				} },
			{ TEXT("09_result"), 4.f, [](AMenyActor& Menu)
				{
					// Venter det kort, gaar Esc bare fram og tilbake mellom dem og pausen.
					if (Menu.IsPaused()) { Menu.SetOffer({}); }
					if (Menu.GetFlow().GetSide() == EMenyside::Paused) { Menu.Back(); }
					const AHordeGameMode* GameMode = AHordeGameMode::Get(&Menu);
					AIldriPawn* Player = GameMode ? GameMode->GetIldri() : nullptr;
					if (Player) { Player->TakeHit(100000.f, Player->GetActorLocation() + FVector(100.0, 0.0, 0.0)); }
					// Rett etter et treff taaler hun alt en liten stund.
					return Player && !Player->IsAlive();
				} },
			{ TEXT("09_result_hits"), 1.f, [](AMenyActor& Menu) { Menu.ShowExampleDeath(); return true; } },
			{ TEXT("09_result_run"), 1.f, [](AMenyActor& Menu) { Menu.ShowRun(true); return true; } },
			{ TEXT("09_result_run_long"), 1.f, [](AMenyActor& Menu) { Menu.SetExampleResult(); return true; } },
			{ TEXT("10_back_in_main"), 3.f, [](AMenyActor& Menu) { Menu.Choose(EMenyvalg::MainMenu); return true; } },
			{ TEXT("11_settings"), 2.f, [](AMenyActor& Menu) { Menu.Choose(EMenyvalg::Settings); return Menu.GetFlow().GetSide() == EMenyside::Settings; } },
			{ TEXT("11_settings_display"), 1.f, [](AMenyActor& Menu) { Menu.ShowSettingsTab(EMenyinnstillingsfane::Display); Menu.Move(-1); return true; } },
			// Uten aa lagre: bildet bytter stoerrelsen, og det neste setter den tilbake.
			{ TEXT("11_settings_text_large"), 1.f, [](AMenyActor& Menu) { Menu.ChangeSetting(EMenyinnstilling::TextSize, 1); return true; } },
			{ TEXT("11_settings_controls"), 1.f, [](AMenyActor& Menu) { Menu.ChangeSetting(EMenyinnstilling::TextSize, -1); Menu.ShowSettingsTab(EMenyinnstillingsfane::Controls); return true; } },
			{ TEXT("11_settings_gameplay"), 1.5f, [](AMenyActor& Menu) { Menu.ShowSettingsTab(EMenyinnstillingsfane::Gameplay); return true; } },
			{ TEXT("12_updates"), 2.f, [](AMenyActor& Menu) { Menu.Back(); Menu.Choose(EMenyvalg::Updates); return true; } },
		};
		AddRegistered(Photos);
		return Photos;
	}

	const TArray<FPhoto>& GetPhotos()
	{
		static const TArray<FPhoto> Photos = MakePhotos();
		return Photos;
	}
}

AMenyActor::AMenyActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	SetRootComponent(Root);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	Camera->SetupAttachment(Root);
	Camera->bUsePawnControlRotation = false;
	Camera->SetFieldOfView(MenyActorPriv::Fov);
	FPostProcessSettings& PP = Camera->PostProcessSettings;
	PP.bOverride_MotionBlurAmount = true;
	PP.MotionBlurAmount = 0.f;
	PP.bOverride_DepthOfFieldFstop = true;
	PP.DepthOfFieldFstop = 1.4f;
	PP.bOverride_DepthOfFieldFocalDistance = true;

	Podium = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Podium"));
	Podium->SetupAttachment(Root);
	Podium->SetUsingAbsoluteLocation(true);
	Podium->SetUsingAbsoluteRotation(true);
	Podium->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Podium->SetVisibility(false);
}

bool AMenyActor::IsPhotographing()
{
	return FParse::Param(FCommandLine::Get(), TEXT("MenyBilder"));
}

bool AMenyActor::IsWanted()
{
	const TCHAR* Line = FCommandLine::Get();
	if (!FApp::CanEverRender()) { return false; }
	if (IsPhotographing()) { return true; }
	FString Ignored;
	const bool bAutomatic = FParse::Param(Line, TEXT("HordeAuto")) || FParse::Param(Line, TEXT("HordeUtenMeny"))
		|| FParse::Value(Line, TEXT("HordeBench="), Ignored) || FParse::Value(Line, TEXT("HordeShots="), Ignored) || FParse::Value(Line, TEXT("HordeNaer="), Ignored);
	return !bAutomatic;
}

void AMenyActor::BeginPlay()
{
	Super::BeginPlay();
	ShownFigure = MenyFigurer::GetSelected(this);
	Shot = MenyActorPriv::GetShot(EMenyside::Title);
	Result = MakeShared<FRundeResultat>();
	if (const UInnstillingLagring* Storage = UInnstillingLagring::Get()) { MenyStil::SetTextScale(FMenyInnstillinger::GetTextScale(Storage->Read().TextSize)); }
	SAssignNew(Widget, SMenyRot, this);
	if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->AddViewportWidgetContent(Widget.ToSharedRef(), 50); }
	if (FSlateApplication::IsInitialized())
	{
		OldNavigation = FSlateApplication::Get().GetNavigationConfig();
		FSlateApplication::Get().SetNavigationConfig(MakeShared<FMenyNavigasjon>());
	}
	SetRunActive(false);
}

void AMenyActor::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Widget && GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(Widget.ToSharedRef()); }
	Widget.Reset();
	if (OldNavigation && FSlateApplication::IsInitialized()) { FSlateApplication::Get().SetNavigationConfig(OldNavigation.ToSharedRef()); }
	OldNavigation.Reset();
	Super::EndPlay(Reason);
}

AHordeGameMode* AMenyActor::GetGameMode() const
{
	return AHordeGameMode::Get(this);
}

bool AMenyActor::IsBeforeRun() const
{
	return Flow.IsBeforeRun() || bLeavePending;
}

float AMenyActor::GetCurtain() const
{
	using namespace MenyActorPriv;
	const float Opening = 1.f - FMath::SmoothStep(0.3f, OpenSeconds, OpenTime);
	const float Swap = CurtainTime > 0.f ? FMath::Clamp(2.2f * (1.f - FMath::Abs(2.f * CurtainTime / CurtainSeconds - 1.f)), 0.f, 1.f) : 0.f;
	const bool bSwapping = bCoverSwap && MenyFigurer::GetCover() != INDEX_NONE && !IsSelected(MenyFigurer::GetCover());
	const float Covering = bSwapping ? FMath::Clamp(1.3f * (1.f - FMath::Abs(SideTime / CoverSwap - 1.f)), 0.f, 1.f) : 0.f;
	return FMath::Max3(Opening, Swap, Covering);
}

bool AMenyActor::IsSelected(int32 Index) const
{
	return MenyFigurer::GetSelected(this) == Index;
}

// --- Valg ---

bool AMenyActor::IsLocked() const
{
	return CurtainTime > 0.f || (Flow.GetSide() == EMenyside::Result && !bResultReady)
		|| ((Flow.GetSide() == EMenyside::Upgrade || Flow.GetSide() == EMenyside::Chest) && SideTime < MenyActorPriv::CardLock);
}

void AMenyActor::Move(int32 Step)
{
	if (Flow.GetSide() == EMenyside::Characters)
	{
		const int32 Count = MenyFigurer::All().Num();
		ShowFigure((ShownFigure + Step + Count) % Count);
		return;
	}
	Flow.Move(Step);
}

void AMenyActor::Confirm()
{
	if (IsLocked()) { return; }
	if (Flow.GetSide() == EMenyside::Characters)
	{
		if (Flow.GetTab() == EMenyfane::Talents) { UpgradeTalent(); }
		else { SelectShownFigure(); }
		return;
	}
	if (Flow.GetSide() == EMenyside::Upgrade) { PickCard(Flow.GetMarked()); return; }
	if (Flow.GetSide() == EMenyside::Chest) { SkipOrCloseChest(); return; }
	if (Flow.GetSide() == EMenyside::Entering) { Entrance.Skip(); return; }
	if (Flow.GetSide() == EMenyside::Settings) { ApplyVideo(); return; }
	Handle(Flow.Confirm());
	SyncSide();
}

void AMenyActor::Choose(EMenyvalg Choice)
{
	if (IsLocked()) { return; }
	Handle(Flow.Choose(Choice));
	SyncSide();
}

void AMenyActor::Back()
{
	if (IsLocked()) { return; }
	if (Flow.GetSide() == EMenyside::Chest) { SkipOrCloseChest(); return; }
	Handle(Flow.Back());
	SyncSide();
}

void AMenyActor::OpenPage(FName Id)
{
	if (IsLocked()) { return; }
	Handle(Flow.Open(Id));
	SyncSide();
}

void AMenyActor::StartRun()
{
	if (IsLocked()) { return; }
	Handle(Flow.StartRun());
	SyncSide();
}

void AMenyActor::LeaveRun(FName ThenPage)
{
	if (IsLocked()) { return; }
	Handle(Flow.LeaveRun(ThenPage));
	SyncSide();
}

void AMenyActor::ShowFigure(int32 Index)
{
	if (MenyFigurer::All().IsValidIndex(Index)) { ShownFigure = Index; }
}

void AMenyActor::SelectShownFigure()
{
	UHordeSelection* Selection = UHordeSelection::Get(this);
	if (Selection && Selection->SelectCharacter(MenyFigurer::All()[ShownFigure].Id)) { UE_LOG(LogMeny, Display, TEXT("MENY figur=%d"), ShownFigure); }
}

int32 AMenyActor::GetNumOptions() const
{
	if (Flow.GetSide() != EMenyside::Characters) { return 0; }
	switch (Flow.GetTab())
	{
	case EMenyfane::Overview: return MenyFigurer::GetElements(UHordeSelection::Get(this), ShownFigure).Num();
	case EMenyfane::Weapon: return MenyFigurer::GetWeapons(UHordeSelection::Get(this), ShownFigure).Num();
	case EMenyfane::Talents: return GetTalents().Rows.Num();
	default: return 0;
	}
}

void AMenyActor::MoveOption(int32 Step)
{
	const int32 Count = GetNumOptions();
	if (Count == 0 || Step == 0) { return; }
	const int32 Direction = Step > 0 ? 1 : -1;
	if (Flow.GetTab() == EMenyfane::Overview)
	{
		const TArray<EHordeElement> Elements = MenyFigurer::GetElements(UHordeSelection::Get(this), ShownFigure);
		const int32 Now = FMath::Max(Elements.IndexOfByKey(MenyFigurer::GetElement(UHordeSelection::Get(this), ShownFigure)), 0);
		MenyFigurer::SetElement(UHordeSelection::Get(this), ShownFigure, Elements[(Now + Direction + Count) % Count]);
		return;
	}
	if (Flow.GetTab() == EMenyfane::Talents)
	{
		ShownTalent = (GetTalents().Marked + Direction + Count) % Count;
		return;
	}
	const TArray<FMenyVaapen> Weapons = MenyFigurer::GetWeapons(UHordeSelection::Get(this), ShownFigure);
	const int32 Now = Weapons.IndexOfByPredicate([](const FMenyVaapen& Weapon) { return Weapon.bEquipped; });
	// Uten vaapen i haanden gir begge retninger et gyldig valg.
	const int32 Next = Now == INDEX_NONE ? (Direction > 0 ? 0 : Count - 1) : (Now + Direction + Count) % Count;
	MenyFigurer::EquipWeapon(UHordeSelection::Get(this), ShownFigure, Weapons[Next].Id);
}

FTalentVisning AMenyActor::GetTalents() const
{
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	if (!Figures.IsValidIndex(ShownFigure) || Figures[ShownFigure].bUndecided) { return FTalentVisning(); }
	const UHordeProgress* Progress = bTalentSample ? nullptr : UHordeProgress::Get(this);
	FTalentVisning View = FTalentVisning::Read(Figures[ShownFigure].Id, MenyFigurer::GetAbilities(UHordeSelection::Get(this), ShownFigure), Progress ? Progress->GetTalents() : SampleTalents, Progress ? Progress->GetWallet().Embers : SampleEmbers, ShownTalent, bTalentSample);
	View.bSaveFailed = Progress && Progress->HasSaveFailed();
	return View;
}

void AMenyActor::MarkTalent(int32 Index)
{
	if (GetTalents().Rows.IsValidIndex(Index)) { ShownTalent = Index; }
}

void AMenyActor::UpgradeTalent()
{
	const FTalentVisning View = GetTalents();
	if (!View.Rows.IsValidIndex(View.Marked)) { return; }
	const FName Figure = MenyFigurer::All()[ShownFigure].Id;
	UHordeProgress* Progress = bTalentSample ? nullptr : UHordeProgress::Get(this);
	if (Progress && Progress->UpgradeTalent(Figure, View.Marked))
	{
		UE_LOG(LogMeny, Display, TEXT("MENY talent=%s/%d nivaa=%d"), *Figure.ToString(), View.Marked, Progress->GetTalents().GetLevel(Figure, View.Marked));
	}
}

void AMenyActor::ShowSampleTalents(const TArray<int32>& Levels, int32 Embers)
{
	bTalentSample = true;
	SampleEmbers = Embers;
	for (int32 Index = 0; Index < Levels.Num(); ++Index) { SampleTalents.SetLevel(MenyFigurer::All()[ShownFigure].Id, Index, Levels[Index]); }
}

void AMenyActor::OpenSettings()
{
	if (const UInnstillingLagring* Storage = UInnstillingLagring::Get()) { Settings = Storage->Read(); }
	for (int32 Part = 0; Part < FMenyInnstillinger::NumParts; ++Part) { Settings.Parts[Part] = URundeLagLagring::Get().IsOn(static_cast<ERundedel>(Part)); }
	InUse = Settings;
	bUnsaved = false;
	TArray<FIntPoint> Windowed;
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);
	UKismetSystemLibrary::GetConvenientWindowedResolutions(Windowed);
	for (const FIntPoint& Size : Windowed) { Resolutions.AddUnique(Size); }
	// Menyene trenger minst 720 linjer for aa kunne leses.
	Resolutions.RemoveAll([](const FIntPoint& Size) { return Size.X < 1280 || Size.Y < 720; });
	Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });
}

void AMenyActor::CloseSettings()
{
	if (!bUnsaved) { return; }
	bUnsaved = false;
	URundeLagLagring::Get().Save();
	if (UInnstillingLagring* Storage = UInnstillingLagring::Get()) { Storage->SaveSettings(); }
}

void AMenyActor::ChangeSetting(EMenyinnstilling Row, int32 Step)
{
	if (Row == EMenyinnstilling::Compare || Row == EMenyinnstilling::MoveHud)
	{
		OpenPage(Row == EMenyinnstilling::Compare ? TEXT("compare-graphics") : TEXT("move-hud"));
		return;
	}
	if (FMenyInnstillinger::IsPercent(Row))
	{
		SetVolume(Row, Settings.GetVolume(Row) + (Step > 0 ? 1 : -1) * FMenyInnstillinger::VolumeStep);
		return;
	}
	Settings.Change(Row, Step, Resolutions);
	if (!FMenyInnstillinger::IsVideo(Row)) { UseSettings(); }
}

void AMenyActor::SetVolume(EMenyinnstilling Row, int32 Percent)
{
	const int32 Before = Settings.GetVolume(Row);
	Settings.SetVolume(Row, Percent);
	if (Settings.GetVolume(Row) != Before) { UseSettings(); }
}

void AMenyActor::UseSettings()
{
	bUnsaved = true;
	MenyStil::SetTextScale(FMenyInnstillinger::GetTextScale(Settings.TextSize));
	for (int32 Part = 0; Part < FMenyInnstillinger::NumParts; ++Part) { URundeLagLagring::Get().Set(static_cast<ERundedel>(Part), Settings.Parts[Part]); }
	UInnstillingLagring* Storage = UInnstillingLagring::Get();
	if (!Storage) { return; }
	if (!Storage->Read().HasSameVolume(Settings)) { Storage->SetVolumes(Settings); }
	Storage->SetGameplay(Settings);
	// Runden staar stille bak menyen, saa kameraet maa flyttes herfra.
	const AHordeGameMode* GameMode = GetGameMode();
	AIldriPawn* Pawn = GameMode && !IsBeforeRun() ? GameMode->GetIldri() : nullptr;
	if (Pawn) { Pawn->SnapCamera(); }
}

void AMenyActor::SetKeys(const FMenyTaster& Keys)
{
	UInnstillingLagring* Storage = UInnstillingLagring::Get();
	if (!Storage) { return; }
	bUnsaved = true;
	Storage->SetKeys(Keys);
}

void AMenyActor::SetPlaces(const FHudPlass& Places)
{
	Settings.Places = Places;
	bUnsaved = true;
	if (UInnstillingLagring* Storage = UInnstillingLagring::Get()) { Storage->SetPlaces(Places); }
}

const FSlateBrush* AMenyActor::GetPreviewImage()
{
	if (!bPreviewLoaded)
	{
		bPreviewLoaded = true;
		const FString File = FPaths::ProjectContentDir() / TEXT("Meny/Forhaand/runde.png");
		PreviewImage = FPaths::FileExists(File) ? FImageUtils::ImportFileAsTexture2D(File) : nullptr;
		if (PreviewImage)
		{
			PreviewBrush.SetResourceObject(PreviewImage);
			PreviewBrush.DrawAs = ESlateBrushDrawType::Image;
		}
	}
	return PreviewImage ? &PreviewBrush : nullptr;
}

void AMenyActor::UseQuality(int32 Level)
{
	// Siden legger tilbake det den laante, foer valget tas i bruk.
	Back();
	Settings.Quality = Level;
	ApplyVideo();
}

void AMenyActor::ApplyVideo()
{
	if (!HasPendingVideo()) { return; }
	if (UInnstillingLagring* Storage = UInnstillingLagring::Get())
	{
		Storage->ApplyVideo(Settings);
	}
	InUse = Settings;
}

void AMenyActor::NotifyPlayerDied()
{
	const bool bHeld = Flow.IsHoldingRun();
	Flow.PlayerDied();
	SyncSide();
	// Doeden vinner over kortene, og hun skal rekke aa falle.
	if (bHeld) { UGameplayStatics::SetGamePaused(this, false); }
}

void AMenyActor::SetOffer(const TArray<FMenyKort>& Cards, const FMenyKortvalg& Choices)
{
	// Bare et kort som er nytt i tilbudet, snus. Etter Banish ligger de andre der fra foer.
	const int32 Five = Cards.IndexOfByPredicate([this](const FMenyKort& Card)
	{
		return Card.Stars == 5 && !Card.bFusion && !Offer.ContainsByPredicate([&Card](const FMenyKort& Old) { return Old.Stars == 5 && Old.Name == Card.Name; });
	});
	Maxed.Stop();
	Reveal.Stop();
	Offer = Cards;
	CardChoices = Choices;
	++OfferNumber;
	if (Offer.Num() > 0) { Flow.OfferUpgrade(Offer.Num()); }
	else { Flow.EndUpgrade(); }
	if (Five != INDEX_NONE)
	{
		RevealCard = Five;
		Reveal.Start(KortTider::Reveal);
		if (Flow.GetSide() == EMenyside::Upgrade) { Flow.Mark(Five); }
	}
	SyncSide();
	if (Flow.GetSide() == EMenyside::Upgrade) { SideTime = 0.f; }
	if (Flow.GetSide() == EMenyside::Playing || Flow.GetSide() == EMenyside::Upgrade) { UGameplayStatics::SetGamePaused(this, Flow.IsHoldingRun()); }
}

void AMenyActor::ShowChest(const TArray<FMenyKort>& Cards, const FString& Boss)
{
	if (Cards.Num() == 0 || !Flow.OpenChest()) { return; }
	TArray<int32> Stars;
	for (const FMenyKort& Card : Cards) { Stars.Add(Card.Stars); }
	Chest.Reset();
	for (const int32 Index : FChestSim::Arrange(Stars)) { Chest.Add(Cards[Index]); }
	ChestBoss = Boss;
	++ChestNumber;
	SyncSide();
	UGameplayStatics::SetGamePaused(this, true);
}

void AMenyActor::SkipOrCloseChest()
{
	const float Ready = FChestSim::GetShowTime(Chest.Num());
	if (SideTime < Ready) { SideTime = Ready; return; }
	Flow.CloseChest();
	SyncSide();
	UGameplayStatics::SetGamePaused(this, Flow.IsHoldingRun());
}

void AMenyActor::PickCard(int32 Index)
{
	if (IsLocked() || Flow.GetSide() != EMenyside::Upgrade || SkipCardMoment() || !Offer.IsValidIndex(Index)) { return; }
	Flow.Mark(Index);
	// Ett trykk gir ett valg, ogsaa om svaret paa det lar vente paa seg.
	SideTime = 0.f;
	UE_LOG(LogMeny, Display, TEXT("MENY kort=%s"), *Offer[Index].Name);
	OnCardPicked.Broadcast(Index);
}

bool AMenyActor::SkipCardMoment()
{
	const bool bOn = Maxed.IsOn() || Reveal.IsOn();
	Maxed.Skip();
	Reveal.Skip();
	return bOn;
}

void AMenyActor::ShowMaxed(const FMenyKort& Card)
{
	MaxedCard = Card;
	Maxed.Start(KortTider::Maxed);
	bFlipping = false;
}

void AMenyActor::TickCards(float DeltaSeconds)
{
	if (IsBeforeRun()) { Maxed.Stop(); Reveal.Stop(); }
	// Aapnes pausen midt i, venter resten til etterpaa.
	if (Flow.GetSide() != EMenyside::Upgrade) { bFlipping = false; return; }
	Reveal.Tick(DeltaSeconds);
	if (Maxed.Tick(DeltaSeconds)) { OnMaxedDone.Broadcast(); }
}

const FMenyKort* AMenyActor::GetMarkedCard() const
{
	return Offer.IsValidIndex(Flow.GetMarked()) ? &Offer[Flow.GetMarked()] : nullptr;
}

void AMenyActor::UseCardChoice(EKortvalg Choice)
{
	if (IsLocked() || Flow.GetSide() != EMenyside::Upgrade || SkipCardMoment() || !CardChoices.CanUse(Choice, GetMarkedCard())) { return; }
	const int32 Index = Flow.GetMarked();
	UE_LOG(LogMeny, Display, TEXT("MENY kortvalg=%d kort=%d"), static_cast<int32>(Choice), Index);
	OnCardChoice.Broadcast(Choice, Index);
	// Det samme kortet er markert etterpaa, saa Hold og Banish ikke flytter markeringen.
	if (Choice != EKortvalg::Reroll) { Flow.Mark(Index); }
}

void AMenyActor::SyncSide()
{
	// Med en gang, saa ingen skjerm rekker aa se tiden fra den forrige.
	if (Flow.GetSide() == LastSide) { return; }
	const bool bReturned = Flow.GetDepth() < LastDepth;
	LastDepth = Flow.GetDepth();
	// Sidene fra Settings kan ogsaa ha endret noe.
	CloseSettings();
	bCoverSwap = (LastSide == EMenyside::Title && Flow.GetSide() == EMenyside::Main) || (LastSide == EMenyside::Main && Flow.GetSide() == EMenyside::Title);
	LastSide = Flow.GetSide();
	if (LastSide == EMenyside::Settings) { OpenSettings(); }
	SideTime = 0.f;
	// Resultatet er fortsatt klart naar man har vaert inne paa en side derfra.
	bResultReady = bResultReady && Flow.GetRoot() == EMenyside::Result;
	if (LastSide == EMenyside::Characters && !bReturned) { ShownFigure = MenyFigurer::GetSelected(this); }
	const AHordeGameMode* GameMode = GetGameMode();
	if (LastSide == EMenyside::Paused && GameMode) { *Result = RundeResultat::Read(*GameMode); }
	ApplyInput();
	UE_LOG(LogMeny, Display, TEXT("MENY side=%d"), static_cast<int32>(LastSide));
}

void AMenyActor::Handle(EMenyhandling Action)
{
	AHordeGameMode* GameMode = GetGameMode();
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!GameMode || !Player) { return; }
	switch (Action)
	{
	case EMenyhandling::EnterRun:
		// Boons kan vaere kjoept siden forrige runde.
		GameMode->PreparePlayer();
		// Kameraet reiser foerst naar figuren er vist, se Tick.
		Entrance.Start();
		break;
	case EMenyhandling::RestartRun:
		UGameplayStatics::SetGamePaused(this, false);
		GameMode->RestartRun();
		if (bResultStaged)
		{
			bResultStaged = false;
			SetRunActive(true);
			if (AIldriPawn* Pawn = GameMode->GetIldri()) { Player->SetViewTarget(Pawn); }
			// Byttet er gjort, saa her er bare den siste halvdelen igjen: fra svart til runden.
			CurtainTime = MenyActorPriv::CurtainSeconds * 0.5f;
		}
		break;
	case EMenyhandling::Pause:
		UGameplayStatics::SetGamePaused(this, true);
		break;
	case EMenyhandling::Resume:
		UGameplayStatics::SetGamePaused(this, false);
		break;
	case EMenyhandling::LeaveRun:
		// Selve byttet skjer naar skjermen er svart, se Tick.
		CurtainTime = MenyActorPriv::CurtainSeconds;
		bLeavePending = true;
		break;
	case EMenyhandling::Quit:
		UKismetSystemLibrary::QuitGame(this, Player, EQuitPreference::Quit, false);
		break;
	default: break;
	}
}

void AMenyActor::SetRunActive(bool bActive)
{
	const AHordeGameMode* GameMode = GetGameMode();
	if (!GameMode) { return; }
	for (AActor* Actor : GameMode->GetRunActors())
	{
		if (!Actor) { continue; }
		Actor->SetActorTickEnabled(bActive);
		Actor->SetActorHiddenInGame(!bActive);
	}
}

void AMenyActor::ApplyInput()
{
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Player || !Widget) { return; }
	// Runden eier tastene bare mens den spilles, saa WASD ikke flytter figuren bak en meny.
	const bool bPlaying = Flow.GetSide() == EMenyside::Playing;
	Player->FlushPressedKeys();
	Player->SetShowMouseCursor(true);
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Viewport)
	{
		if (!bPointerLoaded)
		{
			bPointerLoaded = true;
			if (!MenyPeker::Load(*Viewport)) { UE_LOG(LogMeny, Warning, TEXT("MENY fant ikke musepekeren i Content/Meny/Peker")); }
		}
		MenyPeker::Refresh(*Viewport);
	}
	// Den lyse pekeren er lettest aa finne igjen i horden.
	Player->CurrentMouseCursor = bPlaying ? EMouseCursor::Hand : EMouseCursor::Default;
	if (bPlaying)
	{
		// Musa styrer ingenting i runden, men skal synes. Klikk skal verken skjule den eller ta tastene fra spillet.
		FInputModeGameAndUI Run;
		if (Viewport) { Run.SetWidgetToFocus(Viewport->GetGameViewportWidget()); }
		Run.SetLockMouseToViewportBehavior(EMouseLockMode::LockInFullscreen);
		Run.SetHideCursorDuringCapture(false);
		Player->SetInputMode(Run);
		return;
	}
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Widget);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Player->SetInputMode(Mode);
}

// --- Oppdatering ---

void AMenyActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Delta = FMath::Min(static_cast<float>(FApp::GetDeltaTime()), 0.1f);
	AHordeGameMode* GameMode = GetGameMode();
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const AIldriPawn* Pawn = GameMode ? GameMode->GetIldri() : nullptr;
	if (!Player || !Pawn) { return; }
	if (!bReady)
	{
		bReady = true;
		ApplyInput();
	}
	OpenTime += Delta;
	Clock += Delta;
	SideTime += Delta;
	TickCards(Delta);

	if (CurtainTime > 0.f)
	{
		CurtainTime = FMath::Max(0.f, CurtainTime - Delta);
		if (bLeavePending && CurtainTime <= MenyActorPriv::CurtainSeconds * 0.5f)
		{
			bLeavePending = false;
			bResultStaged = false;
			UGameplayStatics::SetGamePaused(this, false);
			GameMode->EndTraining();
			GameMode->EndStory();
			GameMode->RestartRun();
			SetRunActive(false);
			Shot = GetWantedShot();
			Player->SetViewTarget(this);
		}
	}
	if (Flow.GetSide() == EMenyside::Result && !bResultReady) { TickResult(); }
	if (Flow.GetSide() == EMenyside::Entering && Entrance.Tick(Delta))
	{
		Player->SetViewTargetWithBlend(GameMode->GetIldri(), InngangRegler::Travel, VTBlend_EaseInOut, 2.5f);
	}
	if (Flow.GetSide() == EMenyside::Entering && Entrance.IsDone())
	{
		SetRunActive(true);
		GameMode->RestartRun();
		Flow.FinishEntering();
		SyncSide();
	}
	// Spilleren tar over kameraet naar hun blir satt inn, og det kan skje etter at menyen er klar.
	if (IsBeforeRun() && !bLeavePending && Flow.GetSide() != EMenyside::Entering && Player->GetViewTarget() != this) { Player->SetViewTarget(this); }

	if (ALandskapActor* Landscape = Cast<ALandskapActor>(GameMode->GetArena()))
	{
		// Glir tilbake mens kameraet reiser inn, saa runden ser ut akkurat som uten menyer.
		Landscape->SetMenuSky(bResultStaged || (IsBeforeRun() && !bLeavePending) ? 1.f - GetTravelProgress() : 0.f);
	}
	TickCamera(Delta);
	TickPodium(Delta);
	if (IsPhotographing()) { TickPhotos(Delta); }
	// Sist, saa alt som er byttet i denne ruten, er med.
	if (Widget) { Widget->Refresh(); }
}

void AMenyActor::TickResult()
{
	using namespace MenyActorPriv;
	const AHordeGameMode* GameMode = GetGameMode();
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (SideTime < FallSeconds || !GameMode || !Player) { return; }
	const FHordeCharacter* Character = UHordeRoster::Get().Find(MenyFigurer::All()[MenyFigurer::GetSelected(this)].Id);
	if (Character && UHordeRoster::HasModel(*Character))
	{
		// Teppet gaar for, og figuren byttes inn midtveis. Uten modell vises tallene over runden.
		if (CurtainTime <= 0.f) { CurtainTime = CurtainSeconds; }
		if (CurtainTime > CurtainSeconds * 0.5f) { return; }
		bResultStaged = true;
		SetRunActive(false);
		Shot = GetShot(EMenyside::Result);
		Player->SetViewTarget(this);
	}
	*Result = RundeResultat::Read(*GameMode);
	bResultReady = true;
}

void AMenyActor::ShowExampleDeath()
{
	const float Lives[] = { 64.f, 48.f, 36.f, 22.f, 0.f };
	Result->Death = FRundeDoed();
	Result->Death.bSurrounded = true;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		FRundeTreff& Hit = Result->Death.Hits.AddDefaulted_GetRef();
		Hit.Time = static_cast<float>(Index);
		Hit.Before = Lives[Index];
		Hit.After = Lives[Index + 1];
		Hit.Kind = EHordeKind::Gloamling;
	}
}

bool AMenyActor::ReadView(FMenyUtsnitt& Out)
{
	const FMenySide* Page = bResultStaged ? nullptr : MenyMelding::FindSide(Flow.GetSide());
	if (!Page || !Page->View) { return false; }
	Out = Page->View(*this);
	return true;
}

FVector AMenyActor::GetWantedShot()
{
	if (bResultStaged) { return MenyActorPriv::GetShot(EMenyside::Result); }
	FMenyUtsnitt View;
	return ReadView(View) ? View.Shot : MenyActorPriv::GetShot(Flow.GetSide());
}

void AMenyActor::SetExampleResult()
{
	constexpr float Length = 692.f;
	const FName Icons[] = { TEXT("Power"), TEXT("Tempo"), TEXT("Potency"), TEXT("Reach"), TEXT("Swift"), TEXT("Vitality"), TEXT("Magnet") };
	FRundeLogg& Log = Result->Log;
	Log = FRundeLogg();
	Log.Finish(587.f, 0);
	Log.Reset();
	float Kills = 0.f;
	int32 Picks = 0;
	for (float Time = 1.f; Time <= Length; Time += 1.f)
	{
		const bool bBoss = FMath::IsWithin(Time, 480.f, 521.f);
		Kills += (bBoss ? 4.f : 1.f + Time / 70.f);
		Log.Update(Time, FMath::FloorToInt32(Kills), FVector2f(Time * 590.f, 0.f), bBoss ? FString(GameText::Bellwether) : FString());
		if (Picks < 20 && Time >= 14.f + 1.55f * Picks * (20.f + 0.2f * Picks))
		{
			const FName Icon = Icons[(Picks * 3) % UE_ARRAY_COUNT(Icons)];
			Log.AddPick(Icon, Picks % 7 == 6 ? 5 : 3, Icon == TEXT("Potency"));
			++Picks;
		}
	}
	for (int32 Hit = 0; Hit < 7; ++Hit) { Log.AddHit(); }
	Result->Time = Length;
	Result->Kills = FMath::FloorToInt32(Kills);
	Result->Level = Picks + 1;
	Log.Finish(Length, Result->Kills);
}

void AMenyActor::TickCamera(float DeltaSeconds)
{
	if (!bResultStaged && (!IsBeforeRun() || bLeavePending || (Flow.GetSide() == EMenyside::Entering && !Entrance.IsShowing()))) { return; }
	Shot = FMath::Lerp(Shot, GetWantedShot(), static_cast<double>(1.f - FMath::Exp(-3.2f * DeltaSeconds)));
	// Svak drift, saa bildet lever ogsaa naar ingenting skjer.
	const double Sway = FMath::Sin(Clock * 0.35f) * 7.0;
	const double Lift = FMath::Sin(Clock * 0.27f + 1.f) * 3.5;
	const double HalfWidth = Shot.X * FMath::Tan(FMath::DegreesToRadians(MenyActorPriv::Fov * 0.5f));
	Camera->SetWorldLocationAndRotation(FVector(-Shot.X, -Shot.Y * HalfWidth + Sway, Shot.Z + Lift), FRotator::ZeroRotator);
	Camera->PostProcessSettings.DepthOfFieldFocalDistance = static_cast<float>(Shot.X);
}

void AMenyActor::ClearPodium()
{
	PodiumFigure = INDEX_NONE;
	PodiumWeapon = NAME_None;
	Podium->SetVisibility(false);
	Podium->SetStaticMesh(nullptr);
	if (Plate) { Plate->DestroyComponent(); }
	Plate = nullptr;
	if (!Preview) { return; }
	// Kropp, haar og vaapen er egne komponenter og forsvinner ikke av seg selv.
	TArray<USceneComponent*> Parts;
	Preview->GetChildrenComponents(true, Parts);
	for (USceneComponent* Part : Parts) { Part->DestroyComponent(); }
	Preview->DestroyComponent();
	Preview = nullptr;
}

void AMenyActor::BuildPlate()
{
	Plate = NewObject<UProceduralMeshComponent>(this);
	Plate->SetupAttachment(RootComponent);
	Plate->SetUsingAbsoluteLocation(true);
	Plate->SetUsingAbsoluteRotation(true);
	Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Plate->SetCastShadow(false);
	Plate->bAffectDynamicIndirectLighting = false;
	Plate->bAffectDistanceFieldLighting = false;
	Plate->RegisterComponent();
	ElementRom::FFlate Surface;
	VaapenRute::Build(Surface, MenyFigurer::GetTint(MenyFigurer::GetElement(UHordeSelection::Get(this), ShownFigure)));
	Plate->CreateMeshSection(0, Surface.Places, Surface.Triangles, {}, {}, URomScene::Pack(Surface.Colors), {}, false);
	Plate->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materialer/M_ToonVertex")));
	Plate->SetRenderCustomDepth(true);
	Plate->SetWorldLocation(VaapenRute::PlatePlace);
}

void AMenyActor::BuildPodium(const FString& WeaponModel)
{
	if (!PodiumWeapon.IsNone())
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *WeaponModel);
		Podium->SetStaticMesh(Mesh);
		Podium->SetVisibility(Mesh != nullptr);
		Podium->SetRenderCustomDepth(true);
		if (Mesh && Flow.GetSide() == EMenyside::Characters) { BuildPlate(); }
		return;
	}
	const FMenyFigur& Figure = MenyFigurer::All()[PodiumFigure];
	const FHordeCharacter* Character = UHordeRoster::Get().Find(Figure.Id);
	if (Character && UHordeRoster::HasModel(*Character))
	{
		Preview = NewObject<UIldriFigure>(this);
		Preview->SetupAttachment(RootComponent);
		Preview->RegisterComponent();
		Preview->SetWorldLocation(FVector::ZeroVector);
		if (Preview->Build(*Character))
		{
			// Tegneseriestilen med en gang, landskapet merker nye deler bare to ganger i sekundet.
			ForEachComponent<UPrimitiveComponent>(false, [](UPrimitiveComponent* Part) { Part->SetRenderCustomDepth(true); });
			return;
		}
		Preview->DestroyComponent();
		Preview = nullptr;
	}
}

int32 AMenyActor::GetCoverNow() const
{
	if (bLeavePending) { return INDEX_NONE; }
	// Til skjermen er svart, staar den forrige figuren der.
	const bool bBefore = bCoverSwap && SideTime < MenyActorPriv::CoverSwap;
	const bool bWanted = Flow.IsShowingCover() != bBefore;
	return bWanted ? MenyFigurer::GetCover() : INDEX_NONE;
}

void AMenyActor::TickPodium(float DeltaSeconds)
{
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	FMenyVaapen Weapon;
	if (!bResultStaged && Flow.GetSide() == EMenyside::Characters && Flow.GetTab() == EMenyfane::Weapon) { Weapon = MenyFigurer::GetEquipped(UHordeSelection::Get(this), ShownFigure); }
	FMenyUtsnitt View;
	// En side som styrer utsnittet, faar figuren paa podiet, for spilleren kan ikke dreies herfra.
	const bool bViewed = IsBeforeRun() && !bLeavePending && ReadView(View);
	const FHordeWeapon* Subject = bViewed ? UHordeRoster::Get().FindWeapon(View.Subject) : nullptr;
	if (Subject && UHordeRoster::HasWeaponModel(*Subject))
	{
		Weapon.Id = View.Subject;
		Weapon.Model = Subject->Model;
	}
	const int32 SubjectFigure = bViewed && !View.Subject.IsNone() ? Figures.IndexOfByPredicate([&View](const FMenyFigur& Figure) { return Figure.Id == View.Subject; }) : INDEX_NONE;
	// Uten en modell aa vise blir figuren staaende.
	const FName WeaponId = Weapon.Model.IsEmpty() ? FName() : Weapon.Id;
	const int32 Cover = GetCoverNow();
	const int32 Wanted = SubjectFigure != INDEX_NONE ? SubjectFigure : bResultStaged || (bViewed && !Flow.IsBrowsing()) ? MenyFigurer::GetSelected(this) : Cover != INDEX_NONE ? Cover : ShownFigure;
	const bool bCharacters = Flow.IsBrowsing();
	const bool bShowOther = bResultStaged || bViewed || (Cover != INDEX_NONE && !IsSelected(Cover)) || (bCharacters && Figures.IsValidIndex(Wanted) && (!WeaponId.IsNone() || !IsSelected(Wanted)));
	// Spilleren er alltid den valgte figuren. Alle andre maa settes fram her.
	if (AIldriPawn* Pawn = GetGameMode()->GetIldri())
	{
		Pawn->SetActorHiddenInGame(bShowOther);
		const bool bEntrance = Flow.GetSide() == EMenyside::Entering && Entrance.IsPosing();
		Pawn->SetLively((bCharacters || bEntrance || Cover != INDEX_NONE || (Flow.HasFigureBehind() && !bLeavePending)) && !bShowOther);
		Pawn->SetFlameWanted(Flow.GetSide() == EMenyside::Entering || !Flow.IsBeforeRun());
	}
	if (!bShowOther || (bViewed && View.bEmpty))
	{
		if (PodiumFigure != INDEX_NONE) { ClearPodium(); }
		return;
	}
	if (PodiumFigure != Wanted || PodiumWeapon != WeaponId)
	{
		ClearPodium();
		PodiumFigure = Wanted;
		PodiumWeapon = WeaponId;
		BuildPodium(Weapon.Model);
	}
	if (Preview)
	{
		FIldriFigureState State;
		State.FacingYaw = 180.f + View.Yaw; // mot kameraet
		State.FlameLit = 0.f;
		State.bLively = true;
		State.bReveal = bViewed && View.bReveal;
		Preview->UpdateFigure(State, DeltaSeconds);
		return;
	}
	if (const UStaticMesh* Mesh = Podium->GetStaticMesh())
	{
		// Vaapenet svever paa skraa og snur seg sakte, uansett hvor stort det er lagret.
		const FBoxSphereBounds Bounds = Mesh->GetBounds();
		// Lengste side opp og den nest lengste paa tvers av bildet, saa vaapenet alltid vises fra bredsiden.
		const FVector Extent = Bounds.BoxExtent;
		int32 Order[] = { 0, 1, 2 };
		Algo::Sort(Order, [&Extent](int32 A, int32 B) { return Extent[A] > Extent[B]; });
		FVector Long = FVector::ZeroVector;
		FVector Wide = FVector::ZeroVector;
		Long[Order[0]] = 1.0;
		Wide[Order[1]] = 1.0;
		const FQuat Upright = FRotationMatrix::MakeFromZY(Long, Wide).ToQuat().Inverse();
		const double Scale = 190.0 / FMath::Max(Bounds.BoxExtent.GetMax() * 2.0, 0.01);
		const FQuat Rotation = FQuat(FRotator(0.0, 0.0, 18.0)) * FQuat(FRotator(0.0, View.Yaw + 32.0 * FMath::Sin(Clock * 0.6), 0.0)) * Upright;
		Podium->SetWorldScale3D(FVector(Scale));
		const FVector Place = Plate ? VaapenRute::WeaponPlace : FVector(0.0, 0.0, 122.0);
		Podium->SetWorldLocationAndRotation(Place + FVector(0.0, 0.0, 5.0 * FMath::Sin(Clock * 1.3)) - Rotation.RotateVector(Bounds.Origin * Scale), Rotation);
	}
}

void AMenyActor::TickPhotos(float DeltaSeconds)
{
	const TArray<MenyActorPriv::FPhoto>& Photos = MenyActorPriv::GetPhotos();
	if (!Photos.IsValidIndex(PhotoStep))
	{
		PhotoTime += DeltaSeconds;
		if (PhotoTime > 2.f) { FPlatformMisc::RequestExit(false); }
		return;
	}
	const MenyActorPriv::FPhoto& Photo = Photos[PhotoStep];
	if (PhotoTime <= 0.f && !Photo.Before(*this)) { return; }
	if (Photo.bWithoutCards && Flow.GetSide() == EMenyside::Upgrade && !bPhotoTaken)
	{
		PickCard(0);
		PhotoTime = UE_SMALL_NUMBER;
		return;
	}
	PhotoTime += DeltaSeconds;
	if (!bPhotoTaken && PhotoTime >= Photo.Wait)
	{
		bPhotoTaken = true;
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Skjermbilder/meny_%s.png"), *Photo.Name));
		FScreenshotRequest::RequestScreenshot(File, true, false);
		UE_LOG(LogMeny, Display, TEXT("MENYBILDE %s"), *File);
	}
	// Bildet tas i slutten av ruten, saa neste skjerm maa vente litt.
	if (PhotoTime >= Photo.Wait + 0.3f)
	{
		++PhotoStep;
		PhotoTime = 0.f;
		bPhotoTaken = false;
	}
}
