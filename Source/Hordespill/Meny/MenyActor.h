#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Inngang.h"
#include "KortOeyeblikk.h"
#include "MenyFlyt.h"
#include "MenyInnstillinger.h"
#include "Styling/SlateBrush.h"
#include "TalentVisning.h"
#include "MenyActor.generated.h"

class AHordeGameMode;
class FMenyTaster;
class FNavigationConfig;
class SMenyRot;
class UCameraComponent;
class UIldriFigure;
class UProceduralMeshComponent;
class UStaticMeshComponent;
enum class EHordeElement : uint8;
class UTexture2D;
struct FMenyUtsnitt;
struct FRundeResultat;

/** Et kort i oppgraderingsvalget. All tekst paa engelsk. */
struct FMenyKort
{
	/** Tegnet paa kortet: Reach, Tempo, Power, Swift, Magnet, Vitality, Potency eller Fusion. Andre faar en ruter. */
	FName Icon;
	FString Name;
	FString Text;
	/** Nivaaet spilleren har fra foer (0 = nytt), og det hoeyeste. */
	int32 Level = 0;
	int32 MaxLevel = 0;
	/** Nivaaer kortet gir. Kortet viser Level + Gain. */
	int32 Gain = 1;
	/** 3 til 5 gir stjerner og kant i fargen til sjeldenheten. 0 = ingen. */
	int32 Stars = 0;
	/** Et vanlig kort med nivaaer, som kan fjernes og spares. */
	bool bLeveled = false;
	/** Fusion har sin egen skjerm, og snus ikke. */
	bool bFusion = false;
	/** Et kort for en figur, en hjelper, en boss eller en reaksjon. Se Upgrades/SpecialCards.h. */
	bool bSpecial = false;
	/** Naerbildet av figuren vises i stedet for tegnet. */
	FName Portrait;
	/** To elementer som reagerer. Kortet deles i fargene deres. */
	TArray<EHordeElement> Pair;
	/** Merket over kortet, f.eks. hvem det kommer fra. */
	FString Tag;
	/** En av favorittene spilleren har valgt. */
	bool bFavourite = false;
	/** Satt paa kort som hoerer til et element. De faar tegnet og fargen til det. */
	TOptional<EHordeElement> Element;
	/** Evnen kortet passer best til, av dem spilleren har. */
	FString GoodWith;
	/** Det kortet gir til sammen paa hvert nivaa, fra nivaa 1. Staar paa baksiden. */
	TArray<FString> LevelTexts;
};

/** Valgene under kortene. */
enum class EKortvalg : uint8 { Reroll, Banish, Hold, Count };

struct FMenyKortvalg
{
	int32 Rerolls = 0;
	int32 Banishes = 0;
	int32 Holds = 0;
	/** Nytt tall for hvert valg i runden, men det samme etter Reroll, Banish og Hold. */
	int32 Round = 0;
	/** Navnet paa kortet som er spart til neste nivaa. */
	FString Held;
	int32 GetLeft(EKortvalg Choice) const { return Choice == EKortvalg::Reroll ? Rerolls : Choice == EKortvalg::Banish ? Banishes : Holds; }
	bool CanUse(EKortvalg Choice, const FMenyKort* Card) const { return GetLeft(Choice) > 0 && (Choice == EKortvalg::Reroll || (Card && Card->bLeveled)); }
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMenyKortValgt, int32);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMenyKortvalg, EKortvalg, int32);

/**
 * Menyene fra spillet aapnes til runden starter, og pause og resultat etterpaa.
 * Bakgrunnen er selve spillverdenen: figuren staar paa slagfeltet, og kameraet reiser opp til spillkameraet naar runden starter.
 */
UCLASS()
class HORDESPILL_API AMenyActor : public AActor
{
	GENERATED_BODY()

public:
	AMenyActor();
	/** Automatiske kjoeringer gaar rett inn i runden. -HordeUtenMeny gjoer det samme. */
	static bool IsWanted();
	/** -MenyBilder tar skjermbilde av hver skjerm i Saved/Skjermbilder og avslutter. */
	static bool IsPhotographing();

