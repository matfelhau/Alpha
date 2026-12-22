#pragma once

#include "Figurside.h"
#include "FigurVending.h"

/** Turn Around og Poses paa samme side: figuren staar paa en plate som kan dreies, og posituren velges ved siden av. */
class HORDESPILL_API FPositurside : public FFigurside
{
public:
	/** InChoose er false naar posituren er laast. InChosen er INDEX_NONE naar figuren ikke har egne positurer. */
	FPositurside(const FSidefigur& InFigure, int32 InRuns, int32 InChosen, TFunction<bool(int32)> InChoose);

	virtual void Tick(float DeltaSeconds) override;
	virtual void DrawBehind(const RundeTegning::FPen& Pen) const override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;
	virtual void Drag(const FVector2f& Delta) override { bTurned = true; Turning.Drag(Delta.X); }
	virtual void Scroll(float Steps) override { Turning.Zoom(Steps); }
	virtual void DoublePress() override { Turning.ToggleCloseUp(); }

	const FFigurVending& GetTurning() const { return Turning; }
	int32 GetChosen() const { return Chosen; }
	/** Midten av figuren, -1 = venstre kant og 1 = hoeyre. */
	float GetPlace() const;

private:
	enum EAction { Pose, TurnLeft, TurnRight };
	bool HasPoses() const { return Chosen != INDEX_NONE; }

	FSidefigur Figure;
	FFigurVending Turning;
	int32 Runs = 0;
	int32 Chosen = 0;
	int32 Marked = 0;
	bool bTurned = false;
	TFunction<bool(int32)> OnChoose;
};
