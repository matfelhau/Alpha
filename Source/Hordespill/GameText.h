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

	// Resultatet
	inline const TCHAR* const Powerups = TEXT("Powerups");
	inline const TCHAR* const Defeated = TEXT("Defeated");
	/** Brukes bare naar et angrep mangler navn. */
	inline const TCHAR* const Attack = TEXT("Attack");
	inline const TCHAR* const Burning = TEXT("Burning");
	inline const TCHAR* const Resonance = TEXT("Resonance");
	inline const TCHAR* const Rooted = TEXT("Rooted");
	inline FString Percent(int32 Number) { return FString::Printf(TEXT("%d%%"), Number); }
	inline FString Times(const FString& Name, int32 Count) { return FString::Printf(TEXT("%s \u00D7%d"), *Name, Count); }

	// Your build og Your run
	inline const TCHAR* const YourBuild = TEXT("Your build");
	inline const TCHAR* const DamageThisRun = TEXT("Damage this run");
	inline const TCHAR* const PerSecond = TEXT("per second");
	/** «1,284 kills». */
	inline const TCHAR* const KillsAfter = TEXT("kills");
	inline const TCHAR* const MoveSpeed = TEXT("Move speed");
	inline const TCHAR* const Health = TEXT("Health");
	inline const TCHAR* const PickupRange = TEXT("Pickup range");
	inline const TCHAR* const UnitSeconds = TEXT(" s");
	inline const TCHAR* const UnitPerSecond = TEXT(" / s");
	inline const TCHAR* const UnitSpeed = TEXT(" m/s");
	inline const TCHAR* const UnitMeters = TEXT(" m");
	inline const TCHAR* const Summary = TEXT("Summary");
	inline const TCHAR* const YourRun = TEXT("Your run");
	inline const TCHAR* const KillsPerMinute = TEXT("Kills per minute");
	inline const TCHAR* const PowerupsPicked = TEXT("Powerups you picked");
	inline const TCHAR* const HitsTaken = TEXT("Hits taken");
	inline const TCHAR* const Distance = TEXT("Distance");
	/** Under navnet paa en boss som ikke ble slaatt. */
	inline const TCHAR* const StillStanding = TEXT("Not defeated");
	inline FString DefeatedIn(const FString& Length) { return FString::Printf(TEXT("Defeated in %s"), *Length); }
	inline FString ThanLastRun(const FString& Length, bool bLonger) { return FString::Printf(TEXT("%s %s than your last run"), *Length, bLonger ? TEXT("longer") : TEXT("shorter")); }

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

	inline const TCHAR* const Survive = TEXT("Survive the horde");
}
