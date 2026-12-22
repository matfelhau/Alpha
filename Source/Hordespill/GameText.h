#pragma once

#include "CoreMinimal.h"

/**
 * All tekst spilleren kan se, paa engelsk. Nye tekster legges her, ikke i koden som tegner dem.
 * Navn paa figurer og vaapen staar i Config/DefaultGame.ini.
 */
namespace GameText
{
	inline const TCHAR* const WindowTitle = TEXT("Horde");

	// Maalerne under spillet
	inline const TCHAR* const Kills = TEXT("Kills");
	inline const TCHAR* const Level = TEXT("Level");
	inline const TCHAR* const Time = TEXT("Time");
	inline FString LevelNumber(int32 Number) { return FString::Printf(TEXT("Level %d"), Number); }
	inline FString LevelUp(int32 Number) { return FString::Printf(TEXT("Level %d!"), Number); }
	inline FString Fps(int32 Number) { return FString::Printf(TEXT("%d FPS"), Number); }

	// Bossene
	inline const TCHAR* const Bellwether = TEXT("The Bellwether");
	inline const TCHAR* const MotherLantern = TEXT("Mother Lantern");
	inline FString BossArrives(const FString& Name) { return FString::Printf(TEXT("%s approaches"), *Name); }

	/** «The Bellwether in 1:18» under tiden. */
	inline const TCHAR* const BossIn = TEXT("in");

	// Monstrene
	inline const TCHAR* const Gloamling = TEXT("Gloamling");
	inline const TCHAR* const Skitter = TEXT("Skitter");
	inline const TCHAR* const Thornback = TEXT("Thornback");
	inline const TCHAR* const Lancer = TEXT("Lancer");
	inline const TCHAR* const Lampwisp = TEXT("Lampwisp");
	inline FString Several(const FString& Name) { return Name + TEXT("s"); }

	// Fare i runden
	inline const TCHAR* const LowHealth = TEXT("Low health");
	inline FString Meters(int32 Count) { return FString::Printf(TEXT("%d m"), Count); }
	inline FString Lost(int32 Amount) { return FString::Printf(TEXT("\u2212%d"), Amount); }

	// Resultatet
	inline const TCHAR* const WhatGotYou = TEXT("What got you");
	inline const TCHAR* const OneHit = TEXT("One hit.");
	inline FString HitsIn(int32 Count, int32 Seconds) { return FString::Printf(TEXT("%d hits in %d %s."), Count, Seconds, Seconds == 1 ? TEXT("second") : TEXT("seconds")); }
	inline const TCHAR* const WasSurrounded = TEXT("You were surrounded.");
	inline const TCHAR* const WasShot = TEXT("Shot from a distance.");
	inline FString HealthLeft(int32 Amount) { return FString::Printf(TEXT("%d health"), Amount); }
	inline const TCHAR* const Powerups = TEXT("Powerups");
	inline const TCHAR* const Defeated = TEXT("Defeated");
	/** Brukes bare naar et angrep mangler navn. */
	inline const TCHAR* const Attack = TEXT("Attack");
	inline const TCHAR* const Burning = TEXT("Burning");
	inline const TCHAR* const Resonance = TEXT("Resonance");
	inline const TCHAR* const Rooted = TEXT("Rooted");
	inline FString Percent(int32 Number) { return FString::Printf(TEXT("%d%%"), Number); }
	inline FString Times(const FString& Name, int32 Count) { return FString::Printf(TEXT("%s \u00D7%d"), *Name, Count); }

	// Hint i starten
	inline const TCHAR* const MoveHint = TEXT("WASD or arrow keys to move   \u2022   Attacks fire on their own");
	inline const TCHAR* const KeyHint = TEXT("R: new run   \u2022   Esc: pause");

	// Pause
	inline const TCHAR* const Paused = TEXT("Paused");
	inline const TCHAR* const ClickToPlay = TEXT("Click the window to play");

	// Doed
	inline const TCHAR* const Defeat = TEXT("Burned Out");
	inline const TCHAR* const PressRestart = TEXT("Press R for a new run");