	virtual void Tick(float DeltaSeconds) override;

	const FMenyFlyt& GetFlow() const { return Flow; }
	/** Tittel, hovedmeny, figurer eller paa vei inn: runden staar stille. */
	bool IsBeforeRun() const;
	bool IsHidingMeters() const { return Flow.IsHidingMeters() || bLeavePending; }
	/** Pausemenyen eller oppgraderingskortene er oppe: runden er i gang, men staar stille. */
	bool IsPaused() const { return Flow.IsHoldingRun(); }
	/** Sekunder paa denne skjermen. */
	float GetSideTime() const { return SideTime; }
	/** Figuren vises foer kameraet reiser inn i runden. */
	const FInngang& GetEntrance() const { return Entrance; }
	/** 0..1 paa vei inn i runden, fra Play til den begynner. */
	float GetEnterProgress() const { return Flow.GetSide() == EMenyside::Entering ? Entrance.GetProgress() : 0.f; }
	/** 0..1 for reisen til kameraet. 0 mens figuren vises. */
	float GetTravelProgress() const { return Flow.GetSide() == EMenyside::Entering ? Entrance.GetTravel() : 0.f; }
	/** 0..1, svart over alt. */
	float GetCurtain() const;
	int32 GetShownFigure() const { return ShownFigure; }
	bool IsSelected(int32 Index) const;
	/** Resultatet er lest, og skjermen kan vises. */
	bool IsResultReady() const { return bResultReady; }
	/** Leses ogsaa naar runden pauses. */
	const FRundeResultat& GetResult() const { return *Result; }
	/** Et eksempel paa de siste treffene. Bare til bilder. */
	void ShowExampleDeath();
	/** Et eksempel i stedet for den ekte runden. Bare til bilder. */
	void SetExampleResult();

	// Fra tastatur, mus og kontroller.
	void Move(int32 Step);
	void Mark(int32 Index) { Flow.Mark(Index); }
	void Confirm();
	void Choose(EMenyvalg Choice);
	void Back();
	/** Aapner en side som er meldt inn i MenyMelding.h, fra en meny eller midt i runden. Runden staar til man gaar tilbake. */
	void OpenPage(FName Id);
	/** Rett inn i runden fra hovedmenyen eller en side derfra. */
	void StartRun();
	/** Til hovedmenyen fra runden, pausen, resultatet eller en side derfra. ThenPage aapnes oppaa hovedmenyen. */
	void LeaveRun(FName ThenPage = NAME_None);
	/** Bygger siden, tillegget eller fanen som er meldt inn, paa nytt. Trengs bare naar delene i den er byttet ut. */
	void RebuildPage() { Flow.Renew(); }
	void ShowFigure(int32 Index);
	void SelectShownFigure();
	void MoveTab(int32 Step) { Flow.MoveTab(Step); }
	void ShowTab(EMenyfane Tab) { Flow.ShowTab(Tab); }
	void ShowRun(bool bShow) { Flow.ShowRun(bShow); }
	void ShowSettingsTab(EMenyinnstillingsfane Tab) { Flow.ShowSettingsTab(Tab); }
	void SetKeys(const FMenyTaster& Keys);
	/** Plassen til delene av skjermen under runden. Gjelder med en gang, og lagres naar siden lukkes. */
	void SetPlaces(const FHudPlass& Places);
	/** Bakgrunnen til forhaandsvisningen i Settings. null naar filen ikke er paa plass. */
	const FSlateBrush* GetPreviewImage();
	const FMenyInnstillinger& GetSettings() const { return Settings; }
	/** Skjerm og grafikk som er endret, men ikke tatt i bruk. */
	bool HasPendingVideo() const { return !Settings.HasSameVideo(InUse); }
	void ChangeSetting(EMenyinnstilling Row, int32 Step);
	/** Volum og risting. Gjelder med en gang. */
	void SetVolume(EMenyinnstilling Row, int32 Percent);
	void ApplyVideo();
	/** Tar i bruk en kvalitet fra Compare Graphics, og gaar tilbake til Settings. */
	void UseQuality(int32 Level);
	/** Talents til figuren som vises. */
	FTalentVisning GetTalents() const;
	void MarkTalent(int32 Index);
	/** Betaler for neste nivaa av det markerte talentet. Skjer ikke noe hvis det ikke gaar. */
	void UpgradeTalent();
	/** Eksempeltall til bilder av siden. */
	void ShowSampleTalents(const TArray<int32>& Levels, int32 Embers);
	/** Neste element paa Overview, neste vaapen paa Weapon og neste talent paa Talents. */
	void MoveOption(int32 Step);
	/** Hvor mange det er aa velge mellom paa fanen som vises. */
	int32 GetNumOptions() const;

