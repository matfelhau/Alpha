#pragma once

#include "CoreMinimal.h"
#include "Awakening/AwakeningRules.h"
#include "CrushedRules.h"
#include "ElementEffects.h"
#include "Fiender/DangerSim.h"
#include "Fiender/EnemyKinds.h"
#include "HordespillTypes.h"
#include "ReactionRules.h"
#include "Math/RandomStream.h"
#include "Templates/Function.h"

/** Kald tilstand per fiende. Posisjon, fart, dytt og radius ligger i egne arrayer. */
struct FHordeEnemyState
{
	FVector2f Facing = FVector2f(1.f, 0.f);
	float Health = 0.f;
	float Flash = 0.f;
	float Stun = 0.f;
	float SpeedScale = 1.f;
	float Phase = 0.f;
	float Age = 0.f;
	float Variation = 0.f;
	/** Fast tegneplass saa lenge fienden lever (og doer), saa instanser ikke bytter plass. */
	int32 Slot = INDEX_NONE;
	/** Egen for hver fiende, og brukes aldri om igjen. En plass faar en ny fiende kort etter at den forrige doede. 0 = ingen. */
	int32 Id = 0;
	EHordeKind Kind = EHordeKind::Gloamling;
	/** Ganges med skaden naar den beroerer spilleren, f.eks. mens den stormer. */
	float TouchScale = 1.f;
	/** Ganges med skaden den tar fra treff, f.eks. mens den er sliten. */
	float HurtScale = 1.f;
	/** Livet den startet med. */
	float MaxHealth = 0.f;
	/** Skaden i det siste treffet. Brann teller ikke. */
	float LastHit = 0.f;
	/** Et grunnangrep har truffet den foer. */
	bool bHitBefore = false;

	// Styres av hjernene (MonsterSim og BossSim), en gang per bilde foer Step.
	/** Farten den vil ha, cm/s. Brukes bare naar bDriven er satt. Roetter, dytt og koe gjelder fortsatt. */
	FVector2f Drive = FVector2f(0.f, 0.f);
	bool bDriven = false;
	/** Gaar gjennom spilleren i stedet for aa stoppe mot den. Beroering gir fortsatt skade. */
	bool bThroughPlayer = false;
	/** Fri til bruk for hjernen. Begge starter paa 0. */
	uint8 Mode = 0;
	float ModeTime = 0.f;
	FVector2f Aim = FVector2f(0.f, 0.f);
};

/** Doedsanimasjon. Teller ikke som levende og kan ikke treffes. */
struct FHordeDying
{
	FVector2f Position = FVector2f(0.f, 0.f);
	FVector2f Velocity = FVector2f(0.f, 0.f);
	FVector2f Facing = FVector2f(1.f, 0.f);
	float Radius = 0.f;
	float Phase = 0.f;
	float Age = 0.f;
	int32 Slot = INDEX_NONE;
	EHordeKind Kind = EHordeKind::Gloamling;
};

/** Et drap, uansett hva som drepte fienden. */
struct FHordeDeath
{
	FVector2f Position = FVector2f(0.f, 0.f);
	/** Drept av Bloom, eller mens den ble holdt fast. */
	bool bFlower = false;
	EHordeKind Kind = EHordeKind::Gloamling;
	/** Var magnetisert, og etterlater skrap. */
	bool bScrap = false;
	/** Skaden i det siste treffet den tok. */
	float LastHit = 0.f;
};

struct FHordeSimHit
{
	bool bHit = false;
	bool bKilled = false;
	/** Hvor langs segmentet kula traff, 0..1. */
	float Time = 0.f;
	FVector2f EnemyPosition = FVector2f(0.f, 0.f);
	/** Gjelder bare mens OnHit kjoerer. */
	int32 Index = INDEX_NONE;
};

/** Hva som gjorde skaden, til resultatskjermen. */
enum class EHordeDamage : uint8
{
	/** Grunnangrepet. */
	Basic,
	Trail,
	Burst,
	/** Brann og sjokkboelger. */
	Effect,
	/** Hver sin hjelper i Team of Three. */
	AssistOne,
	AssistTwo,
	/** Resten, f.eks. horden som blir trampet ned av en boss. */
	Other,
	Count
};

