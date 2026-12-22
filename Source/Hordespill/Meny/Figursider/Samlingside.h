#pragma once

#include "Figurside.h"
#include "Rutenett.h"

/** Collection: alle figurene paa en side. De man ikke har, er moerke med laas. */
class HORDESPILL_API FSamlingside : public FFigurside
{
public:
	/** InOpen faar plassen til figuren. Kalles bare for figurer man har. */
	FSamlingside(const TArray<FSidefigur>& InFigures, int32 InMarked, TFunction<void(int32)> InOpen);

	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;
	virtual void Scroll(float Steps) override;

	int32 GetOwned() const;
	int32 GetMarked() const { return Grid.Marked; }
	/** Raden oeverst paa siden naar det er flere enn det er plass til. */
	int32 GetFirstRow() const { return FirstRow; }

private:
	static constexpr int32 Columns = 4;
	static constexpr int32 RowsShown = 2;
	int32 GetNumRows() const { return (Figures.Num() + Columns - 1) / Columns; }
	void ShowRow(int32 Row) { FirstRow = FMath::Clamp(Row, 0, FMath::Max(0, GetNumRows() - RowsShown)); }
	FVector2f GetPlace(int32 Index) const;
	bool IsShown(int32 Index) const { return Index / Columns >= FirstRow && Index / Columns < FirstRow + RowsShown; }
	void OpenFigure(int32 Index);

	TArray<FSidefigur> Figures;
	TFunction<void(int32)> OnOpen;
	FRutenett Grid;
	int32 FirstRow = 0;
	/** Naar et trykk paa en laast figur sist rister laasen. */
	float ShakeTime = -10.f;
};