	void NotifyPlayerDied();

	/**
	 * Viser kortene og stopper runden. Tom liste lukker dem og lar runden gaa videre.
	 * Kalles paa nytt etter hvert valg, ogsaa naar flere nivaaer kom paa en gang.
	 */
	void SetOffer(const TArray<FMenyKort>& Cards, const FMenyKortvalg& Choices = FMenyKortvalg());
	const FMenyKortvalg& GetCardChoices() const { return CardChoices; }
	/** Fusion-skjermen er lagt bort i dette valget. Ved neste nivaa kommer den igjen. */
	void HideFusion() { FusionHiddenRound = CardChoices.Round; }
	bool IsFusionHidden() const { return FusionHiddenRound == CardChoices.Round; }
	/** Det markerte kortet, eller null. */
	const FMenyKort* GetMarkedCard() const;
	/** Reroll, Banish eller Hold paa det markerte kortet. */
	void UseCardChoice(EKortvalg Choice);
	/** Valget, og plassen til det markerte kortet. Svaret kommer med SetOffer. */
	FOnMenyKortvalg OnCardChoice;
	const TArray<FMenyKort>& GetOffer() const { return Offer; }
	/** Kortet naadde toppen. Runden staar stille til oeyeblikket er over, og saa meldes OnMaxedDone. */
	void ShowMaxed(const FMenyKort& Card);
	FSimpleMulticastDelegate OnMaxedDone;
	const FKortOeyeblikk& GetMaxed() const { return Maxed; }
	const FMenyKort& GetMaxedCard() const { return MaxedCard; }
	/** Et nytt kort med 5 stjerner snus mens de andre venter. */
	const FKortOeyeblikk& GetReveal() const { return Reveal; }
	bool IsRevealed(int32 Index) const { return Reveal.IsOn() && Index == RevealCard; }
	/** Baksiden av det markerte kortet vises saa lenge tasten holdes. */
	void SetFlipping(bool bFlip) { bFlipping = bFlip; }
	bool IsFlipping(int32 Index) const { return bFlipping && Flow.GetSide() == EMenyside::Upgrade && Index == Flow.GetMarked(); }
	/** Viser det en kiste ga, og stopper runden til spilleren gaar videre. Powerupene skal alt vaere delt ut. */
	void ShowChest(const TArray<FMenyKort>& Cards, const FString& Boss);
	/** Fra venstre, med det beste i midten. */
	const TArray<FMenyKort>& GetChest() const { return Chest; }
	const FString& GetChestBoss() const { return ChestBoss; }
	/** Oeker for hver kiste. */
	int32 GetChestNumber() const { return ChestNumber; }
	/** Foerste trykk viser alt med en gang, det neste lukker. */
	void SkipOrCloseChest();
	/** Oeker hver gang tilbudet er nytt. */
	int32 GetOfferNumber() const { return OfferNumber; }
	/** Kortet med denne plassen i tilbudet er valgt. */
	FOnMenyKortValgt OnCardPicked;
	void PickCard(int32 Index);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	AHordeGameMode* GetGameMode() const;
	void Handle(EMenyhandling Action);
	/** Nullstiller tiden og flytter tastaturet naar skjermen er byttet. */
	void SyncSide();
	/** Viser eller skjuler horden, og stopper den mens menyen er oppe. */
	void SetRunActive(bool bActive);
	void ApplyInput();
	/** Hvor kameraet skal staa paa skjermen som vises. */
	FVector GetWantedShot();
	/** Utsnittet siden som vises, har bedt om. */
	bool ReadView(FMenyUtsnitt& Out);
	void TickCamera(float DeltaSeconds);
	/** Vaapenet alene paa Weapon, og ellers figurer som ikke kan spilles ennaa. */
	void TickPodium(float DeltaSeconds);
	void BuildPodium(const FString& WeaponModel);
	void ClearPodium();
	/** Ruten bak vaapenet paa Weapon-fanen. */
	void BuildPlate();
	/** Figuren paa forsiden, eller INDEX_NONE naar den valgte skal staa der. Byttet mellom tittelen og hovedmenyen skjer mens skjermen er svart. */
	int32 GetCoverNow() const;
	void TickPhotos(float DeltaSeconds);
	bool IsLocked() const;
	void TickCards(float DeltaSeconds);
	/** Et trykk skal alltid virke med en gang, ogsaa midt i et oeyeblikk. */
	void StopCardMoment();
	/** Lar henne falle, og bytter saa til figuren i stort format bak et oeyeblikk med svart. */
	void TickResult();
	void OpenSettings();
	void CloseSettings();
	/** Tar i bruk alt som ikke er skjerm og grafikk. */
	void UseSettings();

	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Podium;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Plate;
	UPROPERTY() TObjectPtr<UIldriFigure> Preview;
	UPROPERTY() TObjectPtr<UTexture2D> PreviewImage;
	FSlateBrush PreviewBrush;
	bool bPreviewLoaded = false;