/** Det vaapenet legger til i grunnangrepene. Standarden endrer ingenting. */
struct FHordeHitBonus
{
	/** Ganges med skaden i det foerste treffet paa hver fiende. */
	float FirstHit = 1.f;
	/** Fiender som har mindre enn denne andelen av livet igjen etter et treff, doer. Gjelder ikke bosser. */
	float ExecuteBelow = 0.f;
};

/** Et treff som kan vises som et skadetall. */
struct FHordeHitMark
{
	FVector2f Position = FVector2f(0.f, 0.f);
	float Radius = 0.f;
	float Amount = 0.f;
	EHordeDamage Source = EHordeDamage::Basic;
	/** Brannskaden siden forrige merke paa samme fiende. */
	bool bBurn = false;
};

/** Hele hordelogikken i ren C++, uten UObject og UWorld. XY i cm. */
class FHordeSim
{
public:
	static constexpr int32 MaxDying = 256;
	/** Flest treff som merkes mellom to ClearMarks. Resten gjoer skade som vanlig. */
	static constexpr int32 MaxMarks = 128;
	static constexpr int32 MaxSlots = EnemyKinds::TotalSlots;
	static constexpr float DeathDuration = 0.3f;
	static constexpr float SpawnMinDistance = 1500.f;
	static constexpr float SpawnMaxDistance = 1900.f;

	explicit FHordeSim(int32 Seed = 1);

	/** Fjerner alt og nullstiller tellere og tilfeldighet. */
	void Reset(int32 Seed);
	/** Lokker fiendene innen Radius til Position i stedet for til spilleren. En ny erstatter den forrige. Lancer, Lampwisp, Thornback og bossene lar seg ikke lokke. */
	void SetLure(const FVector2f& Position, float Radius, float Seconds);
	void ClearLure() { LureLeft = 0.f; }
	bool HasLure() const { return LureLeft > 0.f; }
	/** Stedet en fiende som lar seg lokke, skal gaa til herfra: lokkemaaten hvis den er naer nok, ellers spilleren. */
	FVector2f GetTarget(const FVector2f& From, const FVector2f& PlayerPosition) const { return IsLured(From) ? LurePosition : PlayerPosition; }
	/** bChase = false: fiendene vandrer rolig i stedet for aa jage. */
	void Step(float DeltaSeconds, const FVector2f& PlayerPosition, bool bChase);

	/** Hvor mange fiender som skal ha kommet inn etter RunTime sekunder. Monotont voksende. */
	static int32 SpawnedByTime(float RunTime);
	/** Slipper inn det spawnkurven krever, og gruppene av monstre. Kalles en gang per rute. */
	void UpdateSpawning(float RunTime, const FVector2f& PlayerPosition);
	/** Hvor mye av den vanlige stroemmen som slipper inn, f.eks. mindre under en bosskamp. 1 er vanlig, 0 stopper den. Reset setter 1. */
	void SetSpawnScale(float Scale) { SpawnScale = FMath::Clamp(Scale, 0.f, 3.f); }
	float GetSpawnScale() const { return SpawnScale; }
	/** Etterfyller eller fjerner saa bestanden er Count, spredt utover arenaen. Bare Gloamling, eller med alle monstrene naar bMixed er satt. */
	void SetPopulation(int32 Count, const FVector2f& PlayerPosition, bool bMixed = false);
	/** Returnerer false hvis det er fullt. */
	bool AddEnemy(const FVector2f& Position, EHordeKind Kind = EHordeKind::Gloamling);
	/** Er det plass til flere foer horden er full? Gruppene i UpdateSpawning har litt ekstra. */
	bool HasRunRoom() const;
	/** Levende av denne typen. */
	int32 GetAliveCount(EHordeKind Kind) const { return AliveByKind[static_cast<int32>(Kind)]; }
	/** For hjernene. Bare feltene som er merket for dem, skal endres. */
	FHordeEnemyState& EditState(int32 Index) { return States[Index]; }
	/** Skader alle i sirkelen unntatt IgnoreSlot, f.eks. naar en boss stormer gjennom horden. Returnerer antall drepte. */
	int32 Trample(const FVector2f& Center, float Radius, float Damage, float Knockback, int32 IgnoreSlot);
	FVector2f PickSpawnPoint(const FVector2f& PlayerPosition);

