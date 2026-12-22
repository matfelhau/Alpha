#pragma once

#include "CoreMinimal.h"
#include "../Meny/RundeTegning.h"
#include "StoryView.h"

struct FSlateBrush;

/** Sidene for Story og Endless. Bildene kan vaere null, og da tegnes flaten uten. */
namespace StoryDrawing
{
	struct FPlayView
	{
		FStoryChapterView Chapter;
		float Best = 0.f;
		bool bEndlessOpen = false;
		/** Beste runde i Boss Rush, eller 0. */
		float RushBest = 0.f;
		bool bRushOpen = false;
		/** 0 er Story, 1 er Endless, 2 er Boss Rush og 3 er Training Ground. */
		int32 Marked = 0;
	};
	struct FPlayPictures
	{
		const FSlateBrush* Story = nullptr;
		const FSlateBrush* Endless = nullptr;
		const FSlateBrush* Rush = nullptr;
		const FSlateBrush* Training = nullptr;
	};
	inline constexpr float PlayWidth = 1660.f;
	inline constexpr float PlayHeight = 720.f;
	inline constexpr float StoryWidth = 840.f;
	void DrawPlay(const RundeTegning::FPen& Pen, const FPlayView& View, const FPlayPictures& Pictures);
	/** 0 til 3, eller INDEX_NONE. */
	int32 FindPlay(const FVector2f& Place);
	/** Story staar til venstre, og de andre under hverandre til hoeyre. */
	int32 MovePlay(int32 From, int32 Across, int32 Down);

	/** Hele skjermen, med Start under rundene. */
	void DrawChapter(const RundeTegning::FPen& Pen, const FStoryChapterView& View, int32 Marked, const FSlateBrush* Picture, const FSlateBrush* Portrait);
	/** Det FindChapter gir for Start. */
	inline constexpr int32 StartPart = 100;
	/** Runden, StartPart eller INDEX_NONE. */
	int32 FindChapter(const FVector2f& Place, int32 NumRounds);

	void DrawEndless(const RundeTegning::FPen& Pen, const FEndlessView& View, const FSlateBrush* Picture, const FSlateBrush& Starlight);
	/** Der panelet med reglene for en vanskeligere runde faar plass, naar FEndlessView::bRules er satt. */
	inline constexpr float RulesTop = 562.f;
	inline constexpr float RulesWidth = 800.f;
	inline constexpr float RulesRight = 110.f;
	inline constexpr float RulesRowHeight = 48.f;
	bool IsOverEndlessStart(float Width, const FVector2f& Place);

	/** Aapningen av kapitlet. Time er sekunder siden den kom. */
	inline constexpr float TitleSeconds = 4.f;
	void DrawTitle(const RundeTegning::FPen& Pen, const FStoryChapterView& View, const FSlateBrush* Picture, float Time);

	/** Marked er 0 for Continue og 1 for Home. */
	void DrawDone(const RundeTegning::FPen& Pen, const FStoryDoneView& View, int32 Marked, const FSlateBrush* Picture, const FSlateBrush* Portrait, const FSlateBrush& Starlight, float Time);
	/** Continue og Home, paa samme sted ogsaa i Boss Rush. */
	void DrawDoneButtons(const RundeTegning::FPen& Pen, int32 Marked);
	/** 0, 1 eller INDEX_NONE. */
	int32 FindDone(const FVector2f& Place);

	inline constexpr float GoalTop = 230.f;
	inline constexpr float GoalWidth = 560.f;
	inline constexpr float GoalHeight = 250.f;
	/** Maalet for runden ved venstre kant, med overkanten i Top. */
	void DrawRunGoal(const RundeTegning::FPen& Pen, const FRunGoalView& View, float Top);
	/** Skiltet under ringen spilleren skal staa i. Center er under ringen. */
	void DrawStayHere(const RundeTegning::FPen& Pen, const FVector2f& Center);
}
