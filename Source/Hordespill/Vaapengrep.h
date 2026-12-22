#pragma once

#include "CoreMinimal.h"
#include "HordeRoster.h"

/**
 * Hvordan et vaapen holdes. Felles akser for alle hender og vaapen:
 * +X ut av haanden, bort fra underarmen. +Z langs skaftet, ut paa tommelsiden. -Y er haandflaten paa hoeyre haand.
 * Retningene under er i figurens rom: +Y framover, -X er hennes hoeyre side, +Z opp.
 */
namespace Vaapengrep
{
	struct FStance
	{
		FVector UpperArm;
		FVector LowerArm;
		/** Hvor +Z og +X paa vaapenet peker. */
		FVector Up;
		FVector Out;
	};

	/** I angrepet foerer animasjonen armen, saa der brukes bare Up og Out. */
	struct FHold
	{
		FStance Idle;
		FStance Run;
		FStance Attack;
	};

	inline const FHold& Get(EHordeHold Hold)
	{
		static const FHold OneHand{
			{ FVector(-0.35, 0.10, -0.93), FVector(-0.35, 0.80, -0.45), FVector(-0.30, 0.55, 0.78), FVector(-0.35, 0.80, -0.45) },
			{ FVector(-0.40, -0.20, -0.90), FVector(-0.40, 0.85, -0.20), FVector(-0.30, 0.40, 0.87), FVector(-0.40, 0.85, -0.20) },
			{ FVector::ZeroVector, FVector::ZeroVector, FVector(0.0, 0.80, 0.60), FVector(0.0, 0.60, -0.80) } };
		// Skaftet staar ved siden av henne, bladet ut fra kroppen.
		static const FHold Pole{
			{ FVector(-0.55, 0.15, -0.82), FVector(-0.70, 0.68, 0.10), FVector(-0.06, 0.0, 1.0), FVector(-0.85, 0.50, 0.0) },
			{ FVector(-0.55, -0.10, -0.82), FVector(-0.75, 0.62, 0.05), FVector(-0.25, 0.35, 0.90), FVector(-0.90, 0.40, 0.0) },
			{ FVector::ZeroVector, FVector::ZeroVector, FVector(-0.45, 0.75, 0.45), FVector(0.70, 0.60, -0.35) } };
		// Om halsen, med kroppen paa gitaren ned og litt ut fra skjoertet.
		static const FHold Guitar{
			{ FVector(-0.55, 0.10, -0.82), FVector(-0.75, 0.60, 0.25), FVector(0.22, 0.0, 0.97), FVector(-0.90, 0.40, 0.0) },
			{ FVector(-0.60, -0.10, -0.78), FVector(-0.80, 0.55, 0.20), FVector(0.45, 0.35, 0.82), FVector(-0.90, 0.40, 0.0) },
			{ FVector::ZeroVector, FVector::ZeroVector, FVector(0.10, -0.85, 0.50), FVector(-0.40, 0.45, 0.80) } };
		switch (Hold)
		{
		case EHordeHold::Guitar: return Guitar;
		case EHordeHold::Pole:
		case EHordeHold::Staff:
		case EHordeHold::Quill: return Pole;
		default: return OneHand;
		}
	}

	inline FQuat Axes(const FVector& Up, const FVector& Out)
	{
		return FRotationMatrix::MakeFromZX(Up, Out).ToQuat();
	}

	/** De felles aksene for en haand, fra hvilestillingen: armene ut til sidene, haandflaten ned og tommelen fram. */
	inline FQuat HandAxes(const FVector& Wrist, const FVector& Elbow)
	{
		return FRotationMatrix::MakeFromXZ((Wrist - Elbow).GetSafeNormal(), FVector::YAxisVector).ToQuat();
	}
}
