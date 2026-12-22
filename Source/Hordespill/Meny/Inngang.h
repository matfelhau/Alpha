#pragma once

#include "CoreMinimal.h"

/** Tidene for inngangen til runden, i ekte sekunder. Tallene er forslag. */
namespace InngangRegler
{
	/** Figuren staar foran kameraet, med navn og element over skjermen. */
	inline constexpr float Show = 1.8f;
	/** Kameraet reiser opp til spillkameraet. */
	inline constexpr float Travel = 1.7f;
	/** Klippet til figuren begynner paa nytt, saa hun ikke er midt i det. */
	inline constexpr float PoseAt = 0.1f;
	/** Trykket som startet runden, skal ikke ogsaa hoppe over. */
	inline constexpr float NoSkip = 0.25f;
	/** Ikke lengre enn NoSkip, saa navnet alltid toner ut fra helt synlig. */
	inline constexpr float FadeIn = 0.25f;
	inline constexpr float FadeOut = 0.3f;
}

/** Foerst vises figuren, og saa reiser kameraet inn i runden. Et trykk hopper rett til reisen. Ren C++. */
class FInngang
{
public:
	void Start() { Time = 0.f; bTravelling = false; }
	/** true i det oeyeblikket reisen begynner. */
	bool Tick(float RealSeconds);
	void Skip();

	bool IsShowing() const { return Time < InngangRegler::Show; }
	bool IsPosing() const { return IsShowing() && Time >= InngangRegler::PoseAt; }
	bool IsDone() const { return Time >= InngangRegler::Show + InngangRegler::Travel; }
	/** 0..1 for alt sammen. */
	float GetProgress() const { return FMath::Clamp(Time / (InngangRegler::Show + InngangRegler::Travel), 0.f, 1.f); }
	/** 0..1 for reisen. 0 mens figuren vises. */
	float GetTravel() const { return FMath::Clamp((Time - InngangRegler::Show) / InngangRegler::Travel, 0.f, 1.f); }
	/** Hvor langt visningen er kommet, 0..1. */
	float GetShowPart() const { return FMath::Clamp(Time / InngangRegler::Show, 0.f, 1.f); }
	/** Hvor synlig navnet er, 0..1. Toner ut mens reisen begynner. */
	float GetShown() const;

private:
	float Time = 0.f;
	bool bTravelling = false;
};