	// Menyene. Evnene beskrives i Meny/MenyFigurer.cpp.
	/** Arbeidstittel. Mathias har ikke valgt navn paa spillet ennaa. */
	inline const TCHAR* const GameTitle = TEXT("PROJECT ALPHA");
	inline const TCHAR* const Play = TEXT("Play");
	inline const TCHAR* const Characters = TEXT("Characters");
	inline const TCHAR* const Settings = TEXT("Settings");
	inline const TCHAR* const Updates = TEXT("Updates");
	inline const TCHAR* const NoUpdates = TEXT("No updates to show");
	inline const TCHAR* const HintScroll = TEXT("Scroll");
	inline const TCHAR* const Quit = TEXT("Quit");
	inline const TCHAR* const Resume = TEXT("Resume");
	inline const TCHAR* const PlayAgain = TEXT("Play again");
	inline const TCHAR* const Restart = TEXT("Restart");
	inline const TCHAR* const MainMenu = TEXT("Main menu");
	inline const TCHAR* const ComingSoon = TEXT("Coming soon");
	inline const TCHAR* const PressAnyKey = TEXT("PRESS ANY KEY");
	inline const TCHAR* const KeysUpDown = TEXT("W / S");
	inline const TCHAR* const HintMove = TEXT("Move");
	inline const TCHAR* const Select = TEXT("Select");
	inline const TCHAR* const KeyEnter = TEXT("Enter");
	inline const TCHAR* const KeyEscape = TEXT("Esc");
	inline const TCHAR* const Back = TEXT("Back");
	inline const TCHAR* const Selected = TEXT("Selected");
	inline const TCHAR* const Element = TEXT("Element");
	inline const TCHAR* const Weapon = TEXT("Weapon");
	inline const TCHAR* const Abilities = TEXT("Abilities");
	inline const TCHAR* const Overview = TEXT("Overview");
	inline const TCHAR* const Talents = TEXT("Talents");
	inline const TCHAR* const Awakening = TEXT("Awakening");
	inline const TCHAR* const Equipped = TEXT("Equipped");
	inline const TCHAR* const Signature = TEXT("Signature weapon");
	inline const TCHAR* const Damage = TEXT("Damage");
	inline const TCHAR* const AttackSpeed = TEXT("Attack speed");
	inline const TCHAR* const Area = TEXT("Area");
	inline const TCHAR* const PassiveEffect = TEXT("Passive effect");
	/** 1.2 blir +20%. */
	inline FString Bonus(float Factor) { return FString::Printf(TEXT("%+d%%"), FMath::RoundToInt32((Factor - 1.f) * 100.f)); }
	inline const TCHAR* const NoWeapon = TEXT("No weapon yet");
	inline const TCHAR* const TalentsSoon = TEXT("Upgrading talents is coming soon.");
	inline const TCHAR* const Upgrade = TEXT("Upgrade");
	inline const TCHAR* const MaxLevel = TEXT("Max level");
	inline const TCHAR* const NotEnoughEmbers = TEXT("Not enough Embers");
	inline FString EmbersCount(int32 Count) { return FString::FormatAsNumber(Count) + TEXT(" Embers"); }
	inline FString MoreDamage(int32 Percent) { return FString::Printf(TEXT("+%d%% damage"), Percent); }
	inline const TCHAR* const AwakeningSoon = TEXT("Awakening is coming soon.");
	inline const TCHAR* const KeysTabs = TEXT("A / D");
	inline const TCHAR* const HintTabs = TEXT("Tabs");
	inline const TCHAR* const KeysOption = TEXT("Q / E");
	inline const TCHAR* const HintChange = TEXT("Change");
	inline const TCHAR* const Undecided = TEXT("Element and abilities are still in the works.");
	inline const TCHAR* const InDevelopment = TEXT("In development");
	// Innstillingene
	inline const TCHAR* const Audio = TEXT("Audio");
	inline const TCHAR* const Display = TEXT("Display");
	inline const TCHAR* const MasterVolume = TEXT("Master volume");
	inline const TCHAR* const MusicVolume = TEXT("Music");
	inline const TCHAR* const EffectsVolume = TEXT("Effects");
	inline const TCHAR* const WindowMode = TEXT("Window mode");
	inline const TCHAR* const Fullscreen = TEXT("Fullscreen");
	inline const TCHAR* const Borderless = TEXT("Borderless");
	inline const TCHAR* const Windowed = TEXT("Windowed");
	inline const TCHAR* const Resolution = TEXT("Resolution");
	inline const TCHAR* const DesktopSize = TEXT("Same as desktop");
	inline const TCHAR* const Quality = TEXT("Graphics quality");
	inline const TCHAR* const QualityLow = TEXT("Low");
	inline const TCHAR* const QualityMedium = TEXT("Medium");
	inline const TCHAR* const QualityHigh = TEXT("High");
	inline const TCHAR* const QualityUltra = TEXT("Ultra");
	inline const TCHAR* const QualityCustom = TEXT("Custom");
	inline const TCHAR* const VSync = TEXT("VSync");
	inline const TCHAR* const On = TEXT("On");
	inline const TCHAR* const Off = TEXT("Off");
	inline const TCHAR* const FrameLimit = TEXT("Frame rate limit");
	inline const TCHAR* const Unlimited = TEXT("Unlimited");
	inline const TCHAR* const DamageNumbers = TEXT("Damage numbers");
	inline const TCHAR* const AllHits = TEXT("All");
	inline const TCHAR* const BigHits = TEXT("Big hits");
	inline const TCHAR* const Apply = TEXT("Apply");
	inline const TCHAR* const LevelUpTitle = TEXT("Level Up");
	inline const TCHAR* const ChooseUpgrade = TEXT("Choose an upgrade");
	inline const TCHAR* const KeysCards = TEXT("1 / 2 / 3");
	inline const TCHAR* const NewUpgrade = TEXT("New");