	/** Indeks til naermeste levende innen Range, ellers INDEX_NONE. */
	/** Needs: bare blant dem som har denne effekten. */
	/** Lacks: bare blant dem som ikke har denne. */
	int32 FindNearest(const FVector2f& From, float Range, EHordeEffect Needs = EHordeEffect::None, EHordeEffect Lacks = EHordeEffect::None) const;
	/** Foerste levende fiende langs Start->End. Knockback er startfart paa dyttet i cm/s. */
	FHordeSimHit HitAlongSegment(const FVector2f& Start, const FVector2f& End, float Radius, float Damage, float Knockback, EHordeEffect Effect = EHordeEffect::None, EHordeDamage Source = EHordeDamage::Basic);
	/** Alle levende som beroerer sirkelen og ikke er merket i Struck. Merker dem, saa samme angrep treffer hver fiende en gang. */
	void HitInCircle(const FVector2f& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, TFunctionRef<void(const FHordeSimHit&)> OnHit, EHordeDamage Source = EHordeDamage::Basic);
	/** Avstand fra midten av angrepet og fiendens radius. false sparer fienden, og den merkes ikke. */
	using FReaches = TFunctionRef<bool(const FVector2f& Offset, float EnemyRadius)>;
	/** Som over, men bare det Reaches slipper gjennom, for sveip og andre former. */
	void HitInCircle(const FVector2f& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, FReaches Reaches, TFunctionRef<void(const FHordeSimHit&)> OnHit, EHordeDamage Source = EHordeDamage::Basic);
	/** Skader alle som beroerer strekket, hver fiende hoeyst en gang per Interval, ogsaa naar flere strekk overlapper. Ingen dytt. Gir antall treff. */
	int32 HitTrail(const FVector2f& Start, const FVector2f& End, float Radius, float Damage, float Interval, EHordeEffect Effect, EHordeDamage Source = EHordeDamage::Trail);
	/** En puls: alle innenfor faar skade og dytt, og Bonus i tillegg hvis de alt har effekten. Gir antall treff. */
	int32 HitBurst(const FVector2f& Center, float Radius, float Damage, float Bonus, float Knockback, EHordeEffect Effect, EHordeDamage Source = EHordeDamage::Burst);
	bool HasEffect(int32 Index, EHordeEffect Effect) const;
	/** Treffer akkurat denne, uansett hvem som staar i veien. true hvis den doede. */
	bool HitOne(int32 Index, const FVector2f& Direction, float Damage, float Knockback, EHordeEffect Effect, EHordeDamage Source) { return IsAlive(Index) && Hurt(Index, Direction, Damage, Knockback, Effect, Source); }
	/** Den som gjoer mest skade av de levende som beroerer spilleren, og naermest ved likt. Ellers INDEX_NONE. */
	int32 FindTouching(const FVector2f& PlayerPosition) const;

