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
	/** InFigure er figuren som tar vaapenet i bruk. InEquip er false naar det ikke gikk. */
	FVaapenside(const FString& InFigure, const TArray<FStativvaapen>& InWeapons, TFunction<bool(FName)> InEquip);

	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;
	virtual void Scroll(float Steps) override;

	/** Signaturvaapenet foerst innenfor samme figur. */
	static void Sort(TArray<FStativvaapen>& Weapons);
	const TArray<FStativvaapen>& GetWeapons() const { return Weapons; }
	int32 GetFirst() const { return First; }
	const FStativvaapen* GetMarked() const { return Weapons.IsValidIndex(Grid.Marked) ? &Weapons[Grid.Marked] : nullptr; }

private:
	enum EAction { Card, Equip };
	bool CanEquip() const;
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
	FRutenett Grid;
	int32 First = 0;
};
