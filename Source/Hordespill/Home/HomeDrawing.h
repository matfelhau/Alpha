#pragma once

#include "CoreMinimal.h"
#include "FirstSteps.h"
#include "MenuScene.h"
#include "../Meny/RundeTegning.h"

struct FSlateBrush;

/** Tegningene til Home. Bilder kan vaere null, og da tegnes flaten uten. */
namespace HomeDrawing
{
	/** Prikken som viser at noe er nytt, med en kort tekst. Uten tekst tegnes bare prikken. */
	void DrawNews(const RundeTegning::FPen& Pen, const FVector2f& Center, const FString& Line);

	inline constexpr float VersionWidth = 1100.f;
	/** Uten bilde er kortet lavere. */
	float GetVersionHeight(bool bPicture, int32 NumPoints);
	struct FVersionCard
	{
		FString Version;
		FString Title;
		TArray<FString> Points;
	};
	void DrawVersion(const RundeTegning::FPen& Pen, const FVersionCard& Card, const FSlateBrush* Picture);

	/** De tre scenene paa rad. Chosen er den som er i bruk. */
	inline constexpr float SceneWidth = 900.f;
	inline constexpr float SceneHeight = 170.f;
	void DrawScenes(const RundeTegning::FPen& Pen, EMenuScene Chosen);
	/** Scenen under musa, eller INDEX_NONE. */
	int32 FindScene(const FVector2f& Place);

	inline constexpr float StepWidth = 440.f;
	inline constexpr float StepHeight = 300.f;
	/** Tastene spilleren bruker, slik de er valgt i Settings. */
	struct FStepKeys
	{
		FString Up = TEXT("W");
		FString Left = TEXT("A");
		FString Down = TEXT("S");
		FString Right = TEXT("D");
		/** Den foerste evnen figuren har. */
		FString Ability = TEXT("Q");
	};
	/** Hintet med tasten eller tegnet det gjelder. */
	void DrawStep(const RundeTegning::FPen& Pen, const FFirstSteps& Steps, const FStepKeys& Keys);

	struct FLoading
	{
		FString Name;
		/** Sound, Bloom eller Fire. Tom naar det ikke er bestemt. */
		FString Element;
		FLinearColor Tint;
		/** To linjer, delt med linjeskift. */
		FString Tip;
		float Progress = 0.f;
		/** Figuren staar selv foran kameraet med navn og element. Da vises bare tipset og linjen nederst. */
		bool bFigureShown = false;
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
		/** Navnet skrives naa. */
		bool bTyping = false;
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
