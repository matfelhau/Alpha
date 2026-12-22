#pragma once

#include "CoreMinimal.h"
#include "Evner/TeamSim.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/Object.h"
#include "HordeRoster.generated.h"

UENUM()
enum class EHordeElement : uint8
{
	Fire,
	Sound,
	Bloom,
	Water,
	Time,
	Gravity,
	Magnetism,
	Ink,
};

/** Hvordan vaapenet holdes. Armens og vaapenets stilling for hver type staar i Vaapengrep.h. */
UENUM()
enum class EHordeHold : uint8
{
	OneHand,
	/** Langt skaft. */
	Pole,
	/** Om halsen. */
	Guitar,
	/** Lang stav. */
	Staff,
	/** Ett i hver haand, laget som ett par. */
	TwinBlades,
	Fan,
	Parasol,
	/** Fjaerpenn, holdt som et spyd. */
	Quill,
};

/** Faktorer paa angrepet. 1 = uendret. */
USTRUCT()
struct FHordeWeaponStats
{
	GENERATED_BODY()

	UPROPERTY(Config) float Damage = 1.f;
	UPROPERTY(Config) float AttackSpeed = 1.f;
	UPROPERTY(Config) float Area = 1.f;

	FHordeWeaponStats operator*(const FHordeWeaponStats& Other) const
	{
		FHordeWeaponStats Result;
		Result.Damage = Damage * Other.Damage;
		Result.AttackSpeed = AttackSpeed * Other.AttackSpeed;
		Result.Area = Area * Other.Area;
		return Result;
	}
};

/** Det som skiller figurene foer vaapen og powerups. Angrepet, farten paa det og rekkevidden staar hos hver evne. */
USTRUCT()
struct FHordeCharacterStats
{
	GENERATED_BODY()

	/** Faktorer paa fullt liv og fart. */
	UPROPERTY(Config) float Health = 1.f;
	UPROPERTY(Config) float MoveSpeed = 1.f;
	/** Sjansen for at et angrep er kritisk, 0 til 1, og faktoren paa skaden da. */
	UPROPERTY(Config) float CritChance = 0.05f;
	UPROPERTY(Config) float CritDamage = 1.5f;
};

/** Et vaapen alle figurer kan holde. Aksene er forklart i Vaapengrep.h: +Z langs skaftet, +X ut av haanden. */
USTRUCT()
struct FHordeWeapon
{
	GENERATED_BODY()

	/** Fast noekkel, smaa bokstaver. */
	UPROPERTY(Config) FName Id;
	/** Vises i menyene, paa engelsk. */
	UPROPERTY(Config) FString Name;
	/** Static Mesh, f.eks. /Game/Figur/Vaapen/Heartbreaker. */
	UPROPERTY(Config) FString Model;
	/** Lengste side i cm i spillet. 0 = modellens egen stoerrelse. */
	UPROPERTY(Config) float Length = 0.f;
	UPROPERTY(Config) EHordeHold Hold = EHordeHold::OneHand;
	/** Punktet som ligger i haanden, som andel av stoerrelsen fra midten: -0.5 til 0.5 paa hver akse. */
	UPROPERTY(Config) FVector Grip = FVector::ZeroVector;
	/** Modellens nullpunkt er grepet. Da brukes ikke Grip. */
	UPROPERTY(Config) bool bGripAtOrigin = false;
	/** Fra modellens akser til de felles. */
	UPROPERTY(Config) FRotator Rotation = FRotator::ZeroRotator;

	/** Stjerner, 3 til 5. */
	UPROPERTY(Config) int32 Rarity = 3;
	UPROPERTY(Config) FHordeWeaponStats Stats;
	/** Figuren dette er signaturvaapenet til. Tom for vanlige vaapen. */
	UPROPERTY(Config) FName SignatureOf;
	/** Kommer i tillegg til Stats, bare naar SignatureOf holder det. */
	UPROPERTY(Config) FHordeWeaponStats SignatureBonus;
};

/** Der figuren holder vaapen. Likt for alle vaapen. */
USTRUCT()
struct FHordeHandMount
{
	GENERATED_BODY()

	/** Haandbenet, eller et eget festeben under det. */
	UPROPERTY(Config) FName Bone = TEXT("RightHand");
	/** Benet har alt de felles aksene og ligger i grepet, f.eks. Weapon_R. Offset brukes ikke. */
	UPROPERTY(Config) bool bAligned = false;
	/** Fra haandleddet til haandflaten i de felles aksene, i modellens cm. */
	UPROPERTY(Config) FVector Offset = FVector(9.0, -2.5, 0.0);
	/** false naar animasjonene selv foerer vaapenarmen. */
	UPROPERTY(Config) bool bPoseArm = true;
};

/** En figur i spillet. Alle settes i [/Script/Hordespill.HordeRoster] i Config/DefaultGame.ini. */
USTRUCT()
struct FHordeCharacter
{
	GENERATED_BODY()

