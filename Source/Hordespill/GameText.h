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
	/** Kjeden til Drop. */
	inline const TCHAR* const HelperReady = TEXT("Ready");
	/** Team Harmony paa Characters. */
	inline const TCHAR* const Team = TEXT("Team");
	inline const TCHAR* const HarmonyEmpty = TEXT("Empty");
	inline const TCHAR* const HarmonyNone = TEXT("No harmony yet");
	inline const TCHAR* const HarmonyTry = TEXT("Try pairing Fire with Bloom");
	inline const TCHAR* const HarmonyAdd = TEXT("Add helpers to build a team");
	inline FString HelperWait(int32 Seconds) { return FString::Printf(TEXT("%d s"), Seconds); }
	/** Kort nok til merket paa en evne. */
	inline FString Short(int32 Number) { return Number < 1000 ? FString::FromInt(Number) : Number < 10000 ? FString::Printf(TEXT("%.1fK"), Number / 1000.f) : FString::Printf(TEXT("%dK"), Number / 1000); }
	inline FString Chain(int32 Number) { return FString::Printf(TEXT("x%d"), Number); }
	inline FString LevelUp(int32 Number) { return FString::Printf(TEXT("Level %d!"), Number); }
	inline FString Fps(int32 Number) { return FString::Printf(TEXT("%d FPS"), Number); }

	// Training Ground
	inline const TCHAR* const TrainingGround = TEXT("Training Ground");
	inline const TCHAR* const TrainingEnemy = TEXT("Enemy");
	inline const TCHAR* const TrainingCount = TEXT("How many");
	inline const TCHAR* const TrainingBoss = TEXT("Boss");
	inline const TCHAR* const TrainingLevel = TEXT("Level");
	inline const TCHAR* const TrainingOff = TEXT("Off");
	inline const TCHAR* const TrainingStart = TEXT("Start");
	inline const TCHAR* const TrainingReset = TEXT("Reset");
	inline const TCHAR* const TrainingKeysChange = TEXT("A / D");
	inline const TCHAR* const TrainingKey = TEXT("T");
	inline const TCHAR* const TrainingHint = TEXT("Change training");
	inline const TCHAR* const DamagePerSecond = TEXT("Damage per second");

	// Bossene
	inline const TCHAR* const Bellwether = TEXT("The Bellwether");
	inline const TCHAR* const MotherLantern = TEXT("Mother Lantern");
	inline const TCHAR* const HornCharge = TEXT("Horn Charge");
	inline const TCHAR* const BellToll = TEXT("Bell Toll");
	inline const TCHAR* const LanternRings = TEXT("Lantern Rings");
	inline const TCHAR* const LanternSpiral = TEXT("Lantern Spiral");
	inline const TCHAR* const BroodCall = TEXT("Brood Call");
	inline FString BossPhase(int32 Phase, int32 Phases) { return FString::Printf(TEXT("Phase %d of %d"), Phase, Phases); }
	inline FString BossArrives(const FString& Name) { return FString::Printf(TEXT("%s approaches"), *Name); }

	inline const TCHAR* const Boss = TEXT("BOSS");
	inline const TCHAR* const BossDefeatedTitle = TEXT("Boss Defeated");
	inline FString BossTime(const FString& Name, const FString& Taken) { return FString::Printf(TEXT("%s in %s"), *Name, *Taken); }
	inline FString BossReward(int32 Amount) { return FString::Printf(TEXT("%d EXP and a chest"), Amount); }
	inline FString SecondsLeft(int32 Seconds) { return FString::Printf(TEXT("%d s"), Seconds); }
	inline const TCHAR* const NewEnemy = TEXT("New enemy");
	inline const TCHAR* const InsideChest = TEXT("Inside this chest");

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

	// Laget oppaa skjermen: rekke, nedtelling, plukkliste, kart og replikker. Setningene staar i Meny/Lag/RundeReplikker.cpp.
	inline const TCHAR* const KillStreak = TEXT("Kill Streak");
	inline const TCHAR* const BestStreak = TEXT("Best streak");
	inline const TCHAR* const GetReady = TEXT("Get ready");
	inline const TCHAR* const Exp = TEXT("EXP");
	inline FString Gained(int32 Amount) { return FString::Printf(TEXT("+%d"), Amount); }
	inline const TCHAR* const Countdown = TEXT("Countdown after a pause");
	inline const TCHAR* const PickupFeed = TEXT("Pickup feed");
	inline const TCHAR* const Minimap = TEXT("Minimap");
	inline const TCHAR* const Callouts = TEXT("Character callouts");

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
	inline const TCHAR* const Soaked = TEXT("Soaked");
	inline const TCHAR* const Echo = TEXT("Echo");
	inline const TCHAR* const Crushed = TEXT("Crushed");
	inline const TCHAR* const Magnetized = TEXT("Magnetized");
	inline const TCHAR* const Inked = TEXT("Inked");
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
	inline const TCHAR* const UnitPercent = TEXT("%");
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
	// Vaapeneffektene. Se Weapons/WeaponSim.h.
	inline const TCHAR* const WeaponWideFourth = TEXT("Every fourth basic attack hits twice as wide.");
	inline const TCHAR* const WeaponFullCircleFifth = TEXT("Every fifth basic attack hits all the way around you.");
	inline FString WeaponSweepHeal(int32 Enemies) { return FString::Printf(TEXT("Heal a little when one sweep defeats %d or more enemies."), Enemies); }
	inline const TCHAR* const WeaponFirstHit = TEXT("Your first hit on each enemy deals double damage.");
	inline FString WeaponFullChain(const FString& Character) { return FString::Printf(TEXT("With %s: while the Drop chain is full, every second attack reaches twice as far."), *Character); }
	inline FString WeaponHarvest(const FString& Character, int32 Percent) { return FString::Printf(TEXT("With %s: every flower in Harvest reaches %d%% farther."), *Character, Percent); }
	inline FString WeaponWave(const FString& Character) { return FString::Printf(TEXT("With %s: every third sweep sends a wave of the chosen element through the horde."), *Character); }
	inline FString WeaponExecute(int32 Percent) { return FString::Printf(TEXT("Basic attacks instantly defeat enemies below %d%% health, except bosses."), Percent); }
	inline const TCHAR* const WeaponPush = TEXT("Your sound rings push enemies far back.");
	inline const TCHAR* const NoWeapon = TEXT("No weapon yet");
	inline const TCHAR* const TalentsSoon = TEXT("Upgrading talents is coming soon.");
	inline const TCHAR* const Upgrade = TEXT("Upgrade");
	inline const TCHAR* const MaxLevel = TEXT("Max level");
	inline const TCHAR* const NotEnoughEmbers = TEXT("Not enough Embers. Get more in the Shop.");
	inline FString EmbersCount(int32 Count) { return FString::FormatAsNumber(Count) + TEXT(" Embers"); }
	inline FString MoreDamage(int32 Percent) { return FString::Printf(TEXT("+%d%% damage"), Percent); }
	inline const TCHAR* const AwakeningSoon = TEXT("Awakening is coming soon.");
	inline const TCHAR* const KeysTabs = TEXT("A / D");
	inline const TCHAR* const HintTabs = TEXT("Tabs");
	inline const TCHAR* const KeysOption = TEXT("Q / E");
	inline const TCHAR* const HintChange = TEXT("Change");
	inline const TCHAR* const Undecided = TEXT("Element and abilities are still in the works.");
	inline const TCHAR* const Preview = TEXT("Playable preview");
	inline const TCHAR* const BorrowedAttack = TEXT("Borrows Fireball from Aurora for now.");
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
	inline const TCHAR* const Reroll = TEXT("Reroll");
	inline const TCHAR* const RerollNote = TEXT("New cards");
	inline const TCHAR* const Banish = TEXT("Banish");
	inline FString BanishNote(const FString& Name) { return FString::Printf(TEXT("No more %s"), *Name); }
	inline const TCHAR* const CannotBanish = TEXT("Not this card");
	inline const TCHAR* const Hold = TEXT("Hold");
	inline const TCHAR* const HoldNote = TEXT("Back at next level");
	inline FString HeldNote(const FString& Name) { return FString::Printf(TEXT("%s is saved"), *Name); }
	inline const TCHAR* const CannotHold = TEXT("Not this card");
	inline FString GoodWith(const FString& Ability) { return FString::Printf(TEXT("Good with %s"), *Ability); }
	inline FString Gives(int32 Percent) { return FString::Printf(TEXT("+%d%%"), Percent); }
	inline FString Maxed(const FString& Name) { return FString::Printf(TEXT("%s Maxed"), *Name); }
	inline const TCHAR* const KeyFlip = TEXT("F");
	inline const TCHAR* const HoldToFlip = TEXT("Hold to see all levels");
	// Kisten fra en boss
	inline const TCHAR* const BossChest = TEXT("Boss Chest");
	inline FString BossDefeated(const FString& Name) { return FString::Printf(TEXT("%s Defeated"), *Name); }
	inline const TCHAR* const Continue = TEXT("Continue");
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
	inline FString VitalityText(int32 Percent) { return FString::Printf(TEXT("Gain %d%% max health and heal as much."), Percent); }
	inline const TCHAR* const PotencyFire = TEXT("Kindling");
	inline FString PotencyFireText(int32 Percent) { return FString::Printf(TEXT("Burning deals %d%% more damage."), Percent); }
	inline const TCHAR* const PotencySound = TEXT("Overdrive");
	inline FString PotencySoundText(int32 Percent) { return FString::Printf(TEXT("Resonance shockwaves deal %d%% more damage."), Percent); }
	inline const TCHAR* const PotencyBloom = TEXT("Deep Roots");
	inline FString PotencyBloomText(int32 Percent) { return FString::Printf(TEXT("Roots hold enemies %d%% longer."), Percent); }
	inline const TCHAR* const PotencyWater = TEXT("Undertow");
	inline FString PotencyWaterText(int32 Percent) { return FString::Printf(TEXT("Soaked slows and pushes enemies %d%% more."), Percent); }
	inline const TCHAR* const PotencyTime = TEXT("Second Chance");
	inline FString PotencyTimeText(int32 Percent) { return FString::Printf(TEXT("Echoes deal %d%% more damage."), Percent); }
	inline const TCHAR* const PotencyGravity = TEXT("Critical Mass");
	inline FString PotencyGravityText(int32 Percent) { return FString::Printf(TEXT("Crushed enemies in a crowd take %d%% more bonus damage."), Percent); }
	inline const TCHAR* const PotencyMagnetism = TEXT("Sharp Scrap");
	inline FString PotencyMagnetismText(int32 Percent) { return FString::Printf(TEXT("Scrap pulled in by Magnetized enemies deals %d%% more damage."), Percent); }
	inline const TCHAR* const PotencyInk = TEXT("Bold Print");
	inline FString PotencyInkText(int32 Percent) { return FString::Printf(TEXT("Inked enemies share %d%% more damage."), Percent); }
	inline FString SecondElementText(const TCHAR* Effect) { return FString::Printf(TEXT("Add a second element. Your attacks also apply %s."), Effect); }
	inline FString BothEffects(const TCHAR* First, const TCHAR* Second) { return FString::Printf(TEXT("%s + %s"), First, Second); }
	inline const TCHAR* const Mend = TEXT("Mend");
	inline FString MendText(int32 Percent) { return FString::Printf(TEXT("Restore %d%% of your health."), Percent); }

	// Spesialkortene. Navnene staar i Upgrades/SpecialCards.cpp.
	inline FString TwiceText(const TCHAR* Ability) { return FString::Printf(TEXT("Every other %s goes off again at half strength"), Ability); }
	inline FString ExtraRingText(const TCHAR* Ability) { return FString::Printf(TEXT("Every other %s plays one more ring"), Ability); }
	inline FString SoonerText(const TCHAR* Ability, int32 Percent) { return FString::Printf(TEXT("Every other %s is ready %d%% sooner"), Ability, Percent); }
	inline FString HelperSoonerText(const TCHAR* Helper, int32 Percent) { return FString::Printf(TEXT("%s is ready to help %d%% sooner"), Helper, Percent); }
	inline FString HelperTwiceText(const TCHAR* Helper, const TCHAR* Ability) { return FString::Printf(TEXT("Every third visit, %s uses %s twice"), Helper, Ability); }
	inline FString TollText(int32 Seconds) { return FString::Printf(TEXT("Every %d seconds a bell tolls and pushes enemies away from you"), Seconds); }
	inline const TCHAR* const LanternDustText = TEXT("Soft light drifts around you and hurts enemies that come close");
	inline FString DrySummerText(int32 Percent) { return FString::Printf(TEXT("Wildfire catches flowers %d%% further away"), Percent); }
	inline FString CardOnlyFor(const TCHAR* Character) { return FString::Printf(TEXT("%s only"), Character); }
	inline FString CardFrom(const TCHAR* Giver) { return FString::Printf(TEXT("From %s"), Giver); }
	inline const TCHAR* const HelperCard = TEXT("Helper card");
	inline const TCHAR* const ReactionCard = TEXT("Reaction card");

	// Settene. Se Upgrades/CardSets.h.
	inline const TCHAR* const SetAttack = TEXT("Attack");
	inline const TCHAR* const SetSpeed = TEXT("Speed");
	inline const TCHAR* const SetLife = TEXT("Life");
	inline FString SetAttackGives(int32 Percent) { return FString::Printf(TEXT("+%d%% damage"), Percent); }
	inline FString SetSpeedGives(int32 Percent) { return FString::Printf(TEXT("+%d%% attack speed"), Percent); }
	inline FString SetLifeGives(int32 Percent) { return FString::Printf(TEXT("+%d%% max health"), Percent); }
	inline FString MoreToGo(int32 Cards) { return FString::Printf(TEXT("%d more to go"), Cards); }
	inline FString SetComplete(const TCHAR* Name) { return FString::Printf(TEXT("%s set complete"), Name); }

	// Fusion-kortene. Se Upgrades/FusionRules.h.
	inline const TCHAR* const Daybreak = TEXT("Daybreak");
	inline const TCHAR* const DaybreakText = TEXT("Every sweep sends a wave in all directions.");
	inline const TCHAR* const WallOfSound = TEXT("Wall of Sound");
	inline const TCHAR* const WallOfSoundText = TEXT("Every ring is followed by two echoes.");
	inline const TCHAR* const WildGarden = TEXT("Wild Garden");
	inline const TCHAR* const WildGardenText = TEXT("Reap goes all the way around you and reaches farther.");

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
	inline const TCHAR* const NeedsEarned = TEXT("Needs earned Starlight");
	inline const TCHAR* const EarnedOnly = TEXT("Summons and Shards only take Starlight you earn in runs.");
	inline const TCHAR* const Buy = TEXT("Buy");
	inline const TCHAR* const Exchange = TEXT("Exchange");
	inline const TCHAR* const GetMoonglass = TEXT("Get Moonglass");
	inline const TCHAR* const NotForSale = TEXT("Not for sale yet");
	/** Eksempelpris. Den ekte prisen maa komme fra butikken spillet selges i. */
	inline FString Kroner(int32 Price) { return FString::Printf(TEXT("kr %d"), Price); }
	inline FString Reward(int32 Count) { return TEXT("+") + FString::FormatAsNumber(Count); }

	// Summon. Skriften har ingen stjerne, saa den skrives med ord.
	inline const TCHAR* const Summon = TEXT("Summon");
	inline FString SummonTimes(int32 Count) { return FString::Printf(TEXT("Summon \u00d7%d"), Count); }
	inline const TCHAR* const Weapons = TEXT("Weapons");
	inline const TCHAR* const OwnedMark = TEXT("Owned");
	inline const TCHAR* const YourPick = TEXT("Your pick");
	inline const TCHAR* const FourStarWithin = TEXT("4-star or better within");
	inline const TCHAR* const FiveStarWithin = TEXT("5-star within");
	inline const TCHAR* const PickWithin = TEXT("Your pick within");
	inline const TCHAR* const Free = TEXT("Free");
	inline const TCHAR* const Details = TEXT("Details");
	inline const TCHAR* const History = TEXT("History");
	inline const TCHAR* const Close = TEXT("Close");
	inline FString SignatureOf(const FString& Name) { return TEXT("Signature weapon of ") + Name; }
	inline FString ChancesAreFor(const FString& Name) { return Name + TEXT(". These are the chances on every single summon."); }
	inline FString FiveStar(const FString& Name) { return TEXT("5-star ") + Name; }
	inline const TCHAR* const FourStarWeapon = TEXT("4-star weapon");
	inline const TCHAR* const EitherBoon = TEXT("Boon of Power or Vitality, equal chance");
	inline const TCHAR* const Boon = TEXT("Boon");
	inline FString ShardCount(int32 Count) { return FString::Printf(TEXT("%d %s"), Count, Count == 1 ? TEXT("Shard") : TEXT("Shards")); }
	inline FString SavingFor(const FString& Name) { return TEXT("Saving for ") + Name; }
	inline FString SavedOf(int32 Have, int32 Goal) { return FString::Printf(TEXT("%s / %s"), *FString::FormatAsNumber(Have), *FString::FormatAsNumber(Goal)); }
	/** Goal er garantien, saa det kan gaa fortere. */
	inline FString RunsLeft(int32 Runs, int32 Minutes) { return Runs == 0 ? FString(TEXT("Enough to be certain")) : FString::Printf(TEXT("At most %d more %d-minute %s"), Runs, Minutes, Runs == 1 ? TEXT("run") : TEXT("runs")); }
	inline const TCHAR* const Temper = TEXT("Temper");
	inline const TCHAR* const Turn = TEXT("Turn");
	inline const TCHAR* const FullyTempered = TEXT("Fully tempered");
	inline FString YourShards(int32 Count) { return TEXT("You have ") + ShardCount(Count); }
	inline FString GetFor(int32 Count) { return TEXT("Get for ") + ShardCount(Count); }
	inline FString TemperFor(int32 Count) { return TEXT("Temper for ") + ShardCount(Count); }
	inline FString TemperDamage(int32 Percent) { return FString::Printf(TEXT("Temper: +%d%% damage"), Percent); }
	inline FString TemperChange(int32 Now, int32 Next) { return FString::Printf(TEXT("Damage +%d%% \u2192 +%d%%"), Now, Next); }
	inline FString PercentExact(float Number) { return FString::Printf(TEXT("%.1f%%"), Number); }
	inline const TCHAR* const Guarantees = TEXT("Guarantees");
	inline FString NeverWithoutFour(int32 Count) { return FString::Printf(TEXT("%d summons never pass without a 4-star or better."), Count); }
	inline FString NeverWithoutPick(int32 Count, const FString& Name) { return FString::Printf(TEXT("%d summons never pass without %s."), Count, *Name); }
	inline const TCHAR* const CountStartsOver = TEXT("Each count starts over when you get it.");
	inline const TCHAR* const CountsAreSeparate = TEXT("The two tabs count separately.");
	inline const TCHAR* const PickCanChange = TEXT("You can change your pick. The count stays.");
	inline const TCHAR* const OnAverage = TEXT("On average");
	inline FString AverageFive(int32 Count) { return FString::Printf(TEXT("About 1 in %d summons is 5-star, guarantees included."), Count); }
	inline const TCHAR* const NoSummons = TEXT("No summons yet.");
	/** Last er 0 naar alle vises. */
	inline FString SummonsMade(int32 Count, int32 Last)
	{
		const FString Total = FString::Printf(TEXT("%s %s in total."), *FString::FormatAsNumber(Count), Count == 1 ? TEXT("summon") : TEXT("summons"));
		return Last > 0 ? Total + FString::Printf(TEXT(" The last %d are shown."), Last) : Total;
	}
	inline const TCHAR* const GetStarlight = TEXT("Get Starlight");
	inline FString StarlightLeft(int32 Count, int32 Price) { return FString::Printf(TEXT("You have %s earned Starlight. One summon costs %d."), *FString::FormatAsNumber(Count), Price); }
	inline const TCHAR* const PlayARun = TEXT("Play a run");
	inline const TCHAR* const LongerRuns = TEXT("Longer runs give more.");
	inline const TCHAR* const HoldEnter = TEXT("Hold Enter");
	inline const TCHAR* const SkipLabel = TEXT("Skip");
	inline const TCHAR* const NextLabel = TEXT("Next");
	inline FString ShownOf(int32 Count, int32 All) { return FString::Printf(TEXT("%d / %d"), Count, All); }
	inline FString AwakeningNumber(int32 Number) { return FString::Printf(TEXT("Awakening %d"), Number); }
	inline FString ShardsInstead(int32 Count) { return FString::Printf(TEXT("You have them all, so you get %s."), *ShardCount(Count)); }

	inline const TCHAR* const Fusion = TEXT("Fusion");
	inline const TCHAR* const Fuse = TEXT("Fuse");
	inline const TCHAR* const HoldKey = TEXT("Hold");
	inline const TCHAR* const HoldToFuse = TEXT("Hold to fuse");
	inline const TCHAR* const Noon = TEXT("Noon");
	inline const TCHAR* const NoonText = TEXT("Every sweep sends one wave straight ahead, twice as strong.");
	inline const TCHAR* const Solo = TEXT("Solo");
	inline const TCHAR* const SoloText = TEXT("Every third ring hits three times as hard.");
	inline const TCHAR* const HarvestMoon = TEXT("Harvest Moon");
	inline const TCHAR* const HarvestMoonText = TEXT("Every third Reap hits three times as hard.");
	inline const TCHAR* const ChooseOne = TEXT("Choose one. The other is gone for this run.");
	inline const TCHAR* const ChooseFusion = TEXT("Choose");
	inline FString PowerupAtLevel(const FString& Powerup, int32 Level) { return FString::Printf(TEXT("%s, level %d"), *Powerup, Level); }
	inline const TCHAR* const FusionPreview = TEXT("Preview");
	inline const TCHAR* const PreviewNow = TEXT("Now");
	inline const TCHAR* const NotNow = TEXT("Not now");
	inline const TCHAR* const KeySides = TEXT("A / D");
	inline const TCHAR* const KeyPreview = TEXT("E");
	inline const TCHAR* const FusionActive = TEXT("Active");
	inline FString LevelsTo(int32 Missing, const FString& Name)
	{
		if (Missing <= 0) { return FString::Printf(TEXT("%s is ready"), *Name); }
		if (Missing == 1) { return FString::Printf(TEXT("1 level to %s"), *Name); }
		return FString::Printf(TEXT("%d levels to %s"), Missing, *Name);
	}

	// Rekkefoelgen og favorittene spilleren velger foer runden
	// Bunken. Se Upgrades/CardDeck.h.
	inline const TCHAR* const YourDeck = TEXT("Your Deck");
	inline FString DeckCount(int32 Cards, int32 All) { return FString::Printf(TEXT("%d / %d"), Cards, All); }
	inline const TCHAR* const HintDeck = TEXT("In / out");
	inline const TCHAR* const KeysAll = TEXT("W A S D");
	inline FString DeckFull(int32 Least, int32 Powerups) { return FString::Printf(TEXT("Keep at least %d cards, and %d of them powerups with levels"), Least, Powerups); }

	inline const TCHAR* const CardPlan = TEXT("Card Plan");
	inline const TCHAR* const AutoPick = TEXT("Auto Pick");
	inline const TCHAR* const AutoPickText = TEXT("Picks the highest card on your list for you.");
	inline const TCHAR* const YourFavourite = TEXT("Your favourite");
	inline FString Favourites(int32 Count, int32 Max) { return FString::Printf(TEXT("Favourites %d / %d"), Count, Max); }
	inline const TCHAR* const PickedForYou = TEXT("Picked for you");
	inline const TCHAR* const HintFavourite = TEXT("Favourite / switch");
	inline const TCHAR* const HintReorder = TEXT("Move card up / down");

	inline const TCHAR* const Survive = TEXT("Survive the horde");
}
