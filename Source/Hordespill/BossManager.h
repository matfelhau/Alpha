#pragma once

#include "CoreMinimal.h"
#include "ElementEffects.h"
#include "Fiender/BossMoments.h"
#include "Fiender/BossSim.h"
#include "Fiender/StageSim.h"
#include "GameFramework/Actor.h"
#include "BossManager.generated.h"

class AIldriPawn;
struct FTrainingSetup;
class FEnemyShotSim;
class FHordeSim;
class UInstancedStaticMeshComponent;

/** Styrer og tegner bossene, og varslene paa bakken. Eies og drives av AHordeManager. */
UCLASS()
class HORDESPILL_API ABossManager : public AActor
{
	GENERATED_BODY()

public:
	ABossManager();

	/** Training er tomt i vanlige runder. */
	void ResetForRun(const FHordePlan& Plan, const FTrainingSetup* Training = nullptr);
	/** Den andre bossen, til kampene med to. Denne styrer og tegner den. Settes en gang. */
	void SetPartner(ABossManager* InPartner);
	/** Reglene spilleren har valgt, se FBossSim::SetRules. Settes foer ResetForRun. */
	void SetRules(float Pace, float Schedule)
	{
		Brain.SetRules(Pace, Schedule);
		if (Partner) { Partner->SetRules(Pace, Schedule); }
	}
	/** Fra neste ankomst kommer begge bossene samtidig. */
	void SetPair(bool bWanted) { bPair = bWanted; }
	/** Hjernen, en gang per rute foer FHordeSim::Step. Ringene treffer gjennom Ildri. */
	void BeforeStep(float DeltaSeconds, float RunTime, const FVector2f& Player, bool bChase, FHordeSim& Sim, FEnemyShotSim& Shots, AIldriPawn* Ildri);
	/** Tegningen, etter FHordeSim::Step. */
	void Update(float DeltaSeconds, const FHordeSim& Sim);

	/** Hvor mye av den vanlige horden som skal komme inn naa, 0..1. */
	float GetSpawnScale() const { return Partner ? FMath::Min(Brain.GetSpawnScale(), Partner->Brain.GetSpawnScale()) : Brain.GetSpawnScale(); }
	/** Den andre bossen mens begge lever, ellers null. Alt annet her gjelder den foerste av dem som lever. */
	const ABossManager* GetSecond() const { return bAlive && Partner && Partner->bAlive ? Partner.Get() : nullptr; }
	/** false naar ingen boss lever. */
	bool GetBossBar(FString& OutName, float& OutFraction) const;
	/** Under disse andelene av livet begynner neste fase. */
	static TConstArrayView<float> GetPhaseMarks();
	/** Navnet og tegnet til angrepet som varsles, og et sted paa bakken til hoeyre for bossen. 0 naar det ikke er noe aa vise. */
	float GetAttackNotice(FString& OutName, FName& OutIcon, FVector& OutPlace) const;
	/** Skaden i treffet som felte bossen. Kalles foer Update. Uten den vises ikke det siste treffet. */
	void NoteFinalHit(float Damage) { FinalDamage = Damage; }
	/** Linjen som velter bossen. */
	const FBossBreak& GetBreak() const { return GetLead().Brain.GetBreak(); }
	/** Ankomsten, det siste treffet og seieren. */
	const FBossMoments& GetMoments() const { return Moments; }
	/** Det som ligger paa bossen naa. Tomt naar ingen lever. */
	const FHordeEffects& GetBossEffects() const { return GetLead().BossEffects; }
	/** Hvem som lever, og hvor. false naar ingen boss lever. */
	bool GetBossPlace(EHordeKind& OutKind, FVector2f& OutPosition) const;
	/** Midt paa kroppen til den som lever, eller den som nettopp falt. */
	FVector GetLastPlace() const { const FVector2f At = GetLead().Shown.Position; return FVector(At.X, At.Y, 150.0); }
	/** Styrken paa varselet, 0..1. */
	float GetAnnouncement(FString& OutText) const;
	/** Navnet paa neste boss og naar i runden den kommer. false mens en boss lever. */
	bool GetNextBoss(FString& OutName, float& OutRunTime) const;
	/** Bare tiden, uten tekst, saa den kan leses hver rute. */
	bool GetNextBossTime(float& OutRunTime) const { EHordeKind Kind; return !(Partner && Partner->bAlive) && Brain.GetNext(Kind, OutRunTime); }
	/** Navnene paa bossene som er slaatt i runden, i rekkefoelge. */
	TArray<FString> GetDefeatedNames() const;

protected:
	virtual void BeginPlay() override;

private:
	/** Fast pool av en grunnform. Ubrukte har skala 0. */
	struct FPool
	{
		UInstancedStaticMeshComponent* Mesh = nullptr;
		TArray<FTransform> Now;
		TArray<FTransform> Before;
		TArray<float> Data;
		int32 Used = 0;
		int32 LastUsed = 0;
		/** Delene staar i samme rekkefoelge hver rute, saa forrige transform gir riktige bevegelsesvektorer. */
		bool bMoves = true;
	};

