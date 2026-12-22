#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeRoster.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "KortTegning.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "SMenyKnapp.h"
#include "SMenyTegning.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

/** Fusion-skjermen. Ligger over kortene naar Fusion er i tilbudet, til den er tatt eller spilleren velger «Not now». Da ligger den som et vanlig kort. */
class SFusjonSide : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SFusjonSide) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner)
	{
		Owner = InOwner;
		SetCanTick(true);
		SetVisibility(TAttribute<EVisibility>::CreateSP(this, &SFusjonSide::GetShown));
		const TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ SNew(SBox).WidthOverride(380.f).HeightOverride(FuseHeight) [ SAssignNew(FuseButton, SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade) { DrawFuse(Out, Layer, Geometry, Fade); }) ] ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(24.f, 0.f, 0.f, 0.f) [ BuildButton(GameText::FusionPreview, [this] { bPreview = !bPreview; }) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(24.f, 0.f, 0.f, 0.f) [ BuildButton(GameText::NotNow, [this] { Close(); }) ];
		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot() [ SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade) { DrawPage(Out, Layer, Geometry, Fade); }) ]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 40.f, 0.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ MenyDeler::Text(GameText::Fusion, Heading(66.f, 40), Cream()) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 0.f) [ MenyDeler::Rule(480.f, true) ]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 764.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this] { const FFusionPath Path = GetPath(); return MenyDeler::T(Path.Recipe ? Path.Recipe->Text : TEXT("")); })
				.Font(Body(24.f)).ColorAndOpacity(Cream(0.9f)).Justification(ETextJustify::Center).WrapTextAt(480.f)
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 116.f) [ Buttons ]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(34.f, 0.f, 0.f, 48.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeyEnter, GameText::HoldToFuse) ]
				+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeyPreview, GameText::FusionPreview) ]
				+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeyEscape, GameText::NotNow) ]
			]
		];
	}

	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override
	{
		SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
		Clock += DeltaSeconds;
		const bool bHeld = bHolding && FSlateApplication::Get().IsActive();
		Held = bHeld ? Held + DeltaSeconds : FMath::Max(0.f, Held - 3.f * DeltaSeconds);
		if (Held < HoldSeconds) { return; }
		Held = 0.f;
		bHolding = false;
		const int32 Index = FindCard();
		if (Index != INDEX_NONE) { Owner->PickCard(Index); }
	}

	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
	{
		if (!IsOpen()) { return FReply::Unhandled(); }
		const FKey Key = Event.GetKey();
		if (!Event.IsRepeat())
		{
			if (IsFuseKey(Key)) { bHolding = true; }
			else if (Key == EKeys::E || Key == EKeys::Gamepad_FaceButton_Top) { bPreview = !bPreview; }
			else if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right) { Close(); }
		}
		// Kortene ligger under, og skal ikke faa noen taster.
		return FReply::Handled();
	}

	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override
	{
		if (!IsOpen() || !IsFuseKey(Event.GetKey())) { return FReply::Unhandled(); }
		bHolding = false;
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !FuseButton->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition())) { return FReply::Handled(); }
		bHolding = true;
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}

	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		bHolding = false;
		return FReply::Handled().ReleaseMouseCapture();
	}

	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override { return FReply::Handled(); }