	/** Alle drap siden forrige ClearDeaths, ogsaa fra effekter. Den som eier horden gir EXP for dem. */
	const TArray<FHordeDeath>& GetDeaths() const { return Deaths; }
	void ClearDeaths() { Deaths.Reset(); }
	/** Sjokkboelgene som har slaatt siden forrige ClearWaves. Bare til tegning, skaden er alt gjort. */
	const TArray<FHordeWave>& GetWaves() const { return StruckWaves; }
	void ClearWaves() { StruckWaves.Reset(); }
	/** Ekkoene som har slaatt siden forrige ClearEchoes, hoeyst MaxEchoes. Bare til tegning. */
	const TArray<FHordeEcho>& GetEchoes() const { return StruckEchoes; }
	void ClearEchoes() { StruckEchoes.Reset(); }
	/** Reaksjonene siden forrige ClearReactions, hoeyst MaxReactions. */
	const TArray<FHordeReactionEvent>& GetReactions() const { return Reactions; }
	void ClearReactions() { Reactions.Reset(); }
	static constexpr int32 MaxReactions = 64;
	static constexpr int32 MaxEchoes = 64;
	/** Treffene siden forrige ClearMarks. Bare til tegning, og bare naar SetMarking er paa. */
	const TArray<FHordeHitMark>& GetMarks() const { return Marks; }
	void ClearMarks() { Marks.Reset(); }
	void SetMarking(bool bWanted) { bMarking = bWanted; }
	/** Danger Level. Livet gjelder dem som kommer inn etter dette, skaden gjelder alle. Bossene er unntatt. Reset setter vanlig styrke. */
	void SetStrength(const FHordeStrength& Wanted) { Strength = Wanted; }
	const FHordeStrength& GetStrength() const { return Strength; }
	/** Farten til horden, 1 er vanlig. Gjelder ikke bossene eller stormingen til Lancer. Reset setter 1. */
	void SetPace(float Wanted) { Pace = FMath::Max(0.f, Wanted); }
	float GetPace() const { return Pace; }
	/** Hvor sterke effektene er denne runden: brannskade, skaden fra sjokkboelger og hvor lenge roettene holder. Reset setter 1. */
	void SetEffectStrength(float Wanted) { EffectStrength = FMath::Max(0.f, Wanted); }
	float GetEffectStrength() const { return EffectStrength; }
	/** Styrken til hver reaksjon denne runden. Reset setter alle til 1. */
	void SetReactionStrength(EHordeReaction Reaction, float Wanted) { ReactionStrength.Set(Reaction, Wanted); }
	float GetReactionStrength(EHordeReaction Reaction) const { return ReactionStrength.Get(Reaction); }
	/** Gjelder til det settes paa nytt. Reset endrer det ikke. */
	void SetHitBonus(const FHordeHitBonus& Bonus) { HitBonus = Bonus; }
	/** Skaden fra angrepene til spilleren ganges med dette naar fienden staar fast. Reset endrer det ikke. */
	void SetRootedDamage(float Factor) { RootedDamage = Factor; }
	/** Element nummer to: legges paa i tillegg i alle angrepene til spilleren, men ikke av brann, skrap og andre effekter. Reset roerer den ikke. */
	void SetSecondEffect(EHordeEffect Effect) { SecondEffect = Effect; }
	EHordeEffect GetSecondEffect() const { return SecondEffect; }
	/** Gjelder til det settes paa nytt. Reset endrer det ikke. */
	void SetAwakening(const FHordeAwakening& InAwakening) { Awakening = InAwakening; }
	const FHordeAwakening& GetAwakening() const { return Awakening; }
	/** Treffet som loeser ut sjokkboelgen. */
	int32 GetMaxCharges() const { return Awakening.bFourthBeat ? AwakeningRules::BeatCharges : ElementEffects::MaxCharges; }
	/** Flammene som har hoppet, og stedene fiender har sprukket, siden forrige ClearAwakeningEvents. Bare til tegning, hoeyst MaxAwakeningEvents av hver. */
	const TArray<FHordeLeap>& GetLeaps() const { return Leaps; }
	const TArray<FVector2f>& GetBursts() const { return StruckBursts; }
	void ClearAwakeningEvents() { Leaps.Reset(); StruckBursts.Reset(); }
	static constexpr int32 MaxAwakeningEvents = 48;
	/** Som et treff uten skade. */
	void ApplyEffect(int32 Index, EHordeEffect Effect);
	/** Lar fienden saa vidt bevege seg saa lenge. Store fiender og bosser stopper ikke. */
	void Stop(int32 Index, float Seconds);

	int32 GetAliveCount() const { return AliveCount; }
	int32 GetKillCount() const { return KillCount; }
	/** Livet fiendene har mistet til dette i runden. */
	double GetDamageDone(EHordeDamage Source) const { return DamageDone[static_cast<int32>(Source)]; }
	/** Det meste en enkelt fiende har mistet i ett slag fra spilleren eller hjelperne i runden. */
	float GetBiggestHit() const { return BiggestHit; }