	TSharedPtr<SMenyRot> Widget;
	/** Slik Unreal hadde det, settes tilbake naar menyen er borte. */
	TSharedPtr<FNavigationConfig> OldNavigation;
	FMenyFlyt Flow;
	FInngang Entrance;
	EMenyside LastSide = EMenyside::Title;
	int32 LastDepth = 0;
	bool bReady = false;
	bool bPointerLoaded = false;
	float SideTime = 0.f;
	float OpenTime = 0.f;
	float Clock = 0.f;
	/** Teller ned mens skjermen gaar til svart og tilbake. Byttet skjer midtveis. */
	float CurtainTime = 0.f;
	bool bLeavePending = false;
	/** Paa vei mellom tittelen og hovedmenyen, der figuren byttes. */
	bool bCoverSwap = false;
	bool bResultReady = false;
	/** Figuren staar paa den tomme enga bak resultatet, og kameraet er vaart. */
	bool bResultStaged = false;
	TSharedPtr<FRundeResultat> Result;
	int32 ShownFigure = 0;
	int32 ShownTalent = 0;
	/** Bare til bilder. Ellers eier UHordeProgress begge. */
	FTalentBook SampleTalents;
	int32 SampleEmbers = 0;
	bool bTalentSample = false;
	FMenyInnstillinger Settings;
	/** Slik det var sist det ble tatt i bruk. */
	FMenyInnstillinger InUse;
	TArray<FIntPoint> Resolutions;
	bool bUnsaved = false;
	TArray<FMenyKort> Offer;
	FMenyKortvalg CardChoices;
	int32 OfferNumber = 0;
	FKortOeyeblikk Maxed;
	FMenyKort MaxedCard;
	FKortOeyeblikk Reveal;
	int32 RevealCard = 0;
	bool bFlipping = false;
	int32 FusionHiddenRound = INDEX_NONE;
	TArray<FMenyKort> Chest;
	FString ChestBoss;
	int32 ChestNumber = 0;
	int32 PodiumFigure = INDEX_NONE;
	/** None naar det er figuren som staar der. */
	FName PodiumWeapon;

	/** Kamerainnstilling som glir mot maalet for skjermen. X = avstand, Y = sideforskyvning (-1..1), Z = hoeyde. */
	FVector Shot = FVector::ZeroVector;

	int32 PhotoStep = 0;
	float PhotoTime = 0.f;
	bool bPhotoTaken = false;
};