	// Powerup-kortene. Percent er det ett nivaa gir.
	inline const TCHAR* const Power = TEXT("Power");
	inline FString PowerText(int32 Percent) { return FString::Printf(TEXT("Your attacks deal %d%% more damage."), Percent); }
	inline const TCHAR* const Tempo = TEXT("Tempo");
	inline FString TempoText(int32 Percent) { return FString::Printf(TEXT("You attack %d%% more often."), Percent); }
	inline const TCHAR* const Reach = TEXT("Reach");
	inline FString ReachText(int32 Percent) { return FString::Printf(TEXT("Your attacks grow %d%% larger."), Percent); }
	inline const TCHAR* const Swift = TEXT("Swift");
	inline FString SwiftText(int32 Percent) { return FString::Printf(TEXT("You move %d%% faster."), Percent); }
	inline const TCHAR* const Magnet = TEXT("Magnet");
	inline FString MagnetText(int32 Percent) { return FString::Printf(TEXT("You pull in EXP from %d%% farther away."), Percent); }
	inline const TCHAR* const Vitality = TEXT("Vitality");
	inline FString VitalityText(int32 Percent) { return FString::Printf(TEXT("Gain %d%% max health and heal the same amount."), Percent); }
	inline const TCHAR* const PotencyFire = TEXT("Kindling");
	inline FString PotencyFireText(int32 Percent) { return FString::Printf(TEXT("Burning deals %d%% more damage."), Percent); }
	inline const TCHAR* const PotencySound = TEXT("Overdrive");
	inline FString PotencySoundText(int32 Percent) { return FString::Printf(TEXT("Resonance shockwaves deal %d%% more damage."), Percent); }
	inline const TCHAR* const PotencyBloom = TEXT("Deep Roots");
	inline FString PotencyBloomText(int32 Percent) { return FString::Printf(TEXT("Roots hold enemies %d%% longer."), Percent); }
	inline const TCHAR* const Mend = TEXT("Mend");
	inline FString MendText(int32 Percent) { return FString::Printf(TEXT("Restore %d%% of your health."), Percent); }

	// Valutaene og shoppen
	inline const TCHAR* const Shop = TEXT("Shop");
	inline const TCHAR* const Starlight = TEXT("Starlight");
	inline const TCHAR* const Moonglass = TEXT("Moonglass");
	inline const TCHAR* const Supplies = TEXT("Supplies");
	inline const TCHAR* const BoonPower = TEXT("Boon of Power");
	inline const TCHAR* const BoonPowerText = TEXT("Start your next run with Power level 1.");
	inline const TCHAR* const BoonVitality = TEXT("Boon of Vitality");
	inline const TCHAR* const BoonVitalityText = TEXT("Start your next run with Vitality level 1.");
	inline const TCHAR* const OneRun = TEXT("One run");
	inline const TCHAR* const Embers = TEXT("Embers");
	inline const TCHAR* const EmbersText = TEXT("Raises the talents of a character.");
	inline const TCHAR* const Shard = TEXT("Shard");
	inline const TCHAR* const ShardText = TEXT("20 shards buy a 4-star weapon you choose.");
	inline FString Times(int32 Count) { return FString::Printf(TEXT("\u00d7 %d"), Count); }
	inline FString Owned(int32 Count) { return TEXT("Owned ") + FString::FormatAsNumber(Count); }
	inline const TCHAR* const SaveFailed = TEXT("Could not save your progress");
	inline const TCHAR* const NotEnough = TEXT("Not enough Starlight");
	inline const TCHAR* const Buy = TEXT("Buy");
	inline const TCHAR* const Exchange = TEXT("Exchange");
	inline const TCHAR* const GetMoonglass = TEXT("Get Moonglass");
	inline const TCHAR* const NotForSale = TEXT("Not for sale yet");
	/** Eksempelpris. Den ekte prisen maa komme fra butikken spillet selges i. */
	inline FString Kroner(int32 Price) { return FString::Printf(TEXT("kr %d"), Price); }
	inline FString Reward(int32 Count) { return TEXT("+") + FString::FormatAsNumber(Count); }

	inline const TCHAR* const Survive = TEXT("Survive the horde");
}
