#pragma once

#include "CoreMinimal.h"
#include "../Lyd/LydRegler.h"
#include "../Summon/SummonFlyt.h"
#include "RundeTegning.h"
#include "Widgets/SLeafWidget.h"

class AMenyActor;
struct FMenyUtsnitt;
struct FWallet;

/** Summon-siden og trekkene, over figuren eller vaapenet som staar i verden. Eier sin egen flyt, og leser framgangen hver gang den tegnes. Maalene er ved 1920 x 1080. */
class SSummonSide : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SSummonSide) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }
	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	/** Holdt inne hopper over lyset. Esc lukker foerst det som ligger over siden. */
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;

	FSummonFlyt& GetFlow() { return Flow; }
	/** Trekker, viser neste kort eller lukker panelet. */
	void Confirm();
	/** Lukker kortene eller panelet. false naar ingenting ligger over siden. */
	bool CloseTop();
	void MoveTarget(int32 Step);
	/** Kameraet, og figuren eller vaapenet som skal staa der. */
	FMenyUtsnitt GetView() const;
	/** Et trekk med fast innhold. Bare til bilder. */
	void ShowSample(float Seconds);

private:
	enum class EButton : uint8 { Banner, Target, Pull, Details, History, Back, ClosePanel };
	struct FButton
	{
		EButton Kind;
		int32 Index;
		FVector2f Place;
		FVector2f Size;
	};
	/** Det som kan klikkes akkurat naa. Brukes baade naar siden tegnes og naar musa treffer. */
	TArray<FButton> GetButtons(const FVector2f& Size) const;
	static const FButton* Find(const TArray<FButton>& Buttons, const FVector2f& Place);
	static FVector2f ToLocal(const FGeometry& Geometry, const FPointerEvent& Event);

	const FWallet& GetWallet() const;
	const FSummonBook& GetBook() const;
	bool HasSaveFailed() const;
	void PlayEffect(ELyd Sound) const;
	/** Den spilleren gaar for. */
	void PickTarget(int32 Index);
	/** Veksler nok Moonglass til ett trekk. */

	static FString GetPrizeName(const FSummonResult& Result);
	void DrawPage(const RundeTegning::FPen& Pen) const;
	void DrawPull(const RundeTegning::FPen& Pen, const FButton& Button) const;
	void DrawPanel(const RundeTegning::FPen& Pen) const;
	void DrawGate(const RundeTegning::FPen& Pen) const;
	void DrawReveal(const RundeTegning::FPen& Pen) const;
	void DrawPrize(const RundeTegning::FPen& Pen, const FSummonResult& Result, const FVector2f& Place, const FVector2f& Size, bool bLarge) const;
	void DrawPicture(const RundeTegning::FPen& Pen, const TCHAR* File, const FVector2f& Center, float Size) const;

	TWeakObjectPtr<AMenyActor> Owner;
	FSummonFlyt Flow;
	FSummonPool Pool;
	/** Bildene maa leve like lenge som det som tegner dem. */
	mutable TMap<FString, TSharedPtr<struct FSlateBrush>> Pictures;
	/** Musa holdes nede mens lyset er oppe. */
	bool bHolding = false;
	float HoldTime = 0.f;
};
