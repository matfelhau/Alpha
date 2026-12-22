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

	inline FString BossesArrive(const FString& First, const FString& Second) { return FString::Printf(TEXT("%s and %s approach"), *First, *Second); }
	inline const TCHAR* const Boss = TEXT("BOSS");
	inline const TCHAR* const TwoBosses = TEXT("TWO BOSSES");
	inline FString BossPartner(const FString& Name) { return FString::Printf(TEXT("and %s"), *Name); }

	// Trinnene i Endless
	inline FString Minutes(int32 Count) { return FString::Printf(TEXT("%d minutes"), Count); }
	inline const TCHAR* const StageMoreEnemies = TEXT("The horde grows");
	inline const TCHAR* const StageTwoBosses = TEXT("Bosses come in pairs");
	inline const TCHAR* const StageFaster = TEXT("The horde gets faster");
	inline const TCHAR* const BossDefeatedTitle = TEXT("Boss Defeated");
	inline FString BossTime(const FString& Name, const FString& Taken) { return FString::Printf(TEXT("%s in %s"), *Name, *Taken); }
	inline FString BossReward(int32 Amount) { return FString::Printf(TEXT("%d EXP and a chest"), Amount); }
	inline FString SecondsLeft(int32 Seconds) { return FString::Printf(TEXT("%d s"), Seconds); }
	inline const TCHAR* const AboutToBreak = TEXT("About to break");
	inline const TCHAR* const Broken = TEXT("Broken");
	inline const TCHAR* const Danger = TEXT("Danger");
	/** ×1.6 ved siden av tegnet for Starlight. */
	inline FString DangerReward(float Factor) { return FString::Printf(TEXT("\u00D7%.1f"), Factor); }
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
	inline FString ExpToGo(int32 Amount) { return FString::Printf(TEXT("%d EXP to go"), Amount); }
	inline FString Gained(int32 Amount) { return FString::Printf(TEXT("+%d"), Amount); }
	inline const TCHAR* const Countdown = TEXT("Countdown after a pause");
	inline const TCHAR* const PickupFeed = TEXT("Pickup feed");
	inline const TCHAR* const Minimap = TEXT("Minimap");
	inline const TCHAR* const Callouts = TEXT("Character callouts");
	inline const TCHAR* const Rings = TEXT("Ability rings");
	inline const TCHAR* const QuietHud = TEXT("Quiet HUD");
	inline const TCHAR* const Reactions = TEXT("Reaction names");
	inline const TCHAR* const Lodestone = TEXT("Lodestone");
	inline const TCHAR* const BigPull = TEXT("Big EXP number");
	inline const TCHAR* const NearMiss = TEXT("Near miss");
	inline const TCHAR* const Wildfire = TEXT("Wildfire");
	inline const TCHAR* const Steam = TEXT("Steam");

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
	inline const TCHAR* const CritChance = TEXT("Crit chance");
	inline const TCHAR* const CritDamage = TEXT("Crit damage");
	inline const TCHAR* const Stats = TEXT("Stats");
	inline const TCHAR* const Compare = TEXT("Compare");
	inline const TCHAR* const KeyCompare = TEXT("C");
	/** Under tallene i gull. */
	inline FString StatFrom(const FString& Source) { return TEXT("From ") + Source; }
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

	// Records
	inline const TCHAR* const LongestRun = TEXT("Longest run");
	inline const TCHAR* const Runs = TEXT("Runs");
	inline const TCHAR* const Played = TEXT("Played");
	inline const TCHAR* const BossesDefeated = TEXT("Bosses defeated");
	inline const TCHAR* const BestTime = TEXT("Best time");
	inline const TCHAR* const Bosses = TEXT("Bosses");
	inline const TCHAR* const MostPlayed = TEXT("Most played");
	// Runden mot den beste, i resultatet og midt i runden.
	inline const TCHAR* const NewBestTime = TEXT("New best time");
	inline const TCHAR* const FromBestTime = TEXT("from your best time");
	inline const TCHAR* const SameAsBest = TEXT("Same as your best time");
	inline FString LongerBy(const FString& Length) { return Length + TEXT(" longer than before"); }
	inline FString OldBest(const FString& Length) { return TEXT("Old best ") + Length; }
	inline FString Best(const FString& Length) { return TEXT("Best ") + Length; }
	inline FString NameAt(const FString& Name, const FString& Clock) { return Name + TEXT(" ") + Clock; }
	inline const TCHAR* const NoRuns = TEXT("Your records show up here after your first run.");
	inline const TCHAR* const ViewCharacter = TEXT("View character");
	inline FString Beaten(const FString& Name) { return Name + TEXT(" defeated"); }
	/** «6 h 12 m», eller «12 m» den foerste timen. */
	inline FString PlayedFor(int32 Hours, int32 Minutes) { return Hours > 0 ? FString::Printf(TEXT("%s h %d m"), *FString::FormatAsNumber(Hours), Minutes) : FString::Printf(TEXT("%d m"), Minutes); }

	// Field Guide
	inline const TCHAR* const FieldGuide = TEXT("Field Guide");
	inline const TCHAR* const BossLabel = TEXT("Boss");
	inline const TCHAR* const Enemy = TEXT("Enemy");
	inline const TCHAR* const Unknown = TEXT("Unknown");
	inline const TCHAR* const NotMet = TEXT("You have not met this one yet.");
	inline const TCHAR* const FastestWin = TEXT("Fastest win");
	inline const TCHAR* const WonAgainstYou = TEXT("Won the fight against you");
	inline const TCHAR* const MostInOneRun = TEXT("Most in one run");
	inline const TCHAR* const YourBest = TEXT("Your best against it");
	inline const TCHAR* const FirstMet = TEXT("First met");
	inline const TCHAR* const AllMarks = TEXT("All marks earned");
	inline FString ToNextMark(const FString& Count) { return Count + TEXT(" more to the next mark"); }
	inline FString TimesCount(int32 Count) { return Count == 1 ? FString(TEXT("Once")) : FString::Printf(TEXT("%d times"), Count); }
	inline const TCHAR* const AboutGloamling = TEXT("Harmless alone. It is never alone.");
	inline const TCHAR* const AboutSkitter = TEXT("Small, quick and always first to arrive.");
	inline const TCHAR* const AboutThornback = TEXT("Slow to turn, and slower to fall.");
	inline const TCHAR* const AboutLancer = TEXT("When it stops, step aside.");
	inline const TCHAR* const AboutLampwisp = TEXT("Keeps its distance and lights the way to you.");
	inline const TCHAR* const AboutBellwether = TEXT("When the bell rings, the horde comes running.");
	inline const TCHAR* const AboutMotherLantern = TEXT("Every small light in the dark is hers.");

	inline const TCHAR* const Records = TEXT("Records");
	inline const TCHAR* const KeysMove = TEXT("WASD");

	// Kortsamlingen og Statistics
	inline const TCHAR* const Cards = TEXT("Cards");
	inline const TCHAR* const Statistics = TEXT("Statistics");
	namespace Stat
	{
		inline const TCHAR* const CardHidden = TEXT("You have not found this card yet.");
		inline const TCHAR* const CardWhere = TEXT("It can show up when you level up.");
		inline const TCHAR* const SecondWhere = TEXT("It can give your character a second element.");
		inline const TCHAR* const SpecialWhere = TEXT("It comes from a character, a helper, a boss or a reaction.");
		inline const TCHAR* const FusionWhere = TEXT("A maxed card and a signature weapon make it.");
		inline const TCHAR* const TeamHelpers = TEXT("Team of Three");
		inline const TCHAR* const CombinedElements = TEXT("Combined elements");
		inline const TCHAR* const Flowers = TEXT("Enemies turned into flowers");
		inline const TCHAR* const MostBosses = TEXT("Different bosses in one run");
		inline const TCHAR* const Picked = TEXT("picked");
		inline const TCHAR* const TimesPicked = TEXT("times picked");
		inline const TCHAR* const TimePicked = TEXT("time picked");
		inline const TCHAR* const EffectPerLevel = TEXT("Effect per level");
		inline const TCHAR* const HighestLevel = TEXT("Highest level reached");
		inline const TCHAR* const BestStars = TEXT("Best stars");
		inline const TCHAR* const UsedMostWith = TEXT("Used most with");
		inline const TCHAR* const LongestWith = TEXT("Longest run with it");
		inline const TCHAR* const RunsWith = TEXT("Runs with it");
		inline const TCHAR* const FromChests = TEXT("From chests");
		inline const TCHAR* const FirstFound = TEXT("First found");
		inline const TCHAR* const Combat = TEXT("Combat");
		inline const TCHAR* const Survival = TEXT("Survival");
		inline const TCHAR* const Curiosities = TEXT("Curiosities");
		inline const TCHAR* const Group = TEXT("Group");
		inline const TCHAR* const NothingYet = TEXT("Your statistics show up here after your next run.");
		inline const TCHAR* const KillsPerRun = TEXT("Kills per run");
		inline const TCHAR* const AverageRun = TEXT("Average run");
		inline const TCHAR* const AverageLevel = TEXT("Average level");
		inline const TCHAR* const DaysPlayed = TEXT("Days played");
		inline const TCHAR* const BestStreak = TEXT("Most days in a row");
		inline const TCHAR* const LeftEarly = TEXT("Runs you left early");
		inline const TCHAR* const RunLength = TEXT("Run length, last 20 runs");
		inline const TCHAR* const LatestRuns = TEXT("Latest runs");
		inline const TCHAR* const InShort = TEXT("In short");
		inline const TCHAR* const DamageDealt = TEXT("Damage dealt");
		inline const TCHAR* const BestMinute = TEXT("Most kills in one minute");
		inline const TCHAR* const BestSecond = TEXT("Best damage per second");
		inline const TCHAR* const DamageFrom = TEXT("Where the damage came from");
		inline const TCHAR* const KillsByEnemy = TEXT("Kills by enemy");
		inline const TCHAR* const PerMinuteLast = TEXT("Kills per minute, last 20 runs");
		inline const TCHAR* const Details = TEXT("Details");
		inline const TCHAR* const BestDamageRun = TEXT("Most damage in one run");
		inline const TCHAR* const BossKills = TEXT("Kills while a boss was alive");
		inline const TCHAR* const BossTime = TEXT("Time spent fighting bosses");
		inline const TCHAR* const FirstMinute = TEXT("Kills in the first minute, on average");
		inline const TCHAR* const LowKills = TEXT("Kills on low health");
		inline const TCHAR* const DamagePerKill = TEXT("Damage per kill");
		inline const TCHAR* const HitsTaken = TEXT("Hits taken");
		inline const TCHAR* const DamageTaken = TEXT("Damage taken");
		inline const TCHAR* const CloseCalls = TEXT("Close calls");
		inline const TCHAR* const LongestUnhurt = TEXT("Longest without a hit");
		inline const TCHAR* const WhoHit = TEXT("Who hit you");
		inline const TCHAR* const HowEnded = TEXT("What ended your runs");
		inline const TCHAR* const LowTime = TEXT("Time on low health");
		inline const TCHAR* const ClosestCall = TEXT("Lowest health you came back from");
		inline const TCHAR* const ShotsTaken = TEXT("Hit from a distance");
		inline const TCHAR* const HitsPerRun = TEXT("Hits per run");
		inline const TCHAR* const HitsPerMinute = TEXT("Hits per minute");
		inline const TCHAR* const MostHits = TEXT("Most hits in one run");
		inline const TCHAR* const PerHit = TEXT("Damage per hit");
		inline const TCHAR* const CardsPicked = TEXT("Cards picked");
		inline const TCHAR* const StarsCollected = TEXT("Stars collected");
		inline const TCHAR* const FiveStarCards = TEXT("5-star cards");
		inline const TCHAR* const PerChoice = TEXT("Average time to choose");
		inline const TCHAR* const MostPicked = TEXT("Most picked");
		inline const TCHAR* const PickRate = TEXT("Picked when offered");
		inline const TCHAR* const WhichSide = TEXT("Which side you pick from");
		inline const TCHAR* const SideLeft = TEXT("Left");
		inline const TCHAR* const SideMiddle = TEXT("Middle");
		inline const TCHAR* const SideRight = TEXT("Right");
		inline const TCHAR* const CardsFound = TEXT("Cards found");
		inline const TCHAR* const MostCards = TEXT("Most cards in one run");
		inline const TCHAR* const MostStars = TEXT("Most stars in one run");
		inline const TCHAR* const ChestCards = TEXT("Cards from chests");
		inline const TCHAR* const TimeByCharacter = TEXT("Time played");
		inline const TCHAR* const KillsByCharacter = TEXT("Kills per minute");
		inline const TCHAR* const DamageByCharacter = TEXT("Damage per run");
		inline const TCHAR* const LengthByCharacter = TEXT("Average run");
		inline const TCHAR* const Favorite = TEXT("Favorite character");
		inline const TCHAR* const CharactersPlayed = TEXT("Characters played");
		inline const TCHAR* const DistanceRun = TEXT("Distance run");
		inline const TCHAR* const StillTime = TEXT("Time standing still");
		inline const TCHAR* const MostAlive = TEXT("Most enemies at once");
		inline const TCHAR* const ChoosingTime = TEXT("Time spent choosing cards");
		inline const TCHAR* const WhenYouPlay = TEXT("When you play");
		inline const TCHAR* const WhereYouRun = TEXT("Where you run");
		inline const TCHAR* const Up = TEXT("Up");
		inline const TCHAR* const Down = TEXT("Down");
		inline const TCHAR* const FunFacts = TEXT("Fun facts");
		inline const TCHAR* const Marathons = TEXT("Marathons run");
		inline const TCHAR* const Farthest = TEXT("Farthest from the start");
		inline const TCHAR* const LongestStill = TEXT("Longest time standing still");
		inline const TCHAR* const StillKills = TEXT("Kills while standing still");
		inline const TCHAR* const ShortestRun = TEXT("Shortest run");
		inline const TCHAR* const LongestWay = TEXT("Longest distance in one run");
		inline const TCHAR* const BusiestHour = TEXT("Your favorite hour");
		inline const TCHAR* const NoOne = TEXT("Unknown");
		inline FString ShowsUpWith(const FString& Name) { return FString::Printf(TEXT("It can show up when you play with %s."), *Name); }
		inline FString FoundOf(int32 Count, int32 Total) { return FString::Printf(TEXT("%d of %d"), Count, Total); }
		inline FString Found(int32 Count, int32 Total) { return FString::Printf(TEXT("%d of %d found"), Count, Total); }
		inline FString TakenOften(int32 Rate) { return FString::Printf(TEXT("Taken %d%% of the times it was offered"), Rate); }
		inline FString Plus(int32 Amount) { return FString::Printf(TEXT("+%d%%"), Amount); }
		inline FString Kilometers(double Count) { return FString::Printf(TEXT("%.1f km"), Count); }
		inline FString ShortSeconds(double Count) { return FString::Printf(TEXT("%.1f s"), Count); }
		inline FString Millions(double Count) { return FString::Printf(TEXT("%.1f M"), Count); }
		inline FString RunLine(const FString& Length, const FString& Count) { return FString::Printf(TEXT("%s   %s kills"), *Length, *Count); }
		inline FString Since(const FString& Day) { return TEXT("Counted since ") + Day; }
	}

	// Run Details og Run History
	namespace Run
	{
		inline const TCHAR* const Details = TEXT("Run details");
		inline const TCHAR* const History = TEXT("Run History");
		inline const TCHAR* const Rank = TEXT("Rank");
		inline const TCHAR* const Highlights = TEXT("Highlights");
		inline const TCHAR* const Compare = TEXT("Compare");
		inline const TCHAR* const YourPath = TEXT("Your Path");
		inline const TCHAR* const KeyDetails = TEXT("F");
		inline const TCHAR* const BiggestHit = TEXT("Biggest hit");
		inline const TCHAR* const LongestStreak = TEXT("Longest streak");
		inline const TCHAR* const ClosestCall = TEXT("Closest call");
		inline const TCHAR* const NoHighlights = TEXT("Nothing stood out in this run.");
		inline const TCHAR* const NoPath = TEXT("This run has no map.");
		inline const TCHAR* const NoOther = TEXT("Play one more run to compare.");
		inline const TCHAR* const NoHistory = TEXT("Your runs show up here when they are over.");
		inline const TCHAR* const ThisRun = TEXT("This run");
		inline const TCHAR* const Best = TEXT("Your best");
		inline const TCHAR* const Previous = TEXT("The run before");
		inline const TCHAR* const HintSwitch = TEXT("Switch run");
		inline const TCHAR* const Start = TEXT("Start");
		inline const TCHAR* const TheEnd = TEXT("The end");
		inline const TCHAR* const MostKills = TEXT("Most kills");
		inline const TCHAR* const Today = TEXT("Today");
		inline const TCHAR* const Yesterday = TEXT("Yesterday");
		inline FString ChestAt(const FString& When) { return TEXT("Chest ") + When; }
		inline FString EndAt(const FString& When) { return FString::Printf(TEXT("%s %s"), TheEnd, *When); }
		inline FString KillsIn(const FString& Count) { return Count + TEXT(" kills"); }
		inline FString PerMinute(float Count) { return FString::Printf(TEXT("%.1f per minute"), Count); }
		/** «7:00 for A». */
		inline FString Needed(const FString& Value, const TCHAR* Letter) { return FString::Printf(TEXT("%s for %s"), *Value, Letter); }

		inline const TCHAR* const Share = TEXT("Share");
		inline const TCHAR* const KeyShare = TEXT("C");
		inline const TCHAR* const CopyImage = TEXT("Copy image");
		inline const TCHAR* const SaveImage = TEXT("Save image");
		inline const TCHAR* const Copied = TEXT("Copied. Paste it anywhere.");
		inline const TCHAR* const SavedTo = TEXT("Saved in Documents, in Run Cards.");
		inline const TCHAR* const ShareFolder = TEXT("Run Cards");
		inline const TCHAR* const ShareFailed = TEXT("Could not make the image. Try again.");
		inline const TCHAR* const QuickSettings = TEXT("Quick settings");
		inline const TCHAR* const Sound = TEXT("Sound");
		inline const TCHAR* const KeyInto = TEXT("D");
		inline const TCHAR* const End = TEXT("End the run");
		inline const TCHAR* const EndAsk = TEXT("End the run?");
		inline const TCHAR* const EndKeep = TEXT("You keep everything you earned");
		inline const TCHAR* const KeepPlaying = TEXT("Keep playing");
		inline const TCHAR* const HoldToEnd = TEXT("Hold to end");

		inline const TCHAR* const NewBestTime = TEXT("New best time");
		inline FString OnOldRecord(const FString& More) { return FString::Printf(TEXT("+%s on your old record"), *More); }
		inline const TCHAR* const Unlocked = TEXT("Unlocked");
		inline const TCHAR* const BossBeaten = TEXT("Boss beaten");
		inline const TCHAR* const NewCard = TEXT("Card");
		inline FString NewPose(const FString& Who) { return Who + TEXT("'s pose"); }
		inline FString AndMore(int32 Count) { return FString::Printf(TEXT("And %d more"), Count); }
		inline const TCHAR* const SkipHint = TEXT("Press any key to skip");
		inline FString Earned(const FString& Count) { return TEXT("+") + Count; }
		inline const TCHAR* const BestCard = TEXT("Best Card");
		inline const TCHAR* const CardOfTheRun = TEXT("Card of the run");
		inline const TCHAR* const CameFromHere = TEXT("of your damage came from here");
		inline const TCHAR* const NoBestCard = TEXT("No card added damage in this run.");
		inline const TCHAR* const FirstTimeBest = TEXT("Best card for the first time");
		inline FString BestBefore(int32 Times) { return Times == 1 ? FString(TEXT("Best card once before")) : FString::Printf(TEXT("Best card %d times before"), Times); }
		inline FString CardLevel(int32 Number) { return FString::Printf(TEXT("Level %d"), Number); }
		inline const TCHAR* const Team = TEXT("Team");
		inline const TCHAR* const NoTeam = TEXT("No helpers joined this run.");
		inline FString OfAllDamage(int32 Percent) { return FString::Printf(TEXT("%d%% of all damage"), Percent); }
		inline FString HealthBack(const FString& Amount) { return Amount + TEXT(" health restored"); }
		inline FString IntoFlowers(const FString& Count) { return Count + TEXT(" turned into flowers"); }

		inline const TCHAR* const FreshStart = TEXT("Fresh Start");
		inline const TCHAR* const FreshStartText = TEXT("Too few cards to have a style.");
		/** Foerste ord i navnet paa builden, i rekkefoelgen til EHordeElement. */
		inline const TCHAR* const First[] = { TEXT("Ember"), TEXT("Loud"), TEXT("Blooming"), TEXT("Tidal"), TEXT("Endless"), TEXT("Heavy"), TEXT("Magnetic"), TEXT("Inked") };
		/** Andre ord, og hva kortet gjoer, i rekkefoelgen til EHordeUpgrade uten Mend. */
		inline const TCHAR* const Last[] = { TEXT("Blade"), TEXT("Storm"), TEXT("Horizon"), TEXT("Runner"), TEXT("Collector"), TEXT("Wall"), TEXT("Heart") };
		inline const TCHAR* const Traits[] = { TEXT("heavy hits"), TEXT("fast attacks"), TEXT("wide attacks"), TEXT("quick feet"), TEXT("a long pickup range"), TEXT("plenty of health"), TEXT("a strong element") };
		inline FString With(const FString& One, const FString& Other) { return FString::Printf(TEXT("%s, with %s."), *One, *Other); }
	}

	// Hint i starten
	inline FString MoveHint(const FString& Keys) { return FString::Printf(TEXT("%s or arrow keys to move   \u2022   Attacks fire on their own"), *Keys); }
	inline FString KeyHint(const FString& Restart, const FString& Pause) { return FString::Printf(TEXT("%s: new run   \u2022   %s: pause"), *Restart, *Pause); }

	// Pause
	inline const TCHAR* const Paused = TEXT("Paused");
	inline const TCHAR* const ClickToPlay = TEXT("Click the window to play");

	// Doed
	inline const TCHAR* const Defeat = TEXT("Burned Out");
	inline FString PressRestart(const FString& Key) { return FString::Printf(TEXT("Press %s for a new run"), *Key); }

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
	inline const TCHAR* const AwakenAurora = TEXT("Complete runs with each element to awaken Aurora.");
	inline const TCHAR* const Awakened = TEXT("Awakened");
	inline FString RunsOf(int32 Done, int32 Needed) { return FString::Printf(TEXT("%d / %d runs"), Done, Needed); }
	inline const TCHAR* const KindredFlame = TEXT("Kindred Flame");
	inline const TCHAR* const KindredFlameText = TEXT("Enemies that die while Burning ignite the nearest one.");
	inline const TCHAR* const FourthBeat = TEXT("Fourth Beat");
	inline const TCHAR* const FourthBeatText = TEXT("Resonance triggers on every fourth hit.");
	inline const TCHAR* const BurstBloom = TEXT("Burst Bloom");
	inline const TCHAR* const BurstBloomText = TEXT("Rooted enemies burst when they die.");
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
	inline const TCHAR* const CompareGraphics = TEXT("Compare Graphics");
	inline const TCHAR* const AboutCompare = TEXT("Shows two quality levels side by side, with the FPS for each.");
	inline const TCHAR* const OpenCompare = TEXT("Open");
	inline FString ComparingNow(const FString& Name, int32 Number, int32 Count) { return FString::Printf(TEXT("Trying %s   %d / %d"), *Name, Number, Count); }
	inline FString QualityFps(const FString& Name, int32 Fps) { return FString::Printf(TEXT("%s \u00b7 %d FPS"), *Name, Fps); }
	inline const TCHAR* const ComparedHere = TEXT("FPS measured in this view");
	inline const TCHAR* const HintLine = TEXT("Move line");
	inline const TCHAR* const HintLeftSide = TEXT("Left side");
	inline const TCHAR* const HintRightSide = TEXT("Right side");
	inline FString UseQuality(const FString& Name) { return FString::Printf(TEXT("Use %s"), *Name); }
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
	inline const TCHAR* const Controls = TEXT("Controls");
	inline const TCHAR* const Gameplay = TEXT("Gameplay");
	inline const TCHAR* const TextSize = TEXT("Text size");
	inline const TCHAR* const TextSmall = TEXT("Small");
	inline const TCHAR* const TextMedium = TEXT("Medium");
	inline const TCHAR* const TextLarge = TEXT("Large");
	inline const TCHAR* const ScreenShake = TEXT("Screen shake");
	inline const TCHAR* const CameraDistance = TEXT("Camera distance");
	inline const TCHAR* const CameraClose = TEXT("Close");
	inline const TCHAR* const CameraNormal = TEXT("Normal");
	inline const TCHAR* const CameraFar = TEXT("Far");
	inline const TCHAR* const AutoPause = TEXT("Auto-pause");
	inline const TCHAR* const LivePreview = TEXT("Live preview");
	inline const TCHAR* const Keyboard = TEXT("Keyboard");
	inline const TCHAR* const Controller = TEXT("Controller");
	inline const TCHAR* const MoveKeys = TEXT("Move");
	inline const TCHAR* const LeftStick = TEXT("Left stick");
	inline FString AbilityNumber(int32 Number) { return FString::Printf(TEXT("Ability %d"), Number); }
	inline FString HelperNumber(int32 Number) { return FString::Printf(TEXT("Team ability %d"), Number); }
	inline const TCHAR* const TrainingGroundKey = TEXT("Training options");
	inline const TCHAR* const PauseKey = TEXT("Pause");
	inline const TCHAR* const MoveHud = TEXT("Move the HUD");
	inline const TCHAR* const AboutMoveHud = TEXT("Drag each part of the screen where you want it.");
	inline const TCHAR* const HudCluster = TEXT("Health and abilities");
	inline const TCHAR* const HudExp = TEXT("EXP bar");
	inline const TCHAR* const HudClock = TEXT("Time and next boss");
	inline const TCHAR* const HudKills = TEXT("Kills");
	inline const TCHAR* const HudStreak = TEXT("Streak and pickups");
	inline const TCHAR* const HudHelpers = TEXT("Your team");
	inline const TCHAR* const HudQuest = TEXT("Quests");
	inline const TCHAR* const HudSize = TEXT("Size");
	inline const TCHAR* const HudOpacity = TEXT("Opacity");
	inline const TCHAR* const HudReset = TEXT("Reset all");
	inline const TCHAR* const HintPart = TEXT("Part");
	inline const TCHAR* const RestartKey = TEXT("Quick restart");
	inline const TCHAR* const ResetKeys = TEXT("Reset to default");
	inline const TCHAR* const NoChanges = TEXT("No changes");
	inline const TCHAR* const PressKey = TEXT("Press a key");
	inline const TCHAR* const PressButton = TEXT("Press a button");
	inline const TCHAR* const KeyRefused = TEXT("That key can't be used here.");
	inline const TCHAR* const HintColumn = TEXT("Column");
	inline const TCHAR* const HintRebind = TEXT("Rebind");
	inline const TCHAR* const HintCancel = TEXT("Cancel");
	// Forklaringen til raden som er markert
	inline const TCHAR* const AboutAllHits = TEXT("Every hit shows a number.");
	inline const TCHAR* const AboutBigHits = TEXT("Only the biggest hits show a number.");
	inline const TCHAR* const AboutNoHits = TEXT("Hits show no numbers.");
	inline const TCHAR* const AboutShake = TEXT("How much the camera shakes when you are hit.");
	inline const TCHAR* const AboutCamera = TEXT("Close shows your character. Far shows more of the horde.");
	inline const TCHAR* const AboutAutoPause = TEXT("Pauses the run when the window loses focus.");
	inline const TCHAR* const AboutKillStreak = TEXT("Counts kills without a break.");
	inline const TCHAR* const AboutCountdown = TEXT("Counts down from three when you close the pause menu.");
	inline const TCHAR* const AboutPickupFeed = TEXT("Lists what you just picked up.");
	inline const TCHAR* const AboutMinimap = TEXT("Shows where the horde, the boss and the chests are.");
	inline const TCHAR* const AboutCallouts = TEXT("Your character comments on what happens.");
	inline const TCHAR* const AboutRings = TEXT("Rings at your feet fill up as your abilities get ready.");
	inline const TCHAR* const AboutQuietHud = TEXT("Numbers and bars fade when no enemies are near.");
	inline const TCHAR* const AboutReactions = TEXT("The name of a reaction jumps out when two elements meet.");
	inline const TCHAR* const AboutBigPull = TEXT("All the EXP you pull in at once counts up as one big number.");
	inline const TCHAR* const AboutNearMiss = TEXT("A flash and a rising tone when an enemy just misses you.");
	inline const TCHAR* const AboutTextSize = TEXT("Text in the menus and on the cards.");
	inline const TCHAR* const AboutMove = TEXT("Walk in any direction. Your basic attack fires on its own.");
	inline const TCHAR* const AboutAbility = TEXT("Uses the ability when it is ready.");
	inline const TCHAR* const AboutPause = TEXT("Pauses the run. Esc always works too.");
	inline const TCHAR* const AboutHelper = TEXT("Calls in a teammate when they are ready.");
	inline const TCHAR* const AboutTraining = TEXT("Opens the options in the Training Ground.");
	inline const TCHAR* const AboutRestart = TEXT("Starts a new run right away.");
	inline const TCHAR* const AboutResetKeys = TEXT("Puts every key and button back.");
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
	inline FString HotSpringText(int32 Percent) { return FString::Printf(TEXT("Steam clouds reach %d%% farther"), Percent); }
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
	inline FString MoreToGo(int32 Count) { return FString::Printf(TEXT("%d more to go"), Count); }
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
	/** Tom naar ingen oppdrag ble loest i runden. */
	inline FString QuestReward(int32 Count) { return Count > 0 ? TEXT("Quests ") + Reward(Count) : FString(); }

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
	inline FString RunsLeft(int32 Count, int32 Minutes) { return Count == 0 ? FString(TEXT("Enough to be certain")) : FString::Printf(TEXT("At most %d more %d-minute %s"), Count, Minutes, Count == 1 ? TEXT("run") : TEXT("runs")); }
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
	inline FString PowerupAtLevel(const FString& Powerup, int32 Reached) { return FString::Printf(TEXT("%s, level %d"), *Powerup, Reached); }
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
	inline FString DeckCount(int32 Chosen, int32 All) { return FString::Printf(TEXT("%d / %d"), Chosen, All); }
	inline const TCHAR* const HintDeck = TEXT("In / out");
	inline const TCHAR* const KeysAll = TEXT("W A S D");
	inline FString DeckFull(int32 Least, int32 LeastPowerups) { return FString::Printf(TEXT("Keep at least %d cards, and %d of them powerups with levels"), Least, LeastPowerups); }

	inline const TCHAR* const CardPlan = TEXT("Card Plan");
	inline const TCHAR* const AutoPick = TEXT("Auto Pick");
	inline const TCHAR* const AutoPickText = TEXT("Picks the highest card on your list for you.");
	inline const TCHAR* const YourFavourite = TEXT("Your favourite");
	inline FString Favourites(int32 Count, int32 Max) { return FString::Printf(TEXT("Favourites %d / %d"), Count, Max); }
	inline const TCHAR* const PickedForYou = TEXT("Picked for you");
	inline const TCHAR* const HintFavourite = TEXT("Favourite / switch");
	inline const TCHAR* const HintReorder = TEXT("Move card up / down");

	// Reglene foer Endless
	inline const TCHAR* const MakeItHarder = TEXT("Make it harder");
	inline const TCHAR* const TwiceTheHorde = TEXT("Twice the horde");
	inline const TCHAR* const NoHealing = TEXT("No healing");
	inline const TCHAR* const BossesComeEarly = TEXT("Bosses come early");
	inline const TCHAR* const EveryoneIsFaster = TEXT("Everyone is faster");
	inline FString BonusPercent(int32 Percent) { return FString::Printf(TEXT("+%d%%"), Percent); }
	inline FString BonusStarlight(int32 Percent) { return BonusPercent(Percent) + TEXT(" Starlight"); }

	inline const TCHAR* const SkipEntrance = TEXT("Press any key to skip");
	inline const TCHAR* const Survive = TEXT("Survive the horde");
}
