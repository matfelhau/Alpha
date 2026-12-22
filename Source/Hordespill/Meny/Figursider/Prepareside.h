#pragma once

#include "Figurside.h"
#include "Hjelpevalg.h"

struct FPrepareEvne
{
	FName Id;
	FString Name;
};

struct FPrepareElement
{
	FString Name;
	FLinearColor Tint = FLinearColor::White;
};

struct FPrepareBoon
{
	/** Kortet runden begynner med. Tomt for ingen. */
	FName Card;
	FString Name;
	FString Effect;
	int32 Owned = 0;
};

struct FPrepareBoss
{
	/** Tegnet i RundeTegning. */
	FName Icon;
	FString Name;
	float Time = 0.f;
};

struct FPrepareHjelper
{
	/** Uten navn naar plassen er tom. */
	FSidefigur Figure;
	/** Evnen hun hjelper med. */
	FString Ability;
	/** Staar i verden bak siden. Ellers tegnes ansiktet. */
	bool bInWorld = false;
	bool IsEmpty() const { return Figure.Id.IsNone(); }
};

/** Alt Prepare viser. Tomme lister gir ingen rute, saa det som ikke finnes i spillet ennaa, vises ikke. */
struct FPrepareVisning
{
	FSidefigur Leader;
	TArray<FPrepareEvne> Abilities;
	TArray<FPrepareElement> Elements;
	int32 Element = 0;
	/** Det finnes noen som kan hjelpe. */
	bool bHelpers = false;
	FPrepareHjelper Helpers[FHjelpevalg::NumSlots];
	TArray<FPrepareBoon> Boons;
	int32 Boon = 0;
	TArray<FPrepareBoss> Bosses;
	/** Sekunder. 0 = ingen rekord. */
	float Best = 0.f;
};

/** Det Prepare kan be spillet om. Siden leses paa nytt etter hvert svar. */
class IPreparespill
{
public:
	virtual ~IPreparespill() = default;
	virtual FPrepareVisning Read() const = 0;
	/** Neste eller forrige figur som kan spilles. */
	virtual void MoveLeader(int32 Step) = 0;
	virtual void SetElement(int32 Index) = 0;
	virtual void CycleHelper(int32 Slot) = 0;
	virtual void RemoveHelper(int32 Slot) = 0;
	virtual void SetBoon(int32 Index) = 0;
	virtual void Start() = 0;
};

/** Prepare: hvem man spiller, hvem som hjelper, element og boon, og bossene som kommer, foer runden starter. */
class HORDESPILL_API FPrepareside : public FFigurside
{
public:
	explicit FPrepareside(const TSharedRef<IPreparespill>& InGame) : Game(InGame), View(InGame->Read()) {}

	virtual void DrawBehind(const RundeTegning::FPen& Pen) const override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;

	enum EAction { Previous, Next, Element, Boon, Start, Swap, Remove };
	/** Plassen paa tidslinjen, 0..1. Rekorden og alle bossene faar plass. */
	static float GetShare(const FPrepareVisning& View, float Time);

private:
	void DrawRun(const RundeTegning::FPen& Pen) const;
	void DrawHelper(const RundeTegning::FPen& Pen, int32 Slot) const;
	void DrawStrip(const RundeTegning::FPen& Pen) const;
	FVector2f GetElementPlace(int32 Index) const;
	float GetElementRadius() const;

	TSharedRef<IPreparespill> Game;
	FPrepareVisning View;
};