private:
	static constexpr float HoldSeconds = 0.8f;
	static constexpr float FuseHeight = 66.f;

	static bool IsFuseKey(const FKey& Key) { return Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom; }

	int32 FindCard() const { return Owner.IsValid() ? Owner->GetOffer().IndexOfByPredicate([](const FMenyKort& Card) { return Card.bFusion; }) : INDEX_NONE; }
	bool IsOpen() const { return FindCard() != INDEX_NONE && !Owner->IsFusionHidden() && !Owner->GetMaxed().IsOn(); }
	EVisibility GetShown() const { return IsOpen() ? EVisibility::Visible : EVisibility::Collapsed; }

	void Close()
	{
		Owner->HideFusion();
		bHolding = false;
		bPreview = false;
		Held = 0.f;
	}

	FFusionPath GetPath() const
	{
		const AHordeGameMode* GameMode = Owner.IsValid() ? AHordeGameMode::Get(Owner.Get()) : nullptr;
		const UHordeUpgrades* Upgrades = GameMode ? GameMode->GetUpgrades() : nullptr;
		return Upgrades ? Upgrades->GetFusionPath() : FFusionPath();
	}

	TSharedRef<SWidget> BuildButton(const TCHAR* Label, TFunction<void()> OnPress)
	{
		return SNew(SBox).WidthOverride(220.f).HeightOverride(FuseHeight)
		[
			SNew(SMenyKnapp).Centered(true).Size(20.f).Text(MenyDeler::T(Label)).OnPress_Lambda([OnPress] { OnPress(); })
		];
	}

	void DrawFuse(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade) const
	{
		const FVector2f Size = Geometry.GetLocalSize();
		const RundeTegning::FPen Pen{ Out, Layer, Geometry, Size.X, Size.Y, Fade };
		DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Gold(Fade));
		DrawBox(Out, Layer + 1, Geometry, FVector2f(1.5f, 1.5f), Size - FVector2f(3.f, 3.f), Ink(Fade));
		DrawGradient(Out, Layer + 2, Geometry, FVector2f::ZeroVector, Size, Gold(0.5f * Fade), Gold(0.1f * Fade), true);
		// Fylles mens den holdes.
		DrawBox(Out, Layer + 2, Geometry, FVector2f::ZeroVector, FVector2f(Size.X * FMath::Clamp(Held / HoldSeconds, 0.f, 1.f), Size.Y), Gold(0.75f * Fade));
		RundeTegning::Put(Pen, GameText::Fuse, Heading(29.f, 30), Size.X * 0.5f - 24.f, Size.Y * 0.5f, RundeTegning::EAlign::Center, Cream());
		RundeTegning::Put(Pen, GameText::HoldKey, Body(17.f, EWeight::Medium), Size.X * 0.5f + 34.f, Size.Y * 0.5f + 2.f, RundeTegning::EAlign::Left, Cream(0.8f));
	}

	void DrawPage(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade) const
	{
		const FFusionPath Path = GetPath();
		const FHordeWeapon* Weapon = Path.Recipe ? UHordeRoster::Get().FindWeapon(Path.Recipe->Weapon) : nullptr;
		if (!Weapon) { return; }
		const FMenyKort Card = UHordeUpgrades::MakeCard(Path.Recipe->Needs, EHordeElement::Fire, Path.Level);
		const FVector2f Size = Geometry.GetLocalSize();
		const FVector2f Center(Size.X * 0.5f, 432.f);
		const RundeTegning::FPen Pen{ Out, Layer + 3, Geometry, Size.X, Size.Y, Fade };
		using RundeTegning::EAlign;
		using RundeTegning::Put;
		const float Done = FMath::Clamp(Held / HoldSeconds, 0.f, 1.f);

		DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Ink(0.94f * Fade));
		DrawRays(Out, Layer + 1, Geometry, Center, 900.f + 200.f * Done, Clock * 0.05f, Gold((0.16f + 0.3f * Done) * Fade));

		if (bPreview)
		{
			for (const bool bFused : { false, true })
			{
				const FVector2f Middle(Center.X + (bFused ? 330.f : -330.f), Center.Y);
				DrawDiamondLine(Out, Layer + 3, Geometry, Middle, 258.f, Gold((bFused ? 0.8f : 0.35f) * Fade), 1.5f);
				KortTegning::DrawPreview(Pen, Path.Recipe->Fusion, bFused, Middle, 180.f, Clock);
				Put(Pen, bFused ? Path.Recipe->Name : GameText::PreviewNow, Heading(34.f, 20), Middle.X, Center.Y + 292.f, EAlign::Center, bFused ? Gold() : Cream(0.8f));
			}
			return;
		}

		// De to delene glir mot midten mens Fuse holdes.
		const float Apart = 560.f - 90.f * Done;
		auto Frame = [&](const FVector2f& Middle, float Radius)
		{
			DrawDiamond(Out, Layer + 2, Geometry, Middle, Radius, Ink(Fade));
			DrawDiamondLine(Out, Layer + 3, Geometry, Middle, Radius, Gold(Fade), 1.8f);
			DrawDiamondLine(Out, Layer + 3, Geometry, Middle, Radius - 22.f, Gold(0.45f * Fade), 1.2f);
			for (const FVector2f& Corner : { FVector2f(0.f, -Radius), FVector2f(Radius, 0.f), FVector2f(0.f, Radius), FVector2f(-Radius, 0.f) }) { DrawDiamond(Out, Layer + 4, Geometry, Middle + Corner, 7.f, Gold(Fade)); }
		};
		const FVector2f Left = Center - FVector2f(Apart, 0.f);
		const FVector2f Right = Center + FVector2f(Apart, 0.f);
		DrawBox(Out, Layer + 2, Geometry, Left + FVector2f(180.f, -1.f), FVector2f(FMath::Max(0.f, Apart - 380.f), 2.f), Gold(0.9f * Fade));
		DrawBox(Out, Layer + 2, Geometry, Center + FVector2f(200.f, -1.f), FVector2f(FMath::Max(0.f, Apart - 380.f), 2.f), Gold(0.9f * Fade));
		Frame(Left, 180.f);
		Frame(Right, 180.f);
		Frame(Center, 200.f);
		if (Done > 0.f) { DrawDiamond(Out, Layer + 3, Geometry, Center, 178.f * Done, Gold(0.35f * Done * Fade)); }
		// Bare tegnet: ruteren rundt er alt der.
		DrawUpgrade(Out, Layer + 3, Geometry, Left, 150.f, Card.Icon, Gold(Fade));
		KortTegning::DrawWeapon(Pen, Weapon->Hold, Right, 92.f, Gold(), 4.f);
		KortTegning::DrawFusion(Pen, Path.Recipe->Fusion, Center, 78.f, Gold(), 5.f);

		Put(Pen, Card.Name, Heading(44.f, 20), Left.X, 666.f, EAlign::Center, Cream());
		for (int32 Pip = 0; Pip < UpgradeRules::MaxLevel; ++Pip)
		{
			const FVector2f Place(Left.X + 30.f * (Pip - 2), 713.f);
			if (Pip < Path.Level) { DrawDiamond(Out, Layer + 3, Geometry, Place, 7.f, Gold(Fade)); }
			DrawDiamondLine(Out, Layer + 3, Geometry, Place, 9.f, Gold(0.6f * Fade), 1.2f);
		}
		Put(Pen, GameText::LevelOf(FMath::Min(Path.Level, UpgradeRules::MaxLevel), UpgradeRules::MaxLevel), Body(20.f, EWeight::SemiBold), Left.X, 744.f, EAlign::Center, Gold());
		for (int32 Star = 0; Star < 5; ++Star) { DrawStar(Out, Layer + 3, Geometry, FVector2f(Center.X + 35.f * (Star - 2), 662.f), 14.f, Gold(Fade)); }
		Put(Pen, Path.Recipe->Name, Heading(62.f, 20), Center.X, 718.f, EAlign::Center, Cream());
		Put(Pen, Weapon->Name, Heading(44.f, 20), Right.X, 666.f, EAlign::Center, Cream());
		Put(Pen, GameText::Equipped, Body(20.f, EWeight::SemiBold), Right.X, 716.f, EAlign::Center, Gold());
	}

	TWeakObjectPtr<AMenyActor> Owner;
	TSharedPtr<SMenyTegning> FuseButton;
	float Clock = 0.f;
	float Held = 0.f;
	bool bHolding = false;
	bool bPreview = false;
};

namespace
{
	const TMeldt<FMenyTillegg> FusionScreen(FMenyTillegg{ .Id = TEXT("fusion-screen"), .Side = EMenyside::Upgrade, .Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SFusjonSide, &Menu); } });
}
