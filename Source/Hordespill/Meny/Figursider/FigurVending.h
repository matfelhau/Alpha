#pragma once

#include "CoreMinimal.h"

/** Snur og zoomer paa figuren. Ren logikk: menyen leser vinkelen og kameraet herfra. */
class HORDESPILL_API FFigurVending
{
public:
	/** Grader per punkt musa flyttes, saa en tur over skjermen er litt over en runde. */
	static constexpr float DegreesPerPoint = 0.25f;
	static constexpr float KeyStep = 45.f;
	static constexpr float ScrollStep = 0.2f;

	/** Rett mot kameraet, med en gang. */
	void Reset() { *this = FFigurVending(); }
	/** Tilbake til start, men mykt og korteste vei. */
	void Release();
	/** Figuren foelger musa: drar man mot hoeyre, kommer hennes hoeyre side fram. */
	void Drag(float Points) { TargetYaw -= Points * DegreesPerPoint; }
	void Turn(int32 Step) { TargetYaw += Step * KeyStep; }
	void Zoom(float Steps) { TargetZoom = FMath::Clamp(TargetZoom + Steps * ScrollStep, 0.f, 1.f); }
	/** Naerbilde, eller tilbake naar man alt er naer. */
	void ToggleCloseUp() { TargetZoom = TargetZoom > 0.5f ? 0.f : 1.f; }
	void Tick(float DeltaSeconds);

	/** Grader i tillegg til den vanlige retningen. Vokser uten grense, saa figuren aldri snurrer tilbake. */
	float GetYaw() const { return Yaw; }
	/** 0 = hele figuren, 1 = ansiktet. */
	float GetZoom() const { return CurrentZoom; }
	/** Avstand, plass paa skjermen og hoeyden kameraet ser paa, slik AMenyActor regner. */
	FVector GetShot() const;

private:
	float TargetYaw = 0.f;
	float Yaw = 0.f;
	float TargetZoom = 0.f;
	float CurrentZoom = 0.f;
};