	/** Fast noekkel, smaa bokstaver. */
	UPROPERTY(Config) FName Id;
	/** Vises i menyene, paa engelsk. */
	UPROPERTY(Config) FString Name;
	/** Elementet fra start. Spillet skal spoerre UHordeSelection::GetElement, for spilleren kan ha byttet. */
	UPROPERTY(Config) EHordeElement Element = EHordeElement::Fire;
	/** Det figuren kan velge mellom. Tom = bare Element. */
	UPROPERTY(Config) TArray<EHordeElement> Elements;
	/** Vaapentypen figuren bruker. */
	UPROPERTY(Config) EHordeHold WeaponType = EHordeHold::OneHand;
	/** Id i vaapenlisten. Tom = ikke noe vaapen fra start. */
	UPROPERTY(Config) FName DefaultWeapon;
	UPROPERTY(Config) FHordeHandMount Hand;
	UPROPERTY(Config) FHordeCharacterStats Stats;
	/** Evnene er ferdige. Se UHordeRoster::IsPlayable. */
	UPROPERTY(Config) bool bReady = false;
	/** Element, vaapen og evner er ikke bestemt. Figuren vises uten dem og kan ikke spilles, om ikke bTrial er satt. */
	UPROPERTY(Config) bool bUndecided = false;
	/** Med bUndecided: kan likevel proeves i en runde, med et laant angrep i Abilities. */
	UPROPERTY(Config) bool bTrial = false;
	/** Kan spilles med den midlertidige figuren paa Unreals mannequin naar modellen mangler. */
	UPROPERTY(Config) bool bStandIn = false;
	/** Navnene paa evnene, i rekkefoelge. Den foerste er grunnangrepet. */
	UPROPERTY(Config) TArray<FName> Abilities;

	/** Skeletal Mesh med eget skjelett og egne materialer, f.eks. /Game/Figur/V3/Modell. */
	UPROPERTY(Config) FString Model;
	/** Animasjoner paa samme skjelett. Manglende animasjoner gir hvilestilling. */
	UPROPERTY(Config) FString Idle;
	UPROPERTY(Config) FString Run;
	UPROPERTY(Config) FString Death;
	UPROPERTY(Config) float RunRate = 1.f;
	UPROPERTY(Config) float DeathRate = 1.f;
	/** Valgfri kasteanimasjon for overkroppen, og sekundet i den der angrepet slippes. */
	UPROPERTY(Config) FString Cast;
	UPROPERTY(Config) float CastRelease = 0.33f;
	/** Sveipene i naerkamp, i samme rekkefoelge som FSlashSettings::Steps. */
	UPROPERTY(Config) TArray<FString> Sweeps;
	/** Kastet styrer dette benet og alt over, men ikke bein som begynner paa ett av ordene i CastLoose. */
	UPROPERTY(Config) FName CastFrom = TEXT("Spine1");
	UPROPERTY(Config) TArray<FString> CastLoose;
	/** Valgfritt. Sveipene tar ogsaa over dette benet og alt under, rundt treffet. Til spark, der beina maa vaere med. */
	UPROPERTY(Config) FName SweepFrom;

	/** 0 = regnes ut, saa figuren blir Height cm hoey. */
	UPROPERTY(Config) float Scale = 0.f;
	UPROPERTY(Config) float Height = 215.f;
	/** Rotasjon som faar figuren til aa se langs +Y. Normalt null etter FBX-import. */
	UPROPERTY(Config) FRotator Rotation = FRotator::ZeroRotator;
	/** Benet angrepene starter fra. Fire har en flamme der, FlameLift cm over. */
	UPROPERTY(Config) FName HandBone = TEXT("RightHand");
	UPROPERTY(Config) float FlameLift = 5.f;
	/** Beina som strekker armen fram ved kast. Tomme navn lar animasjonene styre armen. */
	UPROPERTY(Config) FName UpperArm;
	UPROPERTY(Config) FName LowerArm;
};

/** Klippene en figur spiller mellom rundene av Idle paa Characters. */
USTRUCT()
struct FHordeIdleActs
{
	GENERATED_BODY()

	UPROPERTY(Config) FName Character;
	/** Slutten paa navnet, etter figurens Idle: «Spark» gir ..._IdleSpark. */
	UPROPERTY(Config) TArray<FString> Clips;
};

/** Alle figurene i spillet, i rekkefoelgen de vises. */
UCLASS(Config = Game, DefaultConfig)
class HORDESPILL_API UHordeRoster : public UObject
{
	GENERATED_BODY()

public:
	static const UHordeRoster& Get();
	const TArray<FHordeCharacter>& GetCharacters() const { return Characters; }
	/** null for ukjent id. */
	const FHordeCharacter* Find(FName Id) const;
	const TArray<FHordeWeapon>& GetWeapons() const { return Weapons; }
	/** null for ukjent id. */
	const FHordeWeapon* FindWeapon(FName Id) const;
	/** Stiene til klippene. Tom hvis figuren ikke har noen. */
	TArray<FString> GetIdleActs(const FHordeCharacter& Character) const;
	/** Posituren naar figuren trekkes. Ligger ved siden av Idle, og kan mangle paa disken. */
	static FString GetRevealPath(const FHordeCharacter& Character);
	/** Figuren paa tittelskjermen og i hovedmenyen. None = den som er valgt. */
	FName GetCover() const { return Cover; }

