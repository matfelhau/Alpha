#pragma once

#include "Figurside.h"
#include "FigurVending.h"
#include "Vaapendetaljer.h"
#include "Vaapenside.h"

/**
 * Inspect Weapon: ett vaapen paa naert hold. Dra for aa snu det, rull for aa zoome, og velg et punkt for aa se det naert.
 * Siden eier vinkelen og avstanden. UVaapenScene viser modellen med dem, og sier hvor kameraet er, saa punktene treffer.
 * Uten modell tegnes bildet av vaapenet paa samme sted.
 */
class HORDESPILL_API FVaapensyn : public FFigurside
{
public:
	/** Halve lengden paa vaapenet i verden. */
	static constexpr double HalfLength = 95.0;
	static constexpr double FarAway = 470.0;
	static constexpr double NearBy = 150.0;
	/** Vaapenet lener seg mot hoeyre, saa det fyller et bredt bilde. */
	static constexpr double Lean = 58.0;

	explicit FVaapensyn(const FStativvaapen& InWeapon);

	virtual void Tick(float DeltaSeconds) override;
	virtual void DrawBehind(const RundeTegning::FPen& Pen) const override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;
	virtual void Drag(const FVector2f& Delta) override;
	virtual void Scroll(float Steps) override;
	virtual void DoublePress() override;

	/**
	 * Kalles hver rute naar modellen staar i verden. InShape er bredden paa vaapenet delt paa lengden, InCamera er kameraet fra midten av scenen,
	 * der X er minus avstanden, og InWindow er bredden paa vinduet i sidens maal.
	 */
	void SetScene(float InShape, const FVector& InCamera, float InWindow);
	const FStativvaapen& GetWeapon() const { return Weapon; }
	/** Grader rundt sin egen lengde. */
	double GetYaw() const { return Turning.GetYaw(); }
	/** Hvor langt unna kameraet skal staa. */
	double GetDistance() const { return Distance; }
	/** Punktet paa vaapenet som staar midt i bildet, flyttes hit fra midten av scenen. */
	FVector GetOffset() const { return GetSpot(Look) * -1.0; }
	/** Et punkt paa vaapenet i cm fra midten av det, snudd som naa. */
	FVector GetSpot(const FVector2f& Place) const;
	/** Et punkt paa vaapenet i sidens maal. */
	FVector2f GetPoint(const FVector2f& Place) const;
	int32 GetMarked() const { return Marked; }
	const TArray<FVaapendetalj>& GetDetails() const { return Details; }

private:
	enum EAction { Point };
	/** INDEX_NONE viser hele vaapenet. */
	void Mark(int32 Index);
	FVector2f GetLabel(int32 Index) const;

	FStativvaapen Weapon;
	TArray<FVaapendetalj> Details;
	FFigurVending Turning;
	FVector Camera = FVector(-FarAway, 0.0, 0.0);
	FVector2f Look = FVector2f(0.f, 0.f);
	double Distance = FarAway;
	double WantedDistance = FarAway;
	float Shape = 0.4f;
	float Window = 1920.f;
	int32 Marked = INDEX_NONE;
	bool bModel = false;
};