	// Indekser 0..Num()-1. Kan inneholde nylig drepte fram til neste Step, sjekk IsAlive.
	int32 Num() const { return Positions.Num(); }
	bool IsAlive(int32 Index) const { return States[Index].Health > 0.f; }
	const FVector2f& GetPosition(int32 Index) const { return Positions[Index]; }
	const FVector2f& GetVelocity(int32 Index) const { return Velocities[Index]; }
	float GetRadius(int32 Index) const { return Radii[Index]; }
	float GetTouchDamage(int32 Index) const { return EnemyKinds::Get(States[Index].Kind).TouchDamage * States[Index].TouchScale * GetDamageScale(States[Index].Kind); }
	/** Det skaden fra denne typen ganges med. */
	float GetDamageScale(EHordeKind Kind) const { return EnemyKinds::IsBoss(Kind) ? 1.f : Strength.Damage; }
	const FHordeEnemyState& GetState(int32 Index) const { return States[Index]; }
	const FHordeEffects& GetEffects(int32 Index) const { return Effects[Index]; }
	const TArray<FHordeDying>& GetDying() const { return Dying; }
	/** Hvor horden er, lest fra rutenettet: Visit(midten av ruten, antall) for hver rute med noen i, og en gang for hver store fiende. */
	void VisitCrowd(TFunctionRef<void(const FVector2f&, int32)> Visit) const;
	/** De levende som er farlige aa komme borti, innen Margin fra der de treffer spilleren: Visit(indeks, avstanden dit). Ett oppslag i rutenettet. */
	void VisitNear(const FVector2f& PlayerPosition, float Margin, TFunctionRef<void(int32, float)> Visit) const;

private:
	static constexpr float MinSize = 0.88f;
	static constexpr float MaxSize = 1.16f;
	/** Gjelder bare de som ligger i rutenettet. Store fiender ligger i LargeItems. */
	static constexpr float MaxRadius = Hordespill::EnemyRadius * MaxSize;
	// Minst like stor som stoerste kontaktavstand, saa 3x3 ruter alltid holder.
	static constexpr float CellSize = 110.f;
	static constexpr int32 GridWidth = static_cast<int32>(2.f * Hordespill::ArenaHalfSize / CellSize) + 1;

	/** En gruppe av samme type fra samme sted. De som ikke faar plass, blir Gloamling. */
	void SpawnGroup(EHordeKind Kind, int32 Count, const FVector2f& PlayerPosition);
	void SubStep(float H, const FVector2f& PlayerPosition, bool bChase);
	void KeepOutOfPlayerAndInArena(int32 Index, const FVector2f& PlayerPosition, float StepScale);
	/** Legger effekten paa en levende fiende, dytter og skader den. true hvis den doede. Flytter ingen indekser. */
	bool Hurt(int32 Index, const FVector2f& Direction, float Damage, float Knockback, EHordeEffect Effect, EHordeDamage Source);
	/** Trekker fra livet og teller det fienden faktisk mistet. */
	void LoseHealth(FHordeEnemyState& State, float Damage, EHordeDamage Source);
	void Die(int32 Index, bool bFlower);
	void AddMark(int32 Index, float Amount, EHordeDamage Source, bool bBurn);
	/** Brann, sjokkboelger og nedtelling. bDamage = false naar runden er over: effektene toner ut uten aa drepe. */
	void StepEffects(float H, bool bDamage);
	void React(int32 Index);
	/** Deler ut skaden merkede fiender har samlet. */
	void ShareInk(float H, bool bDamage);
	/** Flammer som hopper, og rotfestede som sprekker. */
	void StepAwakening(bool bDamage);
	bool IsLured(const FVector2f& From) const { return LureLeft > 0.f && FVector2f::DistSquared(From, LurePosition) <= LureRadius * LureRadius; }
	/** Kaller Visit(Index) for alle levende som beroerer sirkelen. */
	template <typename VisitType> void ForEachInCircle(const FVector2f& Center, float Radius, VisitType Visit) const;
	void RemoveDead();
	void ReleaseSlot(int32 Slot, EHordeKind Kind);
	void EnsureGrid() const;
	static int32 CellCoord(float Value);
	/** Knuste naboer utenfor de ni naermeste rutene, og de store. Bare rutene rekkevidden naar inn i, saa rutegrensene aldri avgjoer hvem som teller. */
	int32 CountCrushedBeyond(int32 Index) const;