	/** Modellen finnes paa disk. Alltid false med -HordeReserve, til bilder som kan deles. */
	static bool HasModel(const FHordeCharacter& Character);
	static bool HasWeaponModel(const FHordeWeapon& Weapon);
	/** Kan velges naa: evnene er ferdige, og det finnes en figur aa vise. */
	static bool IsPlayable(const FHordeCharacter& Character);

	/** true: figurene bruker bare vaapen av egen type. false: alle bruker alt. */
	UPROPERTY(Config) bool bWeaponsByType = true;
	/** false: vaapnene gir bare virkninger og vises ikke i haanden. */
	UPROPERTY(Config) bool bShowWeapons = false;

private:
	friend struct FRosterTestAccess;
	UPROPERTY(Config) TArray<FHordeCharacter> Characters;
	UPROPERTY(Config) TArray<FHordeWeapon> Weapons;
	UPROPERTY(Config) TArray<FHordeIdleActs> IdleActs;
	UPROPERTY(Config) FName Cover;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnHordeSelectionChanged, const FHordeCharacter&);
/** Figurens id og vaapenets. Vaapenet er None naar figuren ikke har noe. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnHordeWeaponChanged, FName, FName);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnHordeElementChanged, FName, EHordeElement);

/** Hvilken figur spilleren har valgt, og vaapenet og elementet til hver figur. Varer til spillet lukkes. */
UCLASS()
class HORDESPILL_API UHordeSelection : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UHordeSelection* Get(const UObject* WorldContext);

	/** Den valgte, ellers den foerste som kan spilles. Listen er aldri tom. */
	const FHordeCharacter& GetSelected() const;
	/** Angrepene spoer om dette. Uten valgt figur, f.eks. i tester, er svaret nei. */
	static bool HasAbility(const UObject* WorldContext, FName Ability);
	/** Tas i bruk ved neste runde. false hvis figuren er ukjent eller ikke kan spilles. */
	bool SelectCharacter(FName Id);
	/** Velger figuren og starter en ny runde med en gang. false hvis den ikke kan spilles, eller kartet ikke har AHordeGameMode. */
	bool StartRun(FName Id);

	/** Valgt vaapen, ellers figurens eget. null naar figuren ikke har noe. */
	const FHordeWeapon* GetWeapon(FName CharacterId) const;
	/** Regelen for hvem som kan bruke hva staar bare her. Se UHordeRoster::bWeaponsByType. */
	TArray<const FHordeWeapon*> GetWeaponsFor(FName CharacterId) const;
	/** Ukjent vaapen gir figurens eget og false. Et vaapen figuren ikke kan bruke, gir false uten aa endre noe. */
	bool EquipWeapon(FName CharacterId, FName WeaponId);
	bool IsSignature(FName CharacterId, FName WeaponId) const;
	/** Samlet for figur og vaapen, med signaturbonus. Uten vaapen er alt 1. */
	FHordeWeaponStats GetWeaponStats(FName CharacterId, FName WeaponId) const;
	/** For vaapenet figuren holder. Alle angrep leser verdiene herfra. */
	FHordeWeaponStats GetWeaponStats(FName CharacterId) const;

	FOnHordeSelectionChanged OnSelectionChanged;
	FOnHordeWeaponChanged OnWeaponChanged;

	/** Valgt element, ellers figurens eget. Runden som gaar, bruker AIldriPawn::GetElement. */
	EHordeElement GetElement(FName CharacterId) const;
	/** Tom bare for en ukjent figur. */
	TArray<EHordeElement> GetElementsFor(FName CharacterId) const;
	/** Gjelder fra neste runde. false hvis figuren ikke kan bruke elementet, og da endres ingenting. */
	bool SetElement(FName CharacterId, EHordeElement Element);
	FOnHordeElementChanged OnElementChanged;

	/** Hjelperne i neste runde, hoeyst TeamRules::NumHelpers. Den valgte figuren er aldri med. */
	TArray<FName> GetHelpers() const;
	/** Figuren kan spilles, har en evne aa hjelpe med, og er ikke den valgte. */
	bool CanHelp(FName Id) const;
	/** Legger til eller tar bort. false naar hun ikke kan hjelpe, eller laget er fullt. Gjelder fra neste runde. */
	bool ToggleHelper(FName Id);
	/** Ogsaa naar en annen figur velges, for da kan laget se annerledes ut. */
	FSimpleMulticastDelegate OnHelpersChanged;

private:
	friend struct FRosterTestAccess;
	const UHordeRoster& GetRoster() const { return TestRoster ? *TestRoster : UHordeRoster::Get(); }

	/** Bare testene setter denne. */
	UPROPERTY() TObjectPtr<const UHordeRoster> TestRoster;
	FName SelectedId;
	/** Bare det som er byttet. */
	TMap<FName, FName> Equipped;
	TMap<FName, EHordeElement> ChosenElements;
	FTeamPick Team;
};
