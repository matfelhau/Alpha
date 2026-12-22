#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/Object.h"
#include "HordeRoster.generated.h"

UENUM()
enum class EHordeElement : uint8
{
	Fire,
	Sound,
	Bloom,
};

/** Vaapenet figuren holder. Tomt navn = ikke noe vaapen. */
USTRUCT()
struct FHordeWeapon
{
	GENERATED_BODY()

	/** Vises i menyene, paa engelsk. */
	UPROPERTY(Config) FString Name;
	/** Static Mesh, f.eks. /Game/Figur/Vaapen/Heartbreaker. */
	UPROPERTY(Config) FString Model;
	/** Lengste side i cm i spillet. 0 = modellens egen stoerrelse. */
	UPROPERTY(Config) float Length = 0.f;
	/** I haandbenets rom. */
	UPROPERTY(Config) FRotator Rotation = FRotator::ZeroRotator;
	UPROPERTY(Config) FName HandBone = TEXT("RightHand");
	/** Punktet paa vaapenet som ligger i haanden, som andel av stoerrelsen fra midten: -0.5 til 0.5 paa hver akse. */
	UPROPERTY(Config) FVector Grip = FVector::ZeroVector;
	/** Fra haandleddet ut i haandflaten, i modellens cm. */
	UPROPERTY(Config) float Palm = 0.f;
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
	UPROPERTY(Config) EHordeElement Element = EHordeElement::Fire;
	UPROPERTY(Config) FHordeWeapon Weapon;
	/** Evnene er ferdige. Se UHordeRoster::IsPlayable. */
	UPROPERTY(Config) bool bReady = false;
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
	/** Kastet styrer dette benet og alt over, men ikke bein som begynner paa ett av ordene i CastLoose. */
	UPROPERTY(Config) FName CastFrom = TEXT("Spine1");
	UPROPERTY(Config) TArray<FString> CastLoose;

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

	/** Modellen finnes paa disk. Alltid false med -HordeReserve, til bilder som kan deles. */
	static bool HasModel(const FHordeCharacter& Character);
	static bool HasWeaponModel(const FHordeCharacter& Character);
	/** Kan velges naa: evnene er ferdige, og det finnes en figur aa vise. */
	static bool IsPlayable(const FHordeCharacter& Character);

private:
	UPROPERTY(Config) TArray<FHordeCharacter> Characters;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnHordeSelectionChanged, const FHordeCharacter&);

/** Hvilken figur spilleren har valgt. Varer til spillet lukkes. */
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

	FOnHordeSelectionChanged OnSelectionChanged;

private:
	FName SelectedId;
};