	TArray<FVector2f> Positions;
	TArray<FVector2f> Velocities;
	TArray<FVector2f> Pushes;
	TArray<float> Radii;
	TArray<FHordeEnemyState> States;
	TArray<FHordeEffects> Effects;
	TArray<FHordeDying> Dying;
	TArray<FHordeDeath> Deaths;
	TArray<FHordeWave> StruckWaves;
	TArray<FHordeEcho> StruckEchoes;
	TArray<FHordeReactionEvent> Reactions;
	/** Bare gyldig i steg der bAnyCrushed er satt. */
	FGravityField Gravity;
	bool bAnyCrushed = false;
	/** Skaden paa merkede fiender siden forrige gang den ble delt ut. */
	float InkPool = 0.f;
	float InkClock = 0.f;
	FVector2f LurePosition = FVector2f(0.f, 0.f);
	float LureRadius = 0.f;
	float LureLeft = 0.f;
	TArray<FHordeHitMark> Marks;
	bool bMarking = false;
	/** Slaar i neste steg, saa et angrep er ferdig med aa telle treff foerst. */
	TArray<FHordeWave> PendingWaves;
	TArray<int32> FreeSlots[EnemyKinds::Num];
	int32 AliveByKind[EnemyKinds::Num] = {};
	TArray<FVector2f> OldPositions;

	// Rutenett bygget med tellesortering. CellStart[c]..CellStart[c+1] er fiendene i rute c.
	mutable TArray<int32> CellStart;
	mutable TArray<int32> CellCursor;
	mutable TArray<int32> CellItems;
	mutable TArray<FVector2f> CellPositions;
	mutable TArray<float> CellRadii;
	/** Store fiender, utenfor rutenettet. Hoeyst noen titall. */
	mutable TArray<int32> LargeItems;
	/** 1 for rutene der en liten fiende kan beroere en stor, saa resten av horden slipper aa sjekke dem. */
	mutable TArray<uint8> CellNearLarge;
	mutable bool bGridDirty = true;

	FRandomStream Random;
	float EffectStrength = 1.f;
	FReactionStrength ReactionStrength;
	FHordeStrength Strength;
	float Pace = 1.f;
	FHordeHitBonus HitBonus;
	float RootedDamage = 1.f;
	EHordeEffect SecondEffect = EHordeEffect::None;
	FHordeAwakening Awakening;
	/** Der noen doede siden forrige steg. */
	TArray<FVector2f> PendingFlames;
	TArray<FVector2f> PendingBursts;
	TArray<FHordeLeap> Leaps;
	TArray<FVector2f> StruckBursts;
	int32 AliveCount = 0;
	/** Den siste som ble delt ut. Nullstilles ikke mellom rundene. */
	int32 LastId = 0;
	int32 KillCount = 0;
	double DamageDone[static_cast<int32>(EHordeDamage::Count)] = {};
	float BiggestHit = 0.f;
	/** Hvor langt spawnkurven er lest, og hvor mange som skal inn naa. Negativ etter en gruppe, saa den vanlige stroemmen venter til kurven er innhentet. */
	int32 SpawnCurveRead = 0;
	float SpawnDue = 0.f;
	float SpawnScale = 1.f;
	float LastSpawnTime = 0.f;
	/** Naar neste gruppe av hver type kommer. */
	float NextGroup[EnemyKinds::Num] = {};
	bool bIntroduced[EnemyKinds::Num] = {};
	int32 ClumpLeft = 0;
	float ClumpAngle = 0.f;
	float Clock = 0.f;
};
