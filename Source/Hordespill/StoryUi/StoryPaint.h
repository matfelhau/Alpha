#pragma once

#include "CoreMinimal.h"
#include "../Meny/RundeTegning.h"
#include "Fonts/SlateFontInfo.h"

struct FSlateBrush;

/** Det sidene bak Play tegner likt: bilder, skygger, rammer og knapper. */
namespace StoryPaint
{
	using RundeTegning::FPen;

	FLinearColor Green(float Alpha = 1.f);
	bool IsInside(const FVector2f& Place, float X, float Y, float Wide, float Tall);
	/** Den samme pennen, saa mange lag hoeyere. */
	FPen Above(const FPen& Pen, int32 Layers);
	/** Uten bilde tegnes ingenting. */
	void DrawPicture(const FPen& Pen, const FSlateBrush* Picture, const FVector2f& Offset, const FVector2f& Size, float Strong = 1.f);
	/** Bildet er 16:9 og dekker hele skjermen, ogsaa paa brede skjermer. */
	void DrawBackdrop(const FPen& Pen, const FSlateBrush* Picture);
	void Shade(const FPen& Pen, float X, float Y, float Wide, float Tall, float From, float To, bool bAcross);
	void DrawFrame(const FPen& Pen, const FVector2f& Offset, const FVector2f& Size, float Thick, const FLinearColor& Tint);
	void DrawButton(const FPen& Pen, const FString& Name, const FVector2f& Offset, const FVector2f& Size, bool bMarked);
	float GetWidth(const FString& Line, const FSlateFontInfo& Font);
	/** En eller to linjer. Den andre faar resten. */
	TArray<FString> SplitTitle(const FString& Title, const FSlateFontInfo& Font, float Wide);
}
