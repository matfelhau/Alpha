#pragma once

#include "Figurside.h"
#include "Rutenett.h"

/** Et vaapen paa stativet. */
struct FStativvaapen
{
	FName Id;
	FString Name;
	/** Hva slags vaapen, f.eks. Sword. */
	FString Kind;
	/** Det vaapenet gjoer. */
	FString Passive;
	int32 Stars = 3;
	/** Navnet paa figuren det er signaturvaapenet til. Tomt for vanlige vaapen. */
	FString Owner;
	/** Plassen til den foerste figuren som kan bruke typen, saa vaapen til samme figur staar sammen. */
	int32 Order = 0;
	bool bOwned = true;
	/** Figuren siden er aapnet for, kan ta det i bruk. */
	bool bUsable = false;
	bool bEquipped = false;
};

/** Weapon Rack: alle vaapnene side om side, ordnet etter figuren. */
class HORDESPILL_API FVaapenside : public FFigurside
{
public:
	/** InFigure er figuren som tar vaapenet i bruk. InEquip er false naar det ikke gikk. InInspect viser et vaapen paa naert hold, og uten den er knappen borte. */
	FVaapenside(const FString& InFigure, const TArray<FStativvaapen>& InWeapons, TFunction<bool(FName)> InEquip, TFunction<void(const FStativvaapen&)> InInspect = nullptr);

	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;
	virtual void Scroll(float Steps) override;

	/** Signaturvaapenet foerst innenfor samme figur. */
	static void Sort(TArray<FStativvaapen>& Weapons);
	enum EAction { Card, Equip, Inspect };
	const TArray<FStativvaapen>& GetWeapons() const { return Weapons; }
	/** Markerer et vaapen, saa man kommer tilbake til det man saa paa. */
	void MarkWeapon(FName Weapon);
	int32 GetFirst() const { return First; }
	const FStativvaapen* GetMarked() const { return Weapons.IsValidIndex(Grid.Marked) ? &Weapons[Grid.Marked] : nullptr; }

private:
	bool CanEquip() const;
	bool CanInspect() const;
	void EquipMarked();
	float GetStep() const;
	/** Med mange vaapen vises noen om gangen, og det markerte er alltid med. */
	int32 GetNumShown() const;
	void ShowMarked();
	bool IsShown(int32 Index) const { return Index >= First && Index < First + GetNumShown(); }
	float GetX(int32 Index) const;

	FString Figure;
	TArray<FStativvaapen> Weapons;
	TFunction<bool(FName)> OnEquip;
	TFunction<void(const FStativvaapen&)> OnInspect;
	FRutenett Grid;
	int32 First = 0;
};