	/** Stillingen denne ruten, felles for grunnformene og en ekte modell. */
	struct FPose
	{
		FVector Base = FVector::ZeroVector;
		FQuat Turn = FQuat::Identity;
		FVector Stretch = FVector::OneVector;
		float Flash = 0.f;
		/** Effektene paa fienden. */
		FShownEffects On;
		/** The Bellwether: hodet ned, og svingen paa bjella. */
		float Head = 0.f;
		float Bell = 0.f;
		/** Mother Lantern: vingene opp, i radianer. */
		float Wings = 0.f;
		/** Lyset i bjella eller lykta. */
		float Light = 1.f;
	};

	UInstancedStaticMeshComponent* MakeMesh(const TCHAR* Name, bool bShadow);
	static void SetUp(FPool& Pool, UInstancedStaticMeshComponent* Mesh, const TCHAR* MeshPath, int32 Count, bool bMoves);
	void SetUpModel(int32 Which, UInstancedStaticMeshComponent* Mesh, const TCHAR* Name);
	static void Push(FPool& Pool, const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Flash, float Glow);
	static void Flush(FPool& Pool, bool bContinues);
	/** En del av kroppen. Place og Diameter er i cm foer strekk. */
	static void Part(FPool& Pool, const FPose& Stance, const FVector& Place, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Glow);

	/** Teller i ekte tid og styrer farten i spillet mens en boss kommer. Med to bosser vises seieren naar den siste faller. */
	void StepMoments(bool bFellNow);
	/** Den som lever, eller den som falt sist. */
	const ABossManager& GetLead() const;
	static FString GetBossName(EHordeKind Kind);
	/** Eneste sted farten i spillet settes. Tregest vinner av bossen og naerbildet av en evne. */
	void SetTimeScale(float Scale);
	void Animate(float DeltaSeconds, const FHordeSim& Sim);
	void DrawBoss();
	void DrawModel(int32 Which);
	void DrawBellwether();
	void DrawLantern();
	void DrawFall();

	void DrawLane();
	void DrawStake(const FVector& Place, const FLinearColor& Color, float Glow);
	void DrawRings();
	void DrawCasting();
	/** Stjerner rundt hodet mens den ligger nede. */
	void DrawBroken();
	/** En bue langs bakken med de samme aapningene som ringen. */
	void DrawArc(const FBossRing& Ring, float Radius, float Width, float Tall, const FColor& Color, float Glow, int32 Skip);
	void DrawCircle(const FVector2f& Center, float Radius, float Width, int32 Parts, const FColor& Color, float Glow);

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CylinderMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> MarkMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> OrbMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BellwetherMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> LanternMesh;

	UPROPERTY() TObjectPtr<ABossManager> Partner;
	/** Denne er den andre bossen, og kommer bare naar den foerste ber om det. */
	bool bIsPartner = false;
	bool bPair = false;
	/** Noen av de to levde forrige rute. */
	bool bAnyAlive = false;
	bool bPartnerLast = false;

	FPool Balls;
	FPool Cones;
	FPool Cylinders;
	/** Varslene paa bakken. Kaster ikke skygge. */
	FPool Marks;
	FPool Orbs;
	/** Ekte modeller, en instans hver. Mesh er null naar modellen ikke finnes. */
	FPool Models[2];

	FBossSim Brain;
	FBossMoments Moments;
	FHordeEffects BossEffects;
	float RunTimeNow = 0.f;
	float FinalDamage = 0.f;
	/** Farten som sist ble satt. */
	float TimeScale = 1.f;
	/** Den som tegnes, ogsaa mens den faller. */
	FBossView Shown;
	FPose Pose;
	bool bAlive = false;
	/** Sekunder siden den falt, -1 naar ingen faller. */
	float FallTime = -1.f;
	float Age = 0.f;
	float Clock = 0.f;
	float Gait = 0.f;
	/** Hvor hoeyt Mother Lantern svever. */
	float Lift = 0.f;
	int32 RunSeed = 1;
};
