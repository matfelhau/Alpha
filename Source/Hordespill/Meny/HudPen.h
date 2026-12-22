#pragma once

#include "CoreMinimal.h"
#include "HudPlass.h"
#include "Layout/Geometry.h"
#include "RundeTegning.h"

/** Pennen til en del av skjermen, flyttet dit spilleren vil ha den. Tegningen bruker de vanlige maalene. */
struct FHudPen
{
	FHudPen(const RundeTegning::FPen& Page, const FHudPlass& Places, EHudDel Part)
		: Geometry(Part == EHudDel::Count ? Page.Geometry : Page.Geometry.MakeChild(FVector2f(Page.W, Page.H), FSlateLayoutTransform(Places.GetScale(Part), Places.GetShift(Part, FVector2f(Page.W, Page.H)))))
		, Pen{ Page.Out, Page.Layer, Geometry, Page.W, Page.H, Page.Fade * (Part == EHudDel::Count ? 1.f : Places.Get(Part).Opacity / 100.f) }
	{
	}
	FHudPen(const FHudPen&) = delete;
	FHudPen& operator=(const FHudPen&) = delete;

	/** Foerst, for Pen peker paa den. */
	FGeometry Geometry;
	RundeTegning::FPen Pen;
};
