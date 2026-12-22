#pragma once

#include "CoreMinimal.h"
#include "../HordeRoster.h"
#include "MenyFlyt.h"
#include "MenyInnstillinger.h"
#include "Widgets/SCompoundWidget.h"

class AMenyActor;
class SBox;
class SScrollBox;

/** Alle menyskjermene. Leser tilstanden fra AMenyActor, og sender tastetrykk og klikk tilbake dit. */
class SMenyRot : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenyRot) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);

	/**
	 * Bygger det som er endret siden sist. Kalles fra AMenyActor::Tick, ikke fra Tick her: den kommer etter at Slate har
	 * maalt alt, saa nye deler ville hatt stoerrelse null og blitt tegnet oppaa hverandre i ett bilde.
	 */
	void Refresh();
	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual const FSlateBrush* GetFocusBrush() const override { return nullptr; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
	struct FPage
	{
		EMenyside Side;
		TSharedPtr<SWidget> Widget;
		float Shown = 0.f;
	};

	EMenyside GetSide() const;
	bool IsSelected(int32 Index) const;
	float GetScale() const;
	/** Page toner inn og ut etter hvilken skjerm som er oppe. */
	void AddPage(const TSharedRef<class SOverlay>& Stack, EMenyside Side, const TSharedRef<SWidget>& Content);
	TSharedRef<SWidget> BuildTitle();
	TSharedRef<SWidget> BuildMain();
	TSharedRef<SWidget> BuildCharacters();
	TSharedRef<SWidget> BuildDetails(int32 Index);
	TSharedRef<SWidget> BuildTabs();
	/** Navnet paa en fane, som lyser naar den vises og kan klikkes. */
	TSharedRef<SWidget> BuildTabLabel(const TCHAR* Name, TFunction<bool()> IsShown, TFunction<void(AMenyActor&)> OnPress);
	/** Innholdet i fanen som vises. */
	TSharedRef<SWidget> BuildTab(int32 Index, EMenyfane Tab);
	TSharedRef<SWidget> BuildOverview(int32 Index);
	TSharedRef<SWidget> BuildSelect(int32 Index);
	TSharedRef<SWidget> BuildWeapons(int32 Index);
	TSharedRef<SWidget> BuildTalents(int32 Index);
	TSharedRef<SWidget> BuildAwakening(int32 Index);
	/** Ett tegn per element figuren kan ha. Det valgte lyser. */
	TSharedRef<SWidget> BuildElements(int32 Index);
	/** Innhold som kan klikkes uten at menyen mister tastaturet. */
	TSharedRef<SWidget> Clickable(const TSharedRef<SWidget>& Content, TFunction<void(AMenyActor&)> OnPress);
	TSharedRef<SWidget> BuildEntering();
	TSharedRef<SWidget> BuildPaused();
	TSharedRef<SWidget> BuildResult();
	/** Summary og Your run. */
	TSharedRef<SWidget> BuildResultTabs();
	TSharedRef<SWidget> BuildSettings();
	TSharedRef<SWidget> BuildSetting(EMenyinnstilling Row);
	TSharedRef<SWidget> BuildUpdates();
	TSharedRef<SWidget> BuildVersion(const struct FMenyVersjon& Version, bool bLast);
	/** Versjonsnummeret nede til hoeyre paa tittelen og i hovedmenyen. */
	TSharedRef<SWidget> BuildVersionNumber();
	TSharedRef<SWidget> BuildUpgrade();
	TSharedRef<SWidget> BuildShop();
	TSharedRef<SWidget> BuildShopTabs();
	TSharedRef<SWidget> BuildSupplies();
	TSharedRef<SWidget> BuildSupply(int32 Index);
	TSharedRef<SWidget> BuildMoonglass();
	/** Starlight og Moonglass oppe til hoeyre. */
	TSharedRef<SWidget> BuildBalance(bool bNames);
	/** Et bilde fra Content/Meny/Ikoner. */
	TSharedRef<SWidget> BuildIcon(const TCHAR* File, float Size);
	/** Et tall som foelger lommeboken. */
	TSharedRef<SWidget> BuildAmount(const FSlateFontInfo& Font, TFunction<FString(const AMenyActor&)> Value);
	/** Vises bare naar framgangen ikke kunne lagres. */
	TSharedRef<SWidget> BuildSaveWarning();
	bool IsShopTab(EMenybutikk Tab) const;
	TSharedRef<SWidget> BuildCards();
	TSharedRef<SWidget> BuildChest();
	/** Kortene fra kisten. De kommer ett og ett, og det beste sist. */
	TSharedRef<SWidget> BuildChestCards();
	/** 0..1 for kortet paa denne plassen. */
	float GetChestCardShown(int32 Place, int32 Num) const;
	TSharedRef<SWidget> BuildList(EMenyside Side, float Width);
	/** Ett valg, som markeres og velges med baade taster og mus. */
	TSharedRef<SWidget> BuildChoice(EMenyside Side, int32 Index, float Width);
	TSharedRef<SWidget> BuildHint(const TCHAR* Key, const TCHAR* Meaning);
	/** Tasthjelpen nederst, lik paa skjermene med liste. */
	TSharedRef<SWidget> BuildHints(bool bCanGoBack, bool bTabs = false);

	TWeakObjectPtr<AMenyActor> Owner;
	TArray<FPage> Pages;
	/** Bildene maa leve like lenge som det som tegner dem. */
	TMap<FString, TSharedPtr<struct FSlateBrush>> Icons;
	TSharedPtr<SScrollBox> Updates;
	EMenyside RefreshedSide = EMenyside::Title;
	TSharedPtr<SBox> Cards;
	int32 CardsNumber = INDEX_NONE;
	TSharedPtr<SBox> ChestCards;
	TArray<TSharedPtr<SBox>> ChestCardBoxes;
	TSharedPtr<SBox> ChestButton;
	int32 ChestNumber = 0;
	TSharedPtr<SBox> Details;
	int32 DetailsFigure = INDEX_NONE;
	float DetailsShown = 0.f;
	TSharedPtr<SBox> TabBody;
	EMenyfane BodyTab = EMenyfane::Overview;
	/** Det fanen ble bygget med, saa den bygges paa nytt naar noe er byttet. */
	EHordeElement BodyElement = EHordeElement::Fire;
	FName BodyWeapon;
	float BodyShown = 0.f;
	FVector2f LastSize = FVector2f(1920.f, 1080.f);
};
