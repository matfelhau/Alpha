#pragma once

#include "CoreMinimal.h"
#include "AbilitySim.h"
#include "ElementEffects.h"
#include "Evner/AbilityMoments.h"
#include "Evner/AbilityRepeats.h"
#include "Evner/EffektForm.h"
#include "Evner/EffektMesh.h"
#include "GameFramework/Actor.h"
#include "InstancePool.h"
#include "AbilityManager.generated.h"

class AHordeManager;
enum class EHordeDamage : uint8;
enum class EHordeElement : uint8;
struct FUpgradeFactors;
class AIldriPawn;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UProceduralMeshComponent;

/**
 * Evnene spilleren utloeser, i to plasser: Q er Abilities[1] i figurlisten, og E er Abilities[2].
 * Nye evner faar et navn og en nedkjoeling i SetUpSlots, og det de gjoer i Use.
 */
UCLASS()
class HORDESPILL_API AAbilityManager : public AActor
{
	GENERATED_BODY()

public:
	static constexpr int32 NumSlots = 2;

	struct FSlot
	{
		/** Tom naar figuren ikke har noe her ennaa. */
		FName Ability;
		FAbilityCooldown Cooldown;
		bool IsUsed() const { return !Ability.IsNone(); }
	};

	AAbilityManager();
	virtual void Tick(float DeltaSeconds) override;

	void ResetForRun();
	/** Trykk paa Q (0) eller E (1). Utloeses i neste rute, etter at spilleren og horden er flyttet. */
	void Press(int32 Slot);
	/** Evnen til en hjelper i laget, der hun staar. Hun har sin egen ventetid, i ATeamManager. */
	void UseAssist(FName Ability, const FVector2f& Position, EHordeElement Element, EHordeDamage Source);
	/** Talentet til grunnangrepet i denne runden. */
	int32 GetBasicLevel() const { return BasicLevel; }
	/** Det samme en gang til om litt, fra et Helper-kort. */
	void RepeatAssist(FName Ability, const FVector2f& Position, EHordeElement Element, EHordeDamage Source);
	const FSlot& GetSlot(int32 Slot) const { return Slots[Slot]; }
	/** Navnet paa evnen som ble brukt, og naerbildet. Farten i spillet styres av ABossManager, som leser den herfra. */
	const FAbilityMoments& GetMoments() const { return Moments; }

protected:
	virtual void BeginPlay() override;

private:
	/** En puls som brer seg. Skaden er gjort i det den starter. */
	struct FBurstLook
	{
		FVector2f Center = FVector2f(0.f, 0.f);
		EHordeEffect Effect = EHordeEffect::None;
		float Radius = 0.f;
		float Age = 0.f;
	};

	/** Smellet nummer to i Burst, der det foerste var. */
	struct FBurstRepeat
	{
		FVector2f Position = FVector2f(0.f, 0.f);
		EHordeEffect Effect = EHordeEffect::None;
		EHordeDamage Source;
		float Left = 0.f;
		/** Foelger det foerste smellet. */
		float Crit = 1.f;
	};

	/** En evne som gaar av en gang til. */
	struct FRepeat
	{
		FName Ability;
		FVector2f Position = FVector2f(0.f, 0.f);
		EHordeElement Element;
		EHordeDamage Source;
		/** Fra en hjelper, og da med full styrke. */
		bool bAssist = false;
		/** Foelger den foerste gangen. */
		float Crit = 1.f;
	};

	void SetUpSlots();
	/** Bruker evnen i plassen og viser det paa skjermen. */
	void UseSlot(int32 Slot, AIldriPawn& Ildri, AHordeManager& Horde, const FUpgradeFactors& Factors, float Crit = 1.f);
	/** Gir evnene tallene fra talentene. */
	void SetUpTalents();
	/** Kortene som gjelder en bestemt evne, se Upgrades/SpecialCards.h. */
	void ApplyCards(FSlot& Slot, const AIldriPawn& Ildri, const FUpgradeFactors& Factors, float Crit);
	void StepRepeats(float DeltaSeconds, bool bFighting, AIldriPawn& Ildri, AHordeManager& Horde, const FUpgradeFactors& Factors);
	void Use(FName Ability, AIldriPawn& Ildri, AHordeManager& Horde, const FUpgradeFactors& Factors, float Crit = 1.f);
	void UseBurst(const FVector2f& Position, EHordeEffect Effect, AIldriPawn& Ildri, AHordeManager& Horde, const FUpgradeFactors& Factors, EHordeDamage Source, float Crit = 1.f, bool bAgain = false);
	/** false naar det ikke er noe aa bruke den paa, saa ventetiden ikke kastes bort. */
	bool CanUse(FName Ability, bool bAuto) const;
	/** Rutene for Q og E under spillet. Tom naar figuren ikke har noen. */
	void ShowSlots(float Speed) const;
	void DrawTrail();
	void DrawBursts();
	/** Trail og Burst for Fire, Sound og Bloom, med formene i Evner/EffektForm. */
	void DrawForms();
	void ShowForm(UProceduralMeshComponent* Mesh);
	/** Det som staar opp av bakken i sporet og pulsen: flammer, lydstolper eller spirer. */
	void PushGrowth(const FVector& Ground, double Tall, double Seed, EHordeEffect Effect);

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> TrailMesh;
	/** En per puls som kan vare samtidig. */
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> BurstMeshes;
	UPROPERTY() TObjectPtr<UMaterialInterface> FormMaterial;

	FInstancePool Balls;
	FInstancePool Cones;
	FEffektMesh TrailForm = FEffektMesh(EffektForm::TrailRows);
	FEffektMesh BurstForm = FEffektMesh(EffektForm::BurstRows);
	FSlot Slots[NumSlots];
	FAbilityMoments Moments;
	TAbilityRepeats<FRepeat> Repeats;
	FUseCounter TwiceUses;
	FUseCounter SoonerUses;
	FTrailSim Trail;
	FBurstSettings Burst;
	TArray<FBurstLook> Bursts;
	TOptional<FBurstRepeat> Repeat;
	int32 BasicLevel = 1;
	EHordeEffect TrailEffect = EHordeEffect::None;
	/** Reach gjoer sporet bredere. */
	float TrailScale = 1.f;
	float Clock = 0.f;
	/** Hvor lenge et trykk rett foer evnen er klar, fortsatt gjelder. */
	float Pressed[NumSlots] = {};
	bool bSlotsReady = false;
	bool bLinked = false;
};
