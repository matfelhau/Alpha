#pragma once

#include "CoreMinimal.h"
#include "FirstSteps.h"
#include "../Meny/RundeTegning.h"

struct FSlateBrush;

/** Tegningene til Home. Bilder kan vaere null, og da tegnes flaten uten. */
namespace HomeDrawing
{
	/** Prikken som viser at noe er nytt, med en kort tekst. Uten tekst tegnes bare prikken. */
	void DrawNews(const RundeTegning::FPen& Pen, const FVector2f& Center, const FString& Line);

	inline constexpr float VersionWidth = 1100.f;
	inline constexpr float VersionHeight = 840.f;
	struct FVersionCard
	{
		FString Version;
		FString Title;
		TArray<FString> Points;
	};
	void DrawVersion(const RundeTegning::FPen& Pen, const FVersionCard& Card, const FSlateBrush* Picture);

	inline constexpr float StepWidth = 440.f;
	inline constexpr float StepHeight = 300.f;
	/** Hintet med tasten eller tegnet det gjelder. AbilityKey er tasten til den foerste evnen. */
	void DrawStep(const RundeTegning::FPen& Pen, const FFirstSteps& Steps, const FString& AbilityKey);

	struct FLoading
	{
		FString Name;
		/** Sound, Bloom eller Fire. */
		FString Element;
		FLinearColor Tint;
		/** To linjer, delt med linjeskift. */
		FString Tip;
		float Progress = 0.f;
	};
	/** Hele skjermen. Portrettet er kvadratisk og ligger til hoeyre. */
	void DrawLoading(const RundeTegning::FPen& Pen, const FLoading& View, const FSlateBrush* Portrait);

	inline constexpr float ProfileWidth = 1660.f;
	inline constexpr float ProfileHeight = 640.f;
	struct FTitleMark
	{
		FName Icon;
		bool bUnlocked = false;
		bool bChosen = false;
	};
	struct FProfile
	{
		FString Name;
		FString Title;
		/** Navnet paa favorittfiguren. Tom naar ingen er spilt. */
		FString Favorite;
		FString BestTime;
		FString Runs;
		FString Bosses;
		TArray<FTitleMark> Titles;
	};
	void DrawProfile(const RundeTegning::FPen& Pen, const FProfile& View, const FSlateBrush* Portrait);
	/** Tittelen under musa, eller INDEX_NONE. */
	int32 FindTitle(const FVector2f& Place, int32 NumTitles);
}
