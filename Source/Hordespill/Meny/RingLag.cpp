#include "../HordeHUD.h"
#include "../IldriPawn.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "HudLag.h"
#include "Lag/RundeLagLagring.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "RundeVisning.h"

namespace RingLagPriv
{
	using namespace RundeTegning;

	/** Radiene paa bakken i cm, fra den foerste evnen og utover. */
	constexpr float Radii[] = { 83.f, 112.f, 141.f };
	constexpr int32 MaxRings = UE_ARRAY_COUNT(Radii);
	constexpr int32 Steps = 48;
	/** Halve aapningen bak figuren, saa ringen ikke gaar over henne. */
	constexpr float Opening = 26.f;

	/** En ring paa bakken for hver evne. Den er full naar evnen er klar. */
	class FRingLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			bSeen = false;
			if (!URundeLagLagring::Get().IsOn(ERundedel::Rings)) { return; }
			const APlayerController* Controller = Source.Hud.GetOwningPlayerController();
			const APlayerCameraManager* Camera = Controller ? Controller->PlayerCameraManager.Get() : nullptr;
			const FRotator Facing(0.0, Camera ? Camera->GetCameraRotation().Yaw : 0.0, 0.0);
			const FVector Ahead = Facing.RotateVector(FVector::ForwardVector);
			const FVector Right = Facing.RotateVector(FVector::RightVector);
			FVector Feet = Source.Ildri.GetActorLocation();
			// Bakken ligger paa null. Litt over, saa ringen ligger rundt foettene.
			Feet.Z = 2.0;
			for (int32 Ring = 0; Ring < MaxRings; ++Ring)
			{
				const float Gap = FMath::Asin(Opening / Radii[Ring]);
				for (int32 Step = 0; Step <= Steps; ++Step)
				{
					const float Angle = FMath::Lerp(Gap, UE_TWO_PI - Gap, static_cast<float>(Step) / Steps);
					const FVector Place = Feet + (Ahead * FMath::Cos(Angle) + Right * FMath::Sin(Angle)) * Radii[Ring];
					if (!Source.GetPlace(Place, Points[Ring][Step])) { return; }
				}
			}
			bSeen = true;
		}

		virtual bool ShowSample(const UObject*) override
		{
			// Rundt foettene paa figuren i bildet, i samme maal som i spillet.
			bSeen = bSample = true;
			for (int32 Ring = 0; Ring < MaxRings; ++Ring)
			{
				const float Gap = FMath::Asin(Opening / Radii[Ring]);
				for (int32 Step = 0; Step <= Steps; ++Step)
				{
					const float Angle = FMath::Lerp(Gap, UE_TWO_PI - Gap, static_cast<float>(Step) / Steps);
					Points[Ring][Step] = FVector2f(0.499f + 0.0005f * Radii[Ring] * FMath::Sin(Angle), 0.535f - 0.00063f * Radii[Ring] * FMath::Cos(Angle));
				}
			}
			return true;
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (!bSeen || (bSample && !URundeLagLagring::Get().IsOn(ERundedel::Rings))) { return; }
			const FLinearColor Tints[MaxRings] = { MenyFigurer::GetTint(View.Element), MenyStil::Gold(), MenyStil::Cream() };
			for (int32 Ring = 0; Ring < FMath::Min(MaxRings, View.Abilities.Num()); ++Ring)
			{
				const FRundeEvne& Ability = View.Abilities[Ring];
				Stroke(Pen, GetArc(Pen, View.Zoom, Ring, 1.f), MenyStil::Ink(0.5f * Pen.Fade), 8.f);
				const TArray<FVector2f> Filled = GetArc(Pen, View.Zoom, Ring, Ability.GetProgress());
				if (Filled.Num() > 1) { Stroke(Pen, Filled, Tints[Ring].CopyWithNewOpacity((Ability.IsReady() ? 1.f : 0.8f) * Pen.Fade), 4.5f); }
			}
		}

	private:
		/** Med klokka fra aapningen bak figuren. */
		TArray<FVector2f> GetArc(const FPen& Pen, float Zoom, int32 Ring, float Fraction) const
		{
			const float End = Steps * FMath::Clamp(Fraction, 0.f, 1.f);
			const int32 Whole = FMath::FloorToInt32(End);
			const FVector2f Size(Pen.W, Pen.H);
			const FVector2f Middle(0.5f, 0.5f);
			auto At = [&](const FVector2f& Point) { return (Middle + (Point - Middle) * Zoom) * Size; };
			TArray<FVector2f> Arc;
			Arc.Reserve(Whole + 2);
			for (int32 Step = 0; Step <= Whole; ++Step) { Arc.Add(At(Points[Ring][Step])); }
			if (Whole < Steps && End > Whole) { Arc.Add(At(FMath::Lerp(Points[Ring][Whole], Points[Ring][Whole + 1], End - Whole))); }
			return Arc;
		}

		FVector2f Points[MaxRings][Steps + 1];
		bool bSeen = false;
		bool bSample = false;
	};

	const TMeldt<FRundeLag> Rings(FRundeLag{ .Id = TEXT("ability-rings"), .Order = 10, .bUnder = true, .bQuiet = true, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FRingLag>(); } });
}
