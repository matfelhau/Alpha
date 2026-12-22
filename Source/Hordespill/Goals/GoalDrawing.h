#pragma once

#include "CoreMinimal.h"
#include "../Meny/RundeTegning.h"

struct FSlateBrush;
class FGoalQuest;
class FRunQuests;
struct FSecretFacts;

/** Tegningene som listen over maal, hovedmenyen og maalet under runden deler. */
namespace GoalDrawing
{
	/** Clock, Flag, Star, Flower, Lock, Thread og Pin. Andre navn gaar videre til RundeTegning::DrawIcon. Radius er halve hoeyden. */
	void DrawSign(const RundeTegning::FPen& Pen, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness);
	/** Tegnet i en ruter. Et ferdig maal er fylt med gull. */
	void DrawBadge(const RundeTegning::FPen& Pen, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint, bool bFilled);
	/** Moerk bunn med gyllen ramme. Glow 0..1 er hvor markert den er. Bruker tre lag. */
	void DrawPanel(const RundeTegning::FPen& Pen, const FVector2f& Size, float Glow);
	/** Progress er 0..1. */
	void DrawProgress(const RundeTegning::FPen& Pen, const FVector2f& Offset, const FVector2f& Size, float Progress, const FLinearColor& Tint);
	/** Skriften, gjort mindre hvis linja er bredere enn Width. */
	FSlateFontInfo Fit(const FString& Line, FSlateFontInfo Font, float Width);

	/** Bildet av Starlight. Eieren maa beholde det saa lenge det tegnes. */
	TSharedRef<FSlateBrush> MakeStarlight();
	/** Bildet og «+100». X er venstre kant. */
	void DrawReward(const RundeTegning::FPen& Pen, const FSlateBrush& Starlight, int32 Amount, float X, float Y, float Size, float Strong);

	/** Hoeyden og bredden til DrawQuest. */
	inline constexpr float QuestWidth = 560.f;
	inline constexpr float QuestHeight = 150.f;
	/** Det festede maalet som en quest ved venstre kant, med overkanten i Top. Tegner ingenting uten et maal. Bruker seks lag. Sender er navnet paa figuren som ba om det, eller tom. */
	void DrawQuest(const RundeTegning::FPen& Pen, const FGoalQuest& Quest, const FSlateBrush& Starlight, float Top, const FString& Sender = FString());
	inline constexpr float RunQuestsHeight = 300.f;
	/** De tre oppdragene i runden, like bredt som DrawQuest. Bruker seks lag. */
	void DrawRunQuests(const RundeTegning::FPen& Pen, const FRunQuests& Quests, const FSlateBrush& Starlight, float Top);

	inline constexpr float SecretsWidth = 1640.f;
	inline constexpr float SecretsHeight = 720.f;
	/** Alle de hemmelige maalene, to i bredden. De som ikke er funnet, viser bare hintet. */
	void DrawSecrets(const RundeTegning::FPen& Pen, const FSecretFacts& Facts);
}
