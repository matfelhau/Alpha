#include "SMenyRot.h"

#include "../ChestSim.h"
#include "../GameText.h"
#include "../Shop/WalletSim.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "MenyVersjoner.h"
#include "RundeBygg.h"
#include "RundeGraf.h"
#include "RundeResultat.h"
#include "RundeTegning.h"
#include "SMenyKnapp.h"
#include "SMenyKort.h"
#include "SMenySkyver.h"
#include "SMenyTegning.h"
#include "SMenyVare.h"
#include "STalentSide.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;

namespace
{
	FText T(const FString& Line) { return FText::FromString(Line); }

	FString GetLabel(EMenyvalg Choice, EMenyside Side)
	{
		switch (Choice)
		{
		case EMenyvalg::Play: return GameText::Play;
		case EMenyvalg::Characters: return GameText::Characters;
		case EMenyvalg::Shop: return GameText::Shop;
		case EMenyvalg::Settings: return GameText::Settings;
		case EMenyvalg::Updates: return GameText::Updates;
		case EMenyvalg::Quit: return GameText::Quit;
		case EMenyvalg::Resume: return GameText::Resume;
		case EMenyvalg::Restart: return Side == EMenyside::Result ? GameText::PlayAgain : GameText::Restart;
		default: return GameText::MainMenu;
		}
	}

	TSharedRef<STextBlock> Text(const FString& Line, const FSlateFontInfo& Font, const FLinearColor& Tint)
	{
		return SNew(STextBlock).Text(T(Line)).Font(Font).ColorAndOpacity(Tint).ShadowOffset(FVector2D(0.0, 1.5)).ShadowColorAndOpacity(Ink(0.55f * Tint.A));
	}

	/** Tynn gyllen strek med en ruter. Midtstilt toner begge ender ut. */
	TSharedRef<SWidget> Rule(float Width, bool bCentered)
	{
		return SNew(SMenyTegning).Size(FVector2D(Width, 20.0)).Draw([bCentered](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			const FVector2f Size = Geometry.GetLocalSize();
			const float Y = Size.Y * 0.5f;
			if (bCentered)
			{
				const float Half = Size.X * 0.5f;
				DrawGradient(Out, Layer, Geometry, FVector2f(0.f, Y - 0.75f), FVector2f(Half - 18.f, 1.5f), Gold(0.f), Gold(0.9f * Fade), true);
				DrawGradient(Out, Layer, Geometry, FVector2f(Half + 18.f, Y - 0.75f), FVector2f(Half - 18.f, 1.5f), Gold(0.9f * Fade), Gold(0.f), true);
				DrawDiamond(Out, Layer + 1, Geometry, FVector2f(Half, Y), 5.f, Gold(Fade));
				DrawDiamondLine(Out, Layer + 1, Geometry, FVector2f(Half, Y), 10.f, Gold(0.8f * Fade), 1.2f);
				return;
			}
			DrawDiamond(Out, Layer + 1, Geometry, FVector2f(6.f, Y), 5.f, Gold(Fade));
			DrawGradient(Out, Layer, Geometry, FVector2f(18.f, Y - 0.75f), FVector2f(Size.X - 18.f, 1.5f), Gold(0.9f * Fade), Gold(0.f), true);
		});
	}

	/** Moerkt sloer fra venstre, hoeyre, bunn og topp, saa teksten kan leses uten at bildet dekkes av en boks. */
	TSharedRef<SWidget> Veil(float Left, float Right, float Bottom, float Everywhere, float Top = 0.f)
	{
		return SNew(SMenyTegning).Draw([=](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			const FVector2f Size = Geometry.GetLocalSize();
			if (Everywhere > 0.f) { DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Ink(Everywhere * Fade)); }
			if (Left > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f::ZeroVector, FVector2f(Size.X * 0.48f, Size.Y), Ink(Left * Fade), Ink(0.f), true); }
			if (Right > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f(Size.X * 0.5f, 0.f), FVector2f(Size.X * 0.32f, Size.Y), Ink(0.f), Ink(Right * Fade), true); DrawBox(Out, Layer + 1, Geometry, FVector2f(Size.X * 0.82f, 0.f), FVector2f(Size.X * 0.18f, Size.Y), Ink(Right * Fade)); }
			if (Top > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f::ZeroVector, FVector2f(Size.X, Size.Y * 0.38f), Ink(Top * Fade), Ink(0.f), false); }
			if (Bottom > 0.f) { DrawGradient(Out, Layer + 1, Geometry, FVector2f(0.f, Size.Y * 0.62f), FVector2f(Size.X, Size.Y * 0.38f), Ink(0.f), Ink(Bottom * Fade), false); }
		});
	}

	const TCHAR* GetTabName(EMenyfane Tab)
	{
		switch (Tab)
		{
		case EMenyfane::Weapon: return GameText::Weapon;
		case EMenyfane::Talents: return GameText::Talents;
		case EMenyfane::Awakening: return GameText::Awakening;
		default: return GameText::Overview;
		}
	}

	/** Den som slo til sist, og livet gjennom de siste treffene. Y er midten av overskriften. */
	void DrawDeath(const RundeTegning::FPen& Pen, const FRundeDoed& Death, float Left, float Y)
	{
		using namespace RundeTegning;
		const FLinearColor Red(FColor(0xF0, 0x70, 0x5F));
		const FVector2f Sign(Left + 58.f, Y + 92.f);
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Sign, 46.f, Ink(0.75f * Pen.Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Sign, 46.f, Red.CopyWithNewOpacity(Pen.Fade), 2.f);
		DrawIcon(Pen, TEXT("Skull"), Sign, 19.f, Red.CopyWithNewOpacity(Pen.Fade), 2.8f);

		float Line = Y + 62.f;
		const FString Name = Death.GetName();
		if (!Name.IsEmpty())
		{
			Put(Pen, Name, Heading(23.f, 10), Left + 124.f, Line, EAlign::Left, Cream());
			Line += 36.f;
		}
		Put(Pen, Death.GetSummary(), Body(15.75f), Left + 125.f, Line, EAlign::Left, Cream(0.8f));
		const FString Reason = Death.GetReason();
		if (!Reason.IsEmpty()) { Put(Pen, Reason, Body(15.75f), Left + 125.f, Line + 28.f, EAlign::Left, Cream(0.8f)); }

		const float From = Left + 366.f;
		constexpr float Width = 214.f;
		const float Floor = Y + 136.f;
		float Most = 1.f;
		for (const FRundeTreff& Hit : Death.Hits) { Most = FMath::Max(Most, Hit.Before); }
		auto Height = [&](float Health) { return Floor - 78.f * Health / Most; };
		const float Step = FMath::Min(54.f, (Width - 8.f) / Death.Hits.Num());
		TArray<FVector2f> Points;
		float X = From;
		for (int32 Index = 0; Index < Death.Hits.Num(); ++Index)
		{
			const FRundeTreff& Hit = Death.Hits[Index];
			const float Next = From + 8.f + Step * (Index + 1);
			// Livet hun fikk tilbake mellom to treff, blir en skraa strek opp.
			if (Index == 0) { Points.Add(FVector2f(From, Height(Hit.Before))); }
			Points.Add(FVector2f(Next, Height(Hit.Before)));
			Points.Add(FVector2f(Next, Height(Hit.After)));
			DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X, Height(Hit.Before)), FVector2f(Next - X, Floor - Height(Hit.Before)), Red.CopyWithNewOpacity(0.22f * Pen.Fade));
			Put(Pen, GameText::Lost(Hit.GetDamage()), Body(13.5f, EWeight::SemiBold), Next, Height(Hit.Before) - 11.f, EAlign::Center, FLinearColor(FColor(0xFF, 0xB3, 0xAE)));
			X = Next;
		}
		Stroke(Pen, Points, Red.CopyWithNewOpacity(Pen.Fade), 3.f);
		Put(Pen, GameText::HealthLeft(RundeTekst::Health(Death.Hits[0].Before, Death.Hits[0].Before)), Body(13.5f), From, Floor + 18.f, EAlign::Left, Cream(0.75f));
		Put(Pen, TEXT("0"), Body(13.5f), X, Floor + 18.f, EAlign::Center, Cream(0.75f));
	}

	void DrawResultTitle(const RundeTegning::FPen& Pen)
	{
		constexpr float Left = 100.f;
		RundeTegning::Put(Pen, GameText::Defeat, Heading(78.f, 40), Left - 2.f, 118.f, RundeTegning::EAlign::Left, Cream());
		DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 6.f, 201.f), 8.f, Gold(Pen.Fade));
		DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 22.f, 200.f), FVector2f(1030.f, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
	}

	void DrawResult(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade, const FRundeResultat& Result)
	{
		using namespace RundeTegning;
		const FVector2f Size = Geometry.GetLocalSize();
		const FPen Pen{ Out, Layer, Geometry, Size.X, Size.Y, Fade };

		// Moerkt bak tallene, og aapent rundt figuren.
		constexpr float Solid = 1080.f;
		constexpr float Soft = 380.f;
		DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, FVector2f(Solid, Size.Y), Ink(0.88f * Fade));
		DrawGradient(Out, Layer, Geometry, FVector2f(Solid, 0.f), FVector2f(Soft, Size.Y), Ink(0.88f * Fade), Ink(0.2f * Fade), true);
		DrawBox(Out, Layer, Geometry, FVector2f(Solid + Soft, 0.f), FVector2f(FMath::Max(0.f, Size.X - Solid - Soft), Size.Y), Ink(0.2f * Fade));
		DrawGradient(Out, Layer + 1, Geometry, FVector2f(0.f, Size.Y - 280.f), FVector2f(Size.X, 280.f), Ink(0.f), Ink(0.7f * Fade), false);
		// Gullrammen: bare hjoernene paa hver side, saa den ikke gaar over figuren.
		const float Middle = Size.X * 0.81f;
		for (const float Side : { -1.f, 1.f })
		{
			Stroke(Pen, { FVector2f(Middle + Side * 190.f, 340.f), FVector2f(Middle + Side * 310.f, 510.f), FVector2f(Middle + Side * 190.f, 680.f) }, Gold(0.5f * Fade), 1.5f);
			Stroke(Pen, { FVector2f(Middle + Side * 190.f, 382.f), FVector2f(Middle + Side * 280.f, 510.f), FVector2f(Middle + Side * 190.f, 638.f) }, Gold(0.22f * Fade), 1.5f);
		}

		constexpr float Left = 100.f;
		DrawResultTitle(Pen);

		struct FNumber
		{
			FString Value;
			const TCHAR* Label;
		};
		const FNumber Numbers[] = {
			{ RundeTekst::Clock(Result.Time), GameText::Time },
			{ FString::FromInt(Result.Level), GameText::Level },
			{ RundeTekst::Grouped(Result.Kills), GameText::Kills } };
		float X = Left;
		for (const FNumber& Number : Numbers)
		{
			const float Wide = Put(Pen, Number.Value, Heading(60.f, 0), X, 280.f, EAlign::Left, Cream());
			Put(Pen, Number.Label, Body(16.5f), X + 2.f, 344.f, EAlign::Left, Cream(0.78f));
			X += FMath::Max(Wide, 90.f) + 76.f;
		}
		if (Result.Bosses.Num() > 0)
		{
			DrawBox(Out, Layer + 2, Geometry, FVector2f(X - 20.f, 244.f), FVector2f(1.5f, 108.f), Gold(0.4f * Fade));
			// Det finnes to bosser. Kommer det flere, faar resten ikke plass her.
			const int32 Rows = FMath::Min(Result.Bosses.Num(), 3);
			for (int32 Index = 0; Index < Rows; ++Index)
			{
				const float Y = 298.f + 36.f * (Index - 0.5f * Rows);
				DrawIcon(Pen, TEXT("Check"), FVector2f(X + 18.f, Y), 9.f, Gold(Fade), 2.6f);
				Put(Pen, Result.Bosses[Index], Heading(20.f, 20), X + 40.f, Y, EAlign::Left, Cream());
			}
			Put(Pen, GameText::Defeated, Body(16.5f), X + 40.f, 344.f, EAlign::Left, Gold());
		}

		constexpr float Top = 452.f;
		auto Header = [&](const TCHAR* Title, float At, float Y, float Width)
		{
			Put(Pen, Title, Heading(21.f, 30), At, Y, EAlign::Left, Gold());
			DrawGradient(Out, Layer + 2, Geometry, FVector2f(At, Y + 28.f), FVector2f(Width, 1.5f), Gold(0.45f * Fade), Gold(0.08f * Fade), true);
		};
		const FLinearColor Tint = MenyFigurer::GetTint(Result.Element);
		const bool bKnown = Result.Death.Hits.Num() > 0;
		if (bKnown)
		{
			Header(GameText::WhatGotYou, Left, Top, 588.f);
			DrawDeath(Pen, Result.Death, Left, Top);
		}
		const float Low = bKnown ? Top + 206.f : Top;
		if (Result.Powerups.Num() > 0)
		{
			// Sju powerups er flest, og de skal ha luft til skaden ved siden av.
			Header(GameText::Powerups, Left, Low, 588.f);
			for (int32 Index = 0; Index < Result.Powerups.Num(); ++Index)
			{
				const FRundePowerup& Powerup = Result.Powerups[Index];
				const float At = Left + 36.f + 86.f * Index;
				DrawUpgrade(Out, Layer + 2, Geometry, FVector2f(At, Low + 80.f), 36.f, Powerup.Icon, (Powerup.bElement ? Tint : Gold()).CopyWithNewOpacity(Fade));
				Put(Pen, Powerup.Name, Body(13.5f), At, Low + 138.f, EAlign::Center, Cream());
				Put(Pen, FString::FromInt(Powerup.Level), Body(19.5f, EWeight::SemiBold), At, Low + 166.f, EAlign::Center, Gold());
			}
		}
		if (Result.Damage.Num() > 0)
		{
			// Er det ingenting til venstre, rykker skaden dit.
			const float At = bKnown || Result.Powerups.Num() > 0 ? 764.f : Left;
			constexpr float Width = 388.f;
			Header(GameText::Damage, At, Top, Width);
			double Total = 0.0;
			for (const FRundeAndel& Share : Result.Damage) { Total += Share.Amount; }
			Put(Pen, RundeTekst::Grouped(FMath::RoundToInt32(Total)), Body(16.5f, EWeight::SemiBold), At + Width, Top + 3.f, EAlign::Right, Cream());
			for (int32 Index = 0; Index < Result.Damage.Num(); ++Index)
			{
				const FRundeAndel& Share = Result.Damage[Index];
				const float Y = Top + 60.f + 56.f * Index;
				Put(Pen, Share.Name, Body(15.f), At, Y, EAlign::Left, Cream());
				Put(Pen, RundeTekst::Grouped(FMath::RoundToInt32(Share.Amount)), Body(15.f, EWeight::SemiBold), At + Width - 68.f, Y, EAlign::Right, Cream());
				Put(Pen, GameText::Percent(Share.Percent), Body(15.f), At + Width, Y, EAlign::Right, Cream(0.78f));
				DrawBox(Out, Layer + 2, Geometry, FVector2f(At, Y + 18.f), FVector2f(Width, 4.f), Gold(0.16f * Fade));
				DrawBox(Out, Layer + 3, Geometry, FVector2f(At, Y + 18.f), FVector2f(Width * Share.Percent / 100.f, 4.f), Tint.CopyWithNewOpacity(Fade));
			}
		}
	}
}

void SMenyRot::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	SetCanTick(true);
	SetVisibility(TAttribute<EVisibility>::CreateLambda([this] { return GetSide() == EMenyside::Playing ? EVisibility::HitTestInvisible : EVisibility::Visible; }));

	const TSharedRef<SOverlay> Stack = SNew(SOverlay);
	AddPage(Stack, EMenyside::Title, BuildTitle());
	AddPage(Stack, EMenyside::Main, BuildMain());
	AddPage(Stack, EMenyside::Characters, BuildCharacters());
	AddPage(Stack, EMenyside::Entering, BuildEntering());
	AddPage(Stack, EMenyside::Paused, BuildPaused());
	AddPage(Stack, EMenyside::Result, BuildResult());
	AddPage(Stack, EMenyside::Upgrade, BuildUpgrade());
	AddPage(Stack, EMenyside::Chest, BuildChest());
	AddPage(Stack, EMenyside::Settings, BuildSettings());
	AddPage(Stack, EMenyside::Updates, BuildUpdates());
	AddPage(Stack, EMenyside::Shop, BuildShop());
	Stack->AddSlot()
	[
		SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float)
		{
			const float Dark = Owner.IsValid() ? Owner->GetCurtain() : 0.f;
			if (Dark > 0.f) { DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Geometry.GetLocalSize(), FLinearColor(0.f, 0.f, 0.f, Dark)); }
		})
	];
	ChildSlot
	[
		SNew(SDPIScaler).DPIScale(this, &SMenyRot::GetScale) [ Stack ]
	];
}

EMenyside SMenyRot::GetSide() const
{
	return Owner.IsValid() ? Owner->GetFlow().GetSide() : EMenyside::Playing;
}

bool SMenyRot::IsSelected(int32 Index) const
{
	return Owner.IsValid() && Owner->IsSelected(Index);
}

float SMenyRot::GetScale() const
{
	return FMath::Clamp(FMath::Min(LastSize.X / 1920.f, LastSize.Y / 1080.f), 0.3f, 4.f);
}

void SMenyRot::AddPage(const TSharedRef<SOverlay>& Stack, EMenyside Side, const TSharedRef<SWidget>& Content)
{
	Content->SetVisibility(EVisibility::Collapsed);
	FPage& Page = Pages.AddDefaulted_GetRef();
	Page.Side = Side;
	Page.Widget = Content;
	Stack->AddSlot() [ Content ];
}

void SMenyRot::Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds)
{
	SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
	LastSize = Geometry.GetLocalSize();
	if (!Owner.IsValid()) { return; }
	const EMenyside Side = GetSide();
	for (FPage& Page : Pages)
	{
		bool bShow = Page.Side == Side;
		// Resultatet venter til hun har falt.
		if (Side == EMenyside::Result && !Owner->IsResultReady()) { bShow = false; }
		// «Survive» toner ut foer kameraet er framme.
		if (Side == EMenyside::Entering && Owner->GetSideTime() > 1.3f) { bShow = false; }
		Page.Shown = FMath::FInterpConstantTo(Page.Shown, bShow ? 1.f : 0.f, FMath::Min(DeltaSeconds, 0.05f), bShow ? 3.2f : 6.f);
		const float Soft = FMath::InterpEaseOut(0.f, 1.f, Page.Shown, 2.5f);
		Page.Widget->SetRenderOpacity(Soft);
		Page.Widget->SetVisibility(Page.Shown <= 0.f ? EVisibility::Collapsed : bShow ? EVisibility::SelfHitTestInvisible : EVisibility::HitTestInvisible);
	}
	if (TabBody)
	{
		BodyShown = FMath::FInterpConstantTo(BodyShown, 1.f, FMath::Min(DeltaSeconds, 0.05f), 5.f);
		TabBody->SetRenderOpacity(FMath::InterpEaseOut(0.f, 1.f, BodyShown, 2.f));
	}
	const int32 ChestNum = ChestCardBoxes.Num();
	for (int32 Place = 0; Place < ChestNum; ++Place)
	{
		ChestCardBoxes[Place]->SetRenderOpacity(FMath::InterpEaseOut(0.f, 1.f, GetChestCardShown(Place, ChestNum), 2.f));
	}
	if (ChestButton) { ChestButton->SetRenderOpacity(GetChestCardShown(ChestNum / 2, ChestNum)); }
	DetailsShown = FMath::FInterpConstantTo(DetailsShown, 1.f, FMath::Min(DeltaSeconds, 0.05f), 3.5f);
	const float Soft = FMath::InterpEaseOut(0.f, 1.f, DetailsShown, 2.5f);
	Details->SetRenderOpacity(Soft);
	Details->SetRenderTransform(FSlateRenderTransform(FVector2f(40.f * (1.f - Soft), 0.f)));
}

void SMenyRot::Refresh()
{
	if (!Owner.IsValid()) { return; }
	if (RefreshedSide != GetSide())
	{
		RefreshedSide = GetSide();
		if (RefreshedSide == EMenyside::Updates) { Updates->ScrollToStart(); }
	}
	if (CardsNumber != Owner->GetOfferNumber() && Owner->GetOffer().Num() > 0)
	{
		CardsNumber = Owner->GetOfferNumber();
		Cards->SetContent(BuildCards());
	}
	if (ChestNumber != Owner->GetChestNumber())
	{
		ChestNumber = Owner->GetChestNumber();
		ChestCards->SetContent(BuildChestCards());
	}
	const int32 Figure = Owner->GetShownFigure();
	const EMenyfane Tab = Owner->GetFlow().GetTab();
	const EHordeElement Element = MenyFigurer::GetElement(UHordeSelection::Get(Owner.Get()), Figure);
	const FName Weapon = MenyFigurer::GetEquipped(UHordeSelection::Get(Owner.Get()), Figure).Id;
	const bool bNewFigure = DetailsFigure != Figure;
	if (bNewFigure)
	{
		DetailsFigure = Figure;
		Details->SetContent(BuildDetails(Figure));
		DetailsShown = 0.f;
	}
	if (TabBody && (bNewFigure || BodyTab != Tab || BodyElement != Element || BodyWeapon != Weapon))
	{
		// Et nytt element eller vaapen skal ikke faa fanen til aa blinke.
		if (BodyTab != Tab) { BodyShown = 0.f; }
		BodyTab = Tab;
		BodyElement = Element;
		BodyWeapon = Weapon;
		TabBody->SetContent(BuildTab(Figure, Tab));
	}
}

// --- Inndata ---

FReply SMenyRot::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!Owner.IsValid() || GetSide() == EMenyside::Playing) { return FReply::Unhandled(); }
	const FKey Key = Event.GetKey();
	// Alt+Enter og liknende er vinduets egne.
	if (Event.IsAltDown()) { return FReply::Unhandled(); }
	if (GetSide() == EMenyside::Title && Key != EKeys::Escape)
	{
		if (!Event.IsRepeat()) { Owner->Confirm(); }
		return FReply::Handled();
	}
	if (GetSide() == EMenyside::Updates)
	{
		const bool bUp = Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up;
		const bool bDown = Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down;
		if (bUp || bDown)
		{
			Updates->SetScrollOffset(FMath::Clamp(Updates->GetScrollOffset() + (bDown ? 90.f : -90.f), 0.f, Updates->GetScrollOffsetOfEnd()));
			return FReply::Handled();
		}
	}
	if (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up) { Owner->Move(-1); return FReply::Handled(); }
	if (Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down) { Owner->Move(1); return FReply::Handled(); }
	if (GetSide() == EMenyside::Settings)
	{
		const EMenyinnstilling Row = static_cast<EMenyinnstilling>(Owner->GetFlow().GetMarked());
		const bool bLess = Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left;
		const bool bMore = Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right;
		if (bLess || bMore)
		{
			// Volumet kan holdes inne, resten tar ett steg per trykk.
			if (!Event.IsRepeat() || FMenyInnstillinger::IsVolume(Row)) { Owner->ChangeSetting(Row, bMore ? 1 : -1); }
			return FReply::Handled();
		}
	}
	if (GetSide() == EMenyside::Shop)
	{
		const bool bLess = Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left;
		const bool bMore = Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right;
		if (bLess || bMore)
		{
			if (IsShopTab(EMenybutikk::Moonglass)) { Owner->MoveExchange(bMore ? 1 : -1); }
			else { Owner->Move(bMore ? 1 : -1); }
			return FReply::Handled();
		}
		if (!Event.IsRepeat() && (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder)) { Owner->MoveShopTab(-1); return FReply::Handled(); }
		if (!Event.IsRepeat() && (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder)) { Owner->MoveShopTab(1); return FReply::Handled(); }
	}
	if (Event.IsRepeat()) { return FReply::Handled(); }
	if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) { Owner->Confirm(); return FReply::Handled(); }
	if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right) { Owner->Back(); return FReply::Handled(); }
	if (GetSide() == EMenyside::Upgrade || GetSide() == EMenyside::Result)
	{
		if (Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) { Owner->Move(-1); return FReply::Handled(); }
		if (Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) { Owner->Move(1); return FReply::Handled(); }
	}
	if (GetSide() == EMenyside::Result)
	{
		if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder) { Owner->ShowRun(false); return FReply::Handled(); }
		if (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder) { Owner->ShowRun(true); return FReply::Handled(); }
	}
	if (GetSide() == EMenyside::Upgrade)
	{
		if (Key == EKeys::One || Key == EKeys::NumPadOne) { Owner->PickCard(0); return FReply::Handled(); }
		if (Key == EKeys::Two || Key == EKeys::NumPadTwo) { Owner->PickCard(1); return FReply::Handled(); }
		if (Key == EKeys::Three || Key == EKeys::NumPadThree) { Owner->PickCard(2); return FReply::Handled(); }
	}
	if (GetSide() == EMenyside::Characters)
	{
		if (Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_LeftShoulder) { Owner->MoveTab(-1); return FReply::Handled(); }
		if (Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_RightShoulder) { Owner->MoveTab(1); return FReply::Handled(); }
		if (Key == EKeys::Q || Key == EKeys::Gamepad_DPad_Left) { Owner->MoveOption(-1); return FReply::Handled(); }
		if (Key == EKeys::E || Key == EKeys::Gamepad_DPad_Right) { Owner->MoveOption(1); return FReply::Handled(); }
	}
	return FReply::Unhandled();
}

FReply SMenyRot::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Owner.IsValid() && GetSide() == EMenyside::Title) { Owner->Confirm(); }
	// Et klikk utenfor knappene skal ikke ta tastaturet fra menyen.
	return FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse);
}

// --- Skjermene ---

TSharedRef<SWidget> SMenyRot::BuildHint(const TCHAR* Key, const TCHAR* Meaning)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ Text(Key, Body(15.f, EWeight::SemiBold, 40), Gold()) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(9.f, 0.f, 34.f, 0.f) [ Text(Meaning, Body(15.f), Cream(0.85f)) ];
}

TSharedRef<SWidget> SMenyRot::Clickable(const TSharedRef<SWidget>& Content, TFunction<void(AMenyActor&)> OnPress)
{
	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("NoBorder"))
		.Padding(0.f)
		.Cursor(EMouseCursor::Hand)
		.OnMouseButtonDown_Lambda([this, OnPress](const FGeometry&, const FPointerEvent& Event)
		{
			if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
			if (Owner.IsValid()) { OnPress(*Owner); }
			// Etter pausen har runden tatt tastaturet, og da skal menyen ikke ta det tilbake.
			return GetSide() == EMenyside::Playing ? FReply::Handled() : FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse);
		})
		[ Content ];
}

TSharedRef<SWidget> SMenyRot::BuildHints(bool bCanGoBack, bool bTabs)
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeysUpDown, GameText::HintMove) ];
	if (bTabs)
	{
		Row->AddSlot().AutoWidth() [ BuildHint(GameText::KeysTabs, GameText::HintTabs) ];
		Row->AddSlot().AutoWidth()
		[
			SNew(SBox)
			.Visibility_Lambda([this] { return Owner.IsValid() && Owner->GetNumOptions() > 1 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[ BuildHint(GameText::KeysOption, GameText::HintChange) ]
		];
	}
	if (bTabs)
	{
		// Enter oppgraderer paa Talents, og gjoer ikke noe der naar det ikke gaar.
		auto IsTalents = [this] { return Owner.IsValid() && Owner->GetFlow().GetTab() == EMenyfane::Talents; };
		Row->AddSlot().AutoWidth()
		[
			SNew(SBox)
			.Visibility_Lambda([IsTalents] { return IsTalents() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			[ BuildHint(GameText::KeyEnter, GameText::Select) ]
		];
		Row->AddSlot().AutoWidth()
		[
			SNew(SBox)
			.Visibility_Lambda([this, IsTalents] { return IsTalents() && Owner->GetTalents().Answer == ETalentAnswer::Ready ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[ BuildHint(GameText::KeyEnter, GameText::Upgrade) ]
		];
	}
	else
	{
		Row->AddSlot().AutoWidth() [ BuildHint(GameText::KeyEnter, GameText::Select) ];
	}
	if (bCanGoBack)
	{
		// Ser ut som de andre, men kan ogsaa klikkes.
		Row->AddSlot().AutoWidth() [ Clickable(BuildHint(GameText::KeyEscape, GameText::Back), [](AMenyActor& Menu) { Menu.Back(); }) ];
	}
	return Row;
}

TSharedRef<SWidget> SMenyRot::BuildList(EMenyside Side, float Width)
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (int32 Index = 0; Index < FMenyFlyt::GetChoices(Side).Num(); ++Index)
	{
		List->AddSlot().AutoHeight().Padding(0.f, 3.f) [ BuildChoice(Side, Index, Width) ];
	}
	return List;
}

TSharedRef<SWidget> SMenyRot::BuildChoice(EMenyside Side, int32 Index, float Width)
{
	const EMenyvalg Choice = FMenyFlyt::GetChoices(Side)[Index];
	return SNew(SBox).WidthOverride(Width).HeightOverride(64.f)
	[
		SNew(SMenyKnapp)
		.Text(T(GetLabel(Choice, Side)))
		.Note_Lambda([this, Choice]
		{
			return Choice == EMenyvalg::Play ? T(MenyFigurer::All()[MenyFigurer::GetSelected(Owner.Get())].Name) : FText::GetEmpty();
		})
		.Marked_Lambda([this, Index, Side] { return Owner.IsValid() && Owner->GetFlow().GetSide() == Side && Owner->GetFlow().GetMarked() == Index; })
		.OnMark_Lambda([this, Index] { if (Owner.IsValid()) { Owner->Mark(Index); } })
		.OnPress_Lambda([this, Choice] { if (Owner.IsValid()) { Owner->Choose(Choice); } })
	];
}

TSharedRef<SWidget> SMenyRot::BuildTitle()
{
	const TSharedRef<STextBlock> Prompt = Text(GameText::PressAnyKey, Body(20.f, EWeight::Medium, 320), Cream());
	Prompt->SetRenderOpacity(1.f);
	Prompt->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([this]
	{
		const float Time = Owner.IsValid() ? Owner->GetSideTime() : 0.f;
		return FSlateColor(Cream(0.78f + 0.22f * FMath::Cos(Time * 2.6f)));
	}));
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.f, 0.f, 0.85f, 0.f, 0.7f) ]
		// Tittelen staar over hodet hennes og tasten under foettene, saa ingenting dekker figuren.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 84.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(GameText::GameTitle, Heading(92.f, 160), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f) [ Rule(760.f, true) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 56.f) [ Prompt ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 60.f, 48.f) [ BuildVersionNumber() ];
}

TSharedRef<SWidget> SMenyRot::BuildMain()
{
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.86f, 0.f, 0.35f, 0.f) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(130.f, 0.f, 0.f, 40.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::GameTitle, Heading(54.f, 120), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 14.f, 0.f, 44.f) [ Rule(560.f, false) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(-12.f, 0.f, 0.f, 0.f) [ BuildList(EMenyside::Main, 520.f) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f)
		[
			BuildHints(true)
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 100.f, 130.f, 0.f) [ BuildBalance(false) ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 60.f, 48.f) [ BuildVersionNumber() ];
}

TSharedRef<SWidget> SMenyRot::BuildCharacters()
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	for (int32 Index = 0; Index < Figures.Num(); ++Index)
	{
		const FMenyFigur& Figure = Figures[Index];
		List->AddSlot().AutoHeight().Padding(0.f, 6.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SMenyTegning).Size(FVector2D(76.0, 76.0)).Draw([this, Index, &Figure](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					if (Figure.bUndecided)
					{
						DrawUpgrade(Out, Layer, Geometry, Geometry.GetLocalSize() * 0.5f, 35.f, NAME_None, Gold(0.5f * Fade));
						return;
					}
					const EHordeElement Element = MenyFigurer::GetElement(UHordeSelection::Get(Owner.Get()), Index);
					DrawElement(Out, Layer, Geometry, Geometry.GetLocalSize() * 0.5f, 35.f, MenyFigurer::GetElementName(Element), MenyFigurer::GetTint(Element).CopyWithNewOpacity((Figure.bPlayable ? 1.f : 0.75f) * Fade));
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(440.f).HeightOverride(72.f)
				[
					SNew(SMenyKnapp)
					.Text(T(Figure.Name))
					.Note_Lambda([this, Index, &Figure] { return !Figure.bPlayable ? T(GameText::ComingSoon) : IsSelected(Index) ? T(GameText::Selected) : FText::GetEmpty(); })
					.Marked_Lambda([this, Index] { return Owner.IsValid() && Owner->GetShownFigure() == Index; })
					.OnPress_Lambda([this, Index] { if (Owner.IsValid()) { Owner->ShowFigure(Index); } })
				]
			]
		];
	}
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.86f, 0.86f, 0.3f, 0.f) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(100.f, 84.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Characters, Heading(48.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 12.f, 0.f, 40.f) [ Rule(500.f, false) ]
			+ SVerticalBox::Slot().AutoHeight() [ List ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 180.f, 110.f, 0.f)
		[
			SAssignNew(Details, SBox).WidthOverride(560.f)
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 108.f, 130.f, 0.f)
		[
			SNew(STextBlock)
			.Font(Body(18.f, EWeight::SemiBold))
			.ColorAndOpacity(Cream())
			.Text_Lambda([this]
			{
				if (!Owner.IsValid() || Owner->GetFlow().GetTab() != EMenyfane::Talents) { return FText::GetEmpty(); }
				const FTalentVisning View = Owner->GetTalents();
				return View.HasPrices() ? T(GameText::EmbersCount(View.Embers)) : FText::GetEmpty();
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(100.f, 0.f, 0.f, 48.f)
		[
			BuildHints(true, true)
		];
}

TSharedRef<SWidget> SMenyRot::BuildDetails(int32 Index)
{
	TabBody.Reset();
	const TArray<FMenyFigur>& Figures = MenyFigurer::All();
	if (!Figures.IsValidIndex(Index)) { return SNullWidget::NullWidget; }
	const FMenyFigur& Figure = Figures[Index];
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight() [ Text(Figure.Name, Heading(58.f, 20), Cream()) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 8.f, 0.f, 0.f) [ Text(Figure.Tagline, Body(21.f), Cream(0.85f)) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 18.f, 0.f, 10.f) [ Rule(540.f, false) ]
		+ SVerticalBox::Slot().AutoHeight() [ BuildTabs() ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 26.f, 0.f, 0.f) [ SAssignNew(TabBody, SBox).WidthOverride(560.f) ];
}

TSharedRef<SWidget> SMenyRot::BuildTabLabel(const TCHAR* Name, TFunction<bool()> IsShown, TFunction<void(AMenyActor&)> OnPress)
{
	const TSharedRef<STextBlock> Label = Text(Name, Body(19.f, EWeight::Medium), Cream());
	Label->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([IsShown] { return FSlateColor(IsShown() ? Gold() : Cream(0.7f)); }));
	return Clickable(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 4.f) [ Label ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SMenyTegning).Size(FVector2D(1.0, 14.0)).Draw([IsShown](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				if (!IsShown()) { return; }
				const FVector2f Size = Geometry.GetLocalSize();
				const FVector2f Middle = Size * 0.5f;
				DrawGradient(Out, Layer, Geometry, FVector2f(0.f, Middle.Y - 0.75f), FVector2f(Middle.X, 1.5f), Gold(0.f), Gold(0.9f * Fade), true);
				DrawGradient(Out, Layer, Geometry, FVector2f(Middle.X, Middle.Y - 0.75f), FVector2f(Middle.X, 1.5f), Gold(0.9f * Fade), Gold(0.f), true);
				DrawDiamond(Out, Layer + 1, Geometry, Middle, 5.f, Gold(Fade));
			})
		],
		MoveTemp(OnPress));
}

TSharedRef<SWidget> SMenyRot::BuildTabs()
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 Number = 0; Number < FMenyFlyt::NumTabs; ++Number)
	{
		const EMenyfane Tab = static_cast<EMenyfane>(Number);
		auto IsShown = [this, Tab] { return Owner.IsValid() && Owner->GetFlow().GetTab() == Tab; };
		Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 34.f, 0.f) [ BuildTabLabel(GetTabName(Tab), IsShown, [Tab](AMenyActor& Menu) { Menu.ShowTab(Tab); }) ];
	}
	return Row;
}

TSharedRef<SWidget> SMenyRot::BuildTab(int32 Index, EMenyfane Tab)
{
	const FMenyFigur& Figure = MenyFigurer::All()[Index];
	if (Figure.bUndecided)
	{
		const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(Figure.bPlayable ? GameText::Preview : GameText::ComingSoon, Heading(27.f, 30), Gold()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f) [ Text(GameText::Undecided, Body(18.f), Cream(0.85f)) ];
		if (Figure.bPlayable)
		{
			Column->AddSlot().AutoHeight() [ Text(GameText::BorrowedAttack, Body(18.f), Cream(0.85f)) ];
			Column->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(4.f, 34.f, 0.f, 8.f) [ BuildSelect(Index) ];
		}
		return Column;
	}
	switch (Tab)
	{
	case EMenyfane::Weapon: return BuildWeapons(Index);
	case EMenyfane::Talents: return BuildTalents(Index);
	case EMenyfane::Awakening: return BuildAwakening(Index);
	default: return BuildOverview(Index);
	}
}

TSharedRef<SWidget> SMenyRot::BuildOverview(int32 Index)
{
	const FMenyFigur& Figure = MenyFigurer::All()[Index];
	const EHordeElement Element = MenyFigurer::GetElement(UHordeSelection::Get(Owner.Get()), Index);
	const FLinearColor Tint = MenyFigurer::GetTint(Element);
	const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
	auto AddFact = [&Column](const TCHAR* Label, const FString& Value, const FLinearColor& Color)
	{
		Column->AddSlot().AutoHeight().Padding(0.f, 5.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ SNew(SBox).WidthOverride(130.f) [ Text(Label, Body(17.f), Cream(0.65f)) ] ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ Text(Value, Body(20.f, EWeight::SemiBold), Color) ]
		];
	};
	if (MenyFigurer::GetElements(UHordeSelection::Get(Owner.Get()), Index).Num() > 1)
	{
		Column->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f) [ Text(GameText::Element, Body(17.f), Cream(0.65f)) ];
		Column->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f) [ BuildElements(Index) ];
	}
	else
	{
		AddFact(GameText::Element, MenyFigurer::GetElementName(Element), Tint);
	}
	const FMenyVaapen Weapon = MenyFigurer::GetEquipped(UHordeSelection::Get(Owner.Get()), Index);
	AddFact(GameText::Weapon, Weapon.Id.IsNone() ? FString(GameText::NoWeapon) : Weapon.Name, Cream());

	Column->AddSlot().AutoHeight().Padding(0.f, 24.f, 0.f, 6.f) [ Text(GameText::Abilities, Heading(27.f, 30), Gold()) ];
	for (const FMenyEvne& Ability : MenyFigurer::GetAbilities(UHordeSelection::Get(Owner.Get()), Index))
	{
		Column->AddSlot().AutoHeight().Padding(0.f, 6.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ Text(Ability.Name, Body(21.f, EWeight::SemiBold), Cream(Ability.bReady ? 1.f : 0.8f)) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 2.f, 0.f, 0.f) [ Text(Ability.bReady ? FString() : FString(GameText::InDevelopment), Body(14.f, EWeight::Medium), Gold(0.85f)) ]
		];
	}
	Column->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(4.f, 34.f, 0.f, 8.f)
	[
		BuildSelect(Index)
	];
	return Column;
}

TSharedRef<SWidget> SMenyRot::BuildSelect(int32 Index)
{
	const bool bPlayable = MenyFigurer::All()[Index].bPlayable;
	return SNew(SBox).WidthOverride(320.f).HeightOverride(60.f)
	[
		SNew(SMenyKnapp)
		.Centered(true)
		.Size(20.f)
		.Text_Lambda([this, Index, bPlayable] { return T(!bPlayable ? GameText::ComingSoon : IsSelected(Index) ? GameText::Selected : GameText::Select); })
		.Usable_Lambda([this, Index, bPlayable] { return bPlayable && !IsSelected(Index); })
		.OnPress_Lambda([this] { if (Owner.IsValid()) { Owner->SelectShownFigure(); } })
	];
}

TSharedRef<SWidget> SMenyRot::BuildElements(int32 Index)
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	const EHordeElement Current = MenyFigurer::GetElement(UHordeSelection::Get(Owner.Get()), Index);
	for (const EHordeElement Element : MenyFigurer::GetElements(UHordeSelection::Get(Owner.Get()), Index))
	{
		const bool bCurrent = Element == Current;
		const FString Name = MenyFigurer::GetElementName(Element);
		Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 18.f, 0.f)
		[
			Clickable(
				SNew(SBox).WidthOverride(112.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(SMenyTegning).Size(FVector2D(92.0, 92.0)).Draw([Name, bCurrent, Tint = MenyFigurer::GetTint(Element)](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
						{
							const FVector2f Middle = Geometry.GetLocalSize() * 0.5f;
							if (bCurrent) { DrawDiamondLine(Out, Layer, Geometry, Middle, 44.f, Gold(Fade), 1.6f); }
							DrawElement(Out, Layer + 1, Geometry, Middle, 35.f, Name, Tint.CopyWithNewOpacity((bCurrent ? 1.f : 0.5f) * Fade));
						})
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 0.f)
					[
						Text(Name, Body(17.f, bCurrent ? EWeight::SemiBold : EWeight::Regular), bCurrent ? Gold() : Cream(0.7f))
					]
				],
				[Index, Element](AMenyActor& Menu) { MenyFigurer::SetElement(UHordeSelection::Get(&Menu), Index, Element); })
		];
	}
	return Row;
}

TSharedRef<SWidget> SMenyRot::BuildWeapons(int32 Index)
{
	const TArray<FMenyVaapen> Weapons = MenyFigurer::GetWeapons(UHordeSelection::Get(Owner.Get()), Index);
	if (Weapons.Num() == 0) { return Text(GameText::NoWeapon, Body(20.f), Cream(0.78f)); }
	const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
	for (const FMenyVaapen& Weapon : Weapons)
	{
		const TSharedRef<SHorizontalBox> Facts = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 16.f, 0.f)
			[
				SNew(SMenyTegning).Size(FVector2D(18.0 * Weapon.Rarity, 18.0)).Draw([Count = Weapon.Rarity](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					for (int32 Number = 0; Number < Count; ++Number) { DrawDiamond(Out, Layer, Geometry, FVector2f(9.f + 18.f * Number, 9.f), 6.5f, Gold(Fade)); }
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 16.f, 0.f) [ Text(Weapon.Kind, Body(17.f), Cream(0.78f)) ];
		if (Weapon.bSignature) { Facts->AddSlot().AutoWidth().VAlign(VAlign_Center) [ Text(GameText::Signature, Body(15.f, EWeight::SemiBold), Gold()) ]; }

		const TSharedRef<SHorizontalBox> Stats = SNew(SHorizontalBox);
		auto AddStat = [&Stats](const TCHAR* Label, float Factor)
		{
			Stats->AddSlot().AutoWidth().Padding(0.f, 0.f, 34.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ Text(Label, Body(15.f), Cream(0.65f)) ]
				+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Bonus(Factor), Body(20.f, EWeight::SemiBold), Cream()) ]
			];
		};
		AddStat(GameText::Damage, Weapon.Stats.Damage);
		AddStat(GameText::AttackSpeed, Weapon.Stats.AttackSpeed);
		AddStat(GameText::Area, Weapon.Stats.Area);
		Column->AddSlot().AutoHeight().Padding(-12.f, 0.f, 0.f, 14.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).WidthOverride(540.f).HeightOverride(64.f)
				[
					SNew(SMenyKnapp)
					.Text(T(Weapon.Name))
					.Note(T(Weapon.bEquipped ? GameText::Equipped : GameText::Select))
					.Marked(Weapon.bEquipped)
					.OnPress_Lambda([this, Index, Id = Weapon.Id] { if (Owner.IsValid()) { MenyFigurer::EquipWeapon(UHordeSelection::Get(Owner.Get()), Index, Id); } })
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(14.f, 8.f, 0.f, 0.f) [ Facts ]
			+ SVerticalBox::Slot().AutoHeight().Padding(14.f, 18.f, 0.f, 6.f)
			[
				SNew(SBox).Visibility(Weapon.Passive.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible)
				[
					Text(GameText::PassiveEffect, Heading(22.f, 30), Gold())
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(14.f, 0.f, 0.f, Weapon.Passive.IsEmpty() ? 0.f : 16.f)
			[
				SNew(STextBlock).Text(T(Weapon.Passive)).Font(Body(18.f)).ColorAndOpacity(Cream(0.9f)).WrapTextAt(510.f)
				.Visibility(Weapon.Passive.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(14.f, 0.f, 0.f, 0.f) [ Stats ]
		];
	}
	return Column;
}

TSharedRef<SWidget> SMenyRot::BuildTalents(int32 Index)
{
	const EHordeElement Element = MenyFigurer::GetElement(UHordeSelection::Get(Owner.Get()), Index);
	return SNew(STalentSide)
		.Element(MenyFigurer::GetElementName(Element))
		.Tint(MenyFigurer::GetTint(Element))
		.OnRead_Lambda([this] { return Owner.IsValid() ? Owner->GetTalents() : FTalentVisning(); })
		.OnMark_Lambda([this](int32 Talent) { if (Owner.IsValid()) { Owner->MarkTalent(Talent); } })
		.OnUpgrade_Lambda([this] { if (Owner.IsValid()) { Owner->UpgradeTalent(); } });
}

TSharedRef<SWidget> SMenyRot::BuildAwakening(int32 Index)
{
	const FLinearColor Tint = MenyFigurer::GetTint(MenyFigurer::GetElement(UHordeSelection::Get(Owner.Get()), Index));
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 10.f, 0.f, 26.f)
		[
			// Tomme plasser. Antallet og innholdet er bare foreslaatt, saa siden sier ikke mer enn dette.
			SNew(SMenyTegning).Size(FVector2D(420.0, 96.0)).Draw([Tint](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				constexpr int32 Count = 3;
				constexpr float Radius = 40.f;
				const FVector2f Size = Geometry.GetLocalSize();
				const float Step = (Size.X - 2.f * Radius) / (Count - 1);
				for (int32 Number = 0; Number < Count; ++Number)
				{
					const FVector2f Center(Radius + Step * Number, Size.Y * 0.5f);
					if (Number > 0) { DrawBox(Out, Layer, Geometry, FVector2f(Center.X - Step + Radius + 8.f, Center.Y - 0.75f), FVector2f(Step - 2.f * Radius - 16.f, 1.5f), Gold(0.4f * Fade)); }
					DrawDiamond(Out, Layer, Geometry, Center, Radius, Ink(0.5f * Fade));
					DrawDiamondLine(Out, Layer + 1, Geometry, Center, Radius, Tint.CopyWithNewOpacity(0.7f * Fade), 1.5f);
					DrawDiamondLine(Out, Layer + 1, Geometry, Center, 9.f, Gold(0.6f * Fade), 1.2f);
				}
			})
		]
		+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::AwakeningSoon, Body(17.f), Gold(0.85f)) ];
}

TSharedRef<SWidget> SMenyRot::BuildEntering()
{
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.f, 0.f, 0.f, 420.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(GameText::Survive, Heading(56.f, 100), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f) [ Rule(620.f, true) ]
		];
}

TSharedRef<SWidget> SMenyRot::BuildPaused()
{
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.8f, 0.f, 0.f, 0.45f) ]
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FVector2f Size = Geometry.GetLocalSize();
				if (Owner.IsValid()) { RundeBygg::Draw(RundeTegning::FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade }, Owner->GetResult()); }
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(130.f, 0.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Paused, Heading(54.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 14.f, 0.f, 34.f) [ Rule(500.f, false) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(-12.f, 0.f, 0.f, 0.f) [ BuildList(EMenyside::Paused, 480.f) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f) [ BuildHints(true) ];
}

TSharedRef<SWidget> SMenyRot::BuildResultTabs()
{
	auto IsShown = [this](bool bRun) { return Owner.IsValid() && Owner->GetFlow().IsShowingRun() == bRun; };
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 34.f, 0.f) [ BuildTabLabel(GameText::Summary, [IsShown] { return IsShown(false); }, [](AMenyActor& Menu) { Menu.ShowRun(false); }) ]
		+ SHorizontalBox::Slot().AutoWidth() [ BuildTabLabel(GameText::YourRun, [IsShown] { return IsShown(true); }, [](AMenyActor& Menu) { Menu.ShowRun(true); }) ];
}

TSharedRef<SWidget> SMenyRot::BuildResult()
{
	const TSharedRef<SHorizontalBox> Choices = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < FMenyFlyt::GetChoices(EMenyside::Result).Num(); ++Index)
	{
		Choices->AddSlot().AutoWidth().Padding(0.f, 0.f, 16.f, 0.f) [ BuildChoice(EMenyside::Result, Index, 330.f) ];
	}
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				if (!Owner.IsValid()) { return; }
				if (!Owner->GetFlow().IsShowingRun())
				{
					DrawResult(Out, Layer, Geometry, Fade, Owner->GetResult());
					return;
				}
				const FVector2f Size = Geometry.GetLocalSize();
				const RundeTegning::FPen Pen{ Out, Layer, Geometry, Size.X, Size.Y, Fade };
				DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Ink(0.9f * Fade));
				DrawResultTitle(Pen);
				RundeGraf::Draw(Pen, Owner->GetResult());
			})
		]
		// Til hoeyre for valgene. Over dem staar powerupene og skaden.
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(812.f, 0.f, 0.f, 130.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ BuildIcon(TEXT("starlight_80"), 72.f) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(20.f, 0.f, 16.f, 0.f) [ BuildAmount(Heading(35.f, 20), [](const AMenyActor& Menu) { return GameText::Reward(Menu.GetReward()); }) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ Text(GameText::Starlight, Body(18.f), Gold()) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(812.f, 0.f, 0.f, 94.f) [ BuildSaveWarning() ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(840.f, 92.f, 0.f, 0.f) [ BuildResultTabs() ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(88.f, 0.f, 0.f, 134.f) [ Choices ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(100.f, 0.f, 0.f, 48.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeysTabs, GameText::HintMove) ]
			+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeysOption, GameText::HintTabs) ]
			+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeyEnter, GameText::Select) ]
		];
}

TSharedRef<SWidget> SMenyRot::BuildUpgrade()
{
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.f, 0.f, 0.4f, 0.55f, 0.5f) ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.f, 0.f, 0.f, 30.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(GameText::LevelUpTitle, Heading(60.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f, 0.f, 6.f) [ Rule(560.f, true) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(GameText::ChooseUpgrade, Body(21.f), Cream(0.85f)) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 48.f, 0.f, 0.f) [ SAssignNew(Cards, SBox) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(34.f, 0.f, 0.f, 96.f) // over livmaaleren
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeysTabs, GameText::HintMove) ]
			+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeyEnter, GameText::Select) ]
			+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeysCards, GameText::Select) ]
		];
}

TSharedRef<SWidget> SMenyRot::BuildCards()
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	const TArray<FMenyKort>& Offer = Owner->GetOffer();
	for (int32 Index = 0; Index < Offer.Num(); ++Index)
	{
		Row->AddSlot().AutoWidth().Padding(20.f, 0.f)
		[
			SNew(SMenyKort, Offer[Index])
			.Number(Index + 1)
			.Marked_Lambda([this, Index] { return Owner.IsValid() && Owner->GetFlow().GetMarked() == Index; })
			.OnMark_Lambda([this, Index] { if (Owner.IsValid()) { Owner->Mark(Index); } })
			.OnPress_Lambda([this, Index] { if (Owner.IsValid()) { Owner->PickCard(Index); } })
		];
	}
	return Row;
}

float SMenyRot::GetChestCardShown(int32 Place, int32 Num) const
{
	// Etter at kisten er lukket, blir kortene staaende mens siden toner ut.
	if (!Owner.IsValid() || GetSide() != EMenyside::Chest) { return 1.f; }
	return FMath::Clamp((Owner->GetSideTime() - FChestSim::GetCardTime(Place, Num)) / ChestRules::CardTime, 0.f, 1.f);
}

TSharedRef<SWidget> SMenyRot::BuildChest()
{
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.f, 0.f, 0.4f, 0.72f, 0.4f) ]
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				if (!Owner.IsValid() || Owner->GetChest().Num() == 0) { return; }
				const FVector2f Size = Geometry.GetLocalSize();
				const FVector2f Center(Size.X * 0.5f, Size.Y * 0.5f);
				const int32 Num = Owner->GetChest().Num();
				const float Best = GetChestCardShown(Num / 2, Num);
				const float Time = Owner->GetSideTime();
				// Svakt lys fra kisten foerst, og full styrke i fargen til det beste kortet naar det kommer.
				const float Strength = (0.1f + 0.2f * FMath::InterpEaseOut(0.f, 1.f, Best, 2.f)) * Fade;
				const FLinearColor Tint = FMath::Lerp(Gold(), Rarity(Owner->GetChest()[Num / 2].Stars), Best);
				DrawRays(Out, Layer, Geometry, Center, 980.f * FMath::Clamp(Time / 0.6f, 0.f, 1.f), Time * 0.06f, Tint.CopyWithNewOpacity(Strength));
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Text_Lambda([this] { return Owner.IsValid() ? T(GameText::BossDefeated(Owner->GetChestBoss())) : FText::GetEmpty(); }).Font(Body(25.f, EWeight::Medium)).ColorAndOpacity(Gold())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(GameText::BossChest, Heading(76.f, 40), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 40.f) [ Rule(560.f, true) ]
			// Like hoey uansett antall kort, saa overskriften staar stille.
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ SAssignNew(ChestCards, SBox).HeightOverride(610.f).VAlign(VAlign_Center) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 44.f, 0.f, 0.f)
			[
				SAssignNew(ChestButton, SBox).WidthOverride(340.f).HeightOverride(62.f)
				[
					SNew(SMenyKnapp)
					.Text(T(GameText::Continue))
					.Centered(true)
					.Marked(true)
					.OnPress_Lambda([this] { if (Owner.IsValid()) { Owner->Confirm(); } })
				]
			]
		];
}

TSharedRef<SWidget> SMenyRot::BuildChestCards()
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	const TArray<FMenyKort>& Shown = Owner->GetChest();
	const int32 Num = Shown.Num();
	ChestCardBoxes.Reset();
	for (int32 Place = 0; Place < Num; ++Place)
	{
		// Det beste er stoerst, og kortene blir mindre utover.
		const int32 Out = FMath::Abs(Place - Num / 2);
		const float Scale = Out == 0 ? 1.1f : Out == 1 ? 0.92f : 0.82f;
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f)
		[
			SAssignNew(ChestCardBoxes.AddDefaulted_GetRef(), SBox)
			.RenderTransformPivot(FVector2D(0.5, 0.5))
			.RenderTransform_Lambda([this, Place, Num]() -> TOptional<FSlateRenderTransform>
			{
				const float In = FMath::InterpEaseOut(0.f, 1.f, GetChestCardShown(Place, Num), 3.f);
				return FSlateRenderTransform(FScale2f(0.75f + 0.25f * In), FVector2f(0.f, 60.f * (1.f - In)));
			})
			[
				SNew(SScaleBox).Stretch(EStretch::UserSpecified).UserSpecifiedScale(Scale)
				[
					SNew(SMenyKort, Shown[Place])
					.Number(0)
					.OnPress_Lambda([this] { if (Owner.IsValid()) { Owner->Confirm(); } })
				]
			]
		];
	}
	return Row;
}

TSharedRef<SWidget> SMenyRot::BuildSettings()
{
	const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Settings, Heading(48.f, 60), Cream()) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 12.f, 0.f, 22.f) [ Rule(700.f, false) ];
	for (int32 Index = 0; Index < FMenyInnstillinger::NumRows; ++Index)
	{
		const EMenyinnstilling Row = static_cast<EMenyinnstilling>(Index);
		if (Row == EMenyinnstilling::Master) { Column->AddSlot().AutoHeight().Padding(0.f, 6.f) [ Text(GameText::Audio, Heading(27.f, 30), Gold()) ]; }
		if (Row == EMenyinnstilling::Window) { Column->AddSlot().AutoHeight().Padding(0.f, 26.f, 0.f, 6.f) [ Text(GameText::Display, Heading(27.f, 30), Gold()) ]; }
		Column->AddSlot().AutoHeight().Padding(-12.f, 2.f, 0.f, 2.f) [ BuildSetting(Row) ];
	}
	Column->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(4.f, 30.f, 0.f, 0.f)
	[
		// Beholder plassen, saa siden ikke hopper naar knappen kommer.
		SNew(SBox).WidthOverride(320.f).HeightOverride(60.f)
		.Visibility_Lambda([this] { return Owner.IsValid() && Owner->HasPendingVideo() ? EVisibility::SelfHitTestInvisible : EVisibility::Hidden; })
		[
			SNew(SMenyKnapp)
			.Centered(true)
			.Size(20.f)
			.Text(T(GameText::Apply))
			.OnPress_Lambda([this] { if (Owner.IsValid()) { Owner->ApplyVideo(); } })
		]
	];
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.9f, 0.f, 0.35f, 0.35f) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 84.f, 0.f, 0.f) [ Column ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeysUpDown, GameText::HintMove) ]
			+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeysTabs, GameText::HintChange) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox)
				.Visibility_Lambda([this] { return Owner.IsValid() && Owner->HasPendingVideo() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[ BuildHint(GameText::KeyEnter, GameText::Apply) ]
			]
			+ SHorizontalBox::Slot().AutoWidth() [ Clickable(BuildHint(GameText::KeyEscape, GameText::Back), [](AMenyActor& Menu) { Menu.Back(); }) ]
		];
}

// --- Shoppen ---

bool SMenyRot::IsShopTab(EMenybutikk Tab) const
{
	return Owner.IsValid() && Owner->GetFlow().GetShopTab() == Tab;
}

TSharedRef<SWidget> SMenyRot::BuildIcon(const TCHAR* File, float Size)
{
	TSharedPtr<FSlateBrush>& Brush = Icons.FindOrAdd(File);
	if (!Brush)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Meny/Ikoner") / File + TEXT(".png"));
		Brush = MakeShared<FSlateDynamicImageBrush>(FName(*Path), FVector2f(Size, Size));
	}
	return SNew(SBox).WidthOverride(Size).HeightOverride(Size) [ SNew(SImage).Image(Brush.Get()).Visibility(EVisibility::HitTestInvisible) ];
}

TSharedRef<SWidget> SMenyRot::BuildAmount(const FSlateFontInfo& Font, TFunction<FString(const AMenyActor&)> Value)
{
	const TSharedRef<STextBlock> Number = Text(FString(), Font, Cream());
	Number->SetText(TAttribute<FText>::CreateLambda([this, Value] { return Owner.IsValid() ? T(Value(*Owner)) : FText::GetEmpty(); }));
	return Number;
}

TSharedRef<SWidget> SMenyRot::BuildBalance(bool bNames)
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	auto Add = [this, bNames, &Row](const TCHAR* Icon, const TCHAR* Name, float Left, TFunction<FString(const AMenyActor&)> Value)
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Left, 0.f, 12.f, 0.f) [ BuildIcon(Icon, 44.f) ];
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center) [ BuildAmount(Body(20.f, EWeight::SemiBold), Value) ];
		if (bNames) { Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f) [ Text(Name, Body(16.f), Cream(0.72f)) ]; }
	};
	Add(TEXT("starlight_80"), GameText::Starlight, 0.f, [](const AMenyActor& Menu) { return FString::FormatAsNumber(Menu.GetWallet().Starlight); });
	Add(TEXT("moonglass_80"), GameText::Moonglass, 40.f, [](const AMenyActor& Menu) { return FString::FormatAsNumber(Menu.GetWallet().Moonglass); });
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right) [ Row ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 10.f, 0.f, 0.f) [ BuildSaveWarning() ];
}

TSharedRef<SWidget> SMenyRot::BuildSaveWarning()
{
	const TSharedRef<STextBlock> Warning = Text(GameText::SaveFailed, Body(18.f, EWeight::SemiBold), Gold());
	Warning->SetVisibility(TAttribute<EVisibility>::CreateLambda([this] { return Owner.IsValid() && Owner->HasSaveFailed() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; }));
	return Warning;
}

TSharedRef<SWidget> SMenyRot::BuildShopTabs()
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (const EMenybutikk Tab : { EMenybutikk::Supplies, EMenybutikk::Moonglass })
	{
		Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 50.f, 0.f) [ BuildTabLabel(Tab == EMenybutikk::Supplies ? GameText::Supplies : GameText::Moonglass, [this, Tab] { return IsShopTab(Tab); }, [Tab](AMenyActor& Menu) { Menu.ShowShopTab(Tab); }) ];
	}
	return Row;
}

TSharedRef<SWidget> SMenyRot::BuildSupply(int32 Index)
{
	const FShopItem& Item = FWallet::GetItems()[Index];
	const EShopItem Id = Item.Id;
	auto Symbol = [](const TCHAR* Icon) -> TSharedRef<SWidget>
	{
		return SNew(SMenyTegning).Size(FVector2D(150.0, 150.0)).Draw([Name = FName(Icon)](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			DrawUpgrade(Out, Layer, Geometry, Geometry.GetLocalSize() * 0.5f, 72.f, Name, Gold(Fade));
		});
	};
	TSharedRef<SWidget> Picture = SNullWidget::NullWidget;
	const TCHAR* Name = TEXT("");
	const TCHAR* Description = TEXT("");
	FString Amount;
	switch (Id)
	{
	case EShopItem::BoonPower: Picture = Symbol(TEXT("Power")); Name = GameText::BoonPower; Description = GameText::BoonPowerText; Amount = GameText::OneRun; break;
	case EShopItem::BoonVitality: Picture = Symbol(TEXT("Vitality")); Name = GameText::BoonVitality; Description = GameText::BoonVitalityText; Amount = GameText::OneRun; break;
	case EShopItem::Embers: Picture = BuildIcon(TEXT("embers_320"), 180.f); Name = GameText::Embers; Description = GameText::EmbersText; Amount = GameText::Times(ShopRules::EmbersAmount); break;
	default: Picture = BuildIcon(TEXT("shards_320"), 180.f); Name = GameText::Shard; Description = GameText::ShardText; Amount = GameText::Times(1); break;
	}
	const TSharedRef<SHorizontalBox> Price = SNew(SHorizontalBox);
	if (Item.bReady)
	{
		Price->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f) [ BuildIcon(TEXT("starlight_80"), 44.f) ];
		const TSharedRef<STextBlock> Number = Text(FString::FormatAsNumber(Item.Price), Body(22.f, EWeight::SemiBold), Cream());
		Number->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([this, Id] { return FSlateColor(Cream(Owner.IsValid() && Owner->GetWallet().CanBuy(Id) ? 1.f : 0.5f)); }));
		Price->AddSlot().AutoWidth().VAlign(VAlign_Center) [ Number ];
	}
	else
	{
		Price->AddSlot().AutoWidth().VAlign(VAlign_Center) [ Text(GameText::ComingSoon, Body(18.f, EWeight::Medium), Cream(0.65f)) ];
	}
	return SNew(SMenyVare)
		.Marked_Lambda([this, Index] { return Owner.IsValid() && Owner->GetFlow().GetMarked() == Index; })
		.Usable_Lambda([this, Id] { return Owner.IsValid() && Owner->GetWallet().CanBuy(Id); })
		.Picture() [ Picture ]
		.Name(Name)
		.Amount(Amount)
		.Description(Description)
		.Status_Lambda([this, Id, Cost = Item.Price, bReady = Item.bReady]
		{
			if (!Owner.IsValid()) { return FText::GetEmpty(); }
			const FWallet& Wallet = Owner->GetWallet();
			return T(bReady && Wallet.Starlight < Cost ? FString(GameText::NotEnough) : GameText::Owned(Wallet.GetOwned(Id)));
		})
		.Price() [ Price ]
		.OnMark_Lambda([this, Index] { if (Owner.IsValid()) { Owner->Mark(Index); } })
		.OnPress_Lambda([this, Index] { if (Owner.IsValid()) { Owner->BuyItem(Index); } });
}

TSharedRef<SWidget> SMenyRot::BuildSupplies()
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < FWallet::GetItems().Num(); ++Index)
	{
		Row->AddSlot().AutoWidth().Padding(Index > 0 ? 40.f : 0.f, 0.f, 0.f, 0.f) [ BuildSupply(Index) ];
	}
	return Row;
}

TSharedRef<SWidget> SMenyRot::BuildMoonglass()
{
	auto Frame = [](float Glow) -> TSharedRef<SWidget>
	{
		return SNew(SMenyTegning).Draw([Glow](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			DrawCard(Out, Layer, Geometry, Geometry.GetLocalSize(), Glow, Fade, false);
		});
	};
	auto Arrow = [this](const TCHAR* Sign, int32 Step)
	{
		return Clickable(SNew(SBox).WidthOverride(44.f).HeightOverride(56.f).HAlign(HAlign_Center).VAlign(VAlign_Center) [ Text(Sign, Heading(34.f, 0), Gold()) ],
			[Step](AMenyActor& Menu) { Menu.MoveExchange(Step); });
	};
	auto Chosen = [](const AMenyActor& Menu) { return FString::FormatAsNumber(Menu.GetExchange()); };
	const TSharedRef<SWidget> Exchange = SNew(SBox).WidthOverride(1660.f).HeightOverride(152.f)
	[
		SNew(SOverlay)
		+ SOverlay::Slot() [ Frame(1.f) ]
		+ SOverlay::Slot().VAlign(VAlign_Center).Padding(44.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ BuildIcon(TEXT("moonglass_80"), 72.f) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f) [ SNew(SBox).WidthOverride(170.f) [ BuildAmount(Heading(35.f, 20), Chosen) ] ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 24.f, 0.f)
			[
				SNew(SMenyTegning).Size(FVector2D(72.0, 24.0)).Draw([](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					DrawArrow(Out, Layer, Geometry, FVector2f(2.f, 12.f), 66.f, Gold(Fade));
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ BuildIcon(TEXT("starlight_80"), 76.f) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f, 0.f, 0.f) [ SNew(SBox).WidthOverride(170.f) [ BuildAmount(Heading(35.f, 20), Chosen) ] ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ Arrow(TEXT("\u2039"), -1) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(SMenySkyver)
				.Percent_Lambda([this]
				{
					const int32 Most = Owner.IsValid() ? Owner->GetWallet().Moonglass : 0;
					return Most > 0 ? FMath::RoundToInt32(100.0 * Owner->GetExchange() / Most) : 0;
				})
				.OnChange_Lambda([this](int32 Percent) { if (Owner.IsValid()) { Owner->SetExchangePercent(Percent); } })
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 44.f, 0.f) [ Arrow(TEXT("\u203a"), 1) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(320.f).HeightOverride(60.f)
				[
					SNew(SMenyKnapp)
					.Centered(true)
					.Size(20.f)
					.Text(T(GameText::Exchange))
					.Usable_Lambda([this] { return Owner.IsValid() && Owner->GetExchange() > 0; })
					.OnPress_Lambda([this] { if (Owner.IsValid()) { Owner->ConfirmExchange(); } })
				]
			]
		]
	];

	// Bare til aa se paa. Ingenting her kan kjoepes, og det finnes ingen betaling bak.
	struct FPack { const TCHAR* Icon; int32 Amount; int32 Price; };
	static const FPack Packs[] = { { TEXT("moon_1_320"), 100, 10 }, { TEXT("moon_2_320"), 500, 50 }, { TEXT("moon_3_320"), 1000, 100 }, { TEXT("moon_4_320"), 3000, 300 } };
	const TSharedRef<SHorizontalBox> Shelf = SNew(SHorizontalBox);
	for (const FPack& Pack : Packs)
	{
		Shelf->AddSlot().AutoWidth().Padding(&Pack == Packs ? 0.f : 40.f, 0.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(385.f).HeightOverride(310.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot() [ Frame(0.f) ]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ BuildIcon(Pack.Icon, 165.f) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 8.f) [ Text(FString::FormatAsNumber(Pack.Amount), Heading(33.f, 20), Cream()) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(GameText::Kroner(Pack.Price), Body(18.f, EWeight::Medium), Cream(0.6f)) ]
				]
			]
		];
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f) [ Text(GameText::Exchange, Heading(27.f, 30), Gold()) ]
		+ SVerticalBox::Slot().AutoHeight() [ Exchange ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 34.f, 0.f, 12.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom) [ Text(GameText::GetMoonglass, Heading(27.f, 30), Gold()) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom) [ Text(GameText::NotForSale, Body(18.f), Cream(0.85f)) ]
		]
		+ SVerticalBox::Slot().AutoHeight() [ Shelf ];
}

TSharedRef<SWidget> SMenyRot::BuildShop()
{
	auto Shown = [this](EMenybutikk Tab) { return TAttribute<EVisibility>::CreateLambda([this, Tab] { return IsShopTab(Tab) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; }); };
	auto Hint = [this, Shown](const TCHAR* Key, const TCHAR* Meaning, EMenybutikk Tab) { return SNew(SBox).Visibility(Shown(Tab)) [ BuildHint(Key, Meaning) ]; };
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.5f, 0.f, 0.35f, 0.72f) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 84.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Shop, Heading(48.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 12.f, 0.f, 14.f) [ Rule(820.f, false) ]
			+ SVerticalBox::Slot().AutoHeight() [ BuildShopTabs() ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 100.f, 130.f, 0.f) [ BuildBalance(true) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 340.f, 0.f, 0.f) [ SNew(SBox).Visibility(Shown(EMenybutikk::Supplies)) [ BuildSupplies() ] ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 304.f, 0.f, 0.f) [ SNew(SBox).WidthOverride(1660.f).Visibility(Shown(EMenybutikk::Moonglass)) [ BuildMoonglass() ] ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ Hint(GameText::KeysTabs, GameText::HintMove, EMenybutikk::Supplies) ]
			+ SHorizontalBox::Slot().AutoWidth() [ Hint(GameText::KeysTabs, GameText::HintChange, EMenybutikk::Moonglass) ]
			+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeysOption, GameText::HintTabs) ]
			+ SHorizontalBox::Slot().AutoWidth() [ Hint(GameText::KeyEnter, GameText::Buy, EMenybutikk::Supplies) ]
			+ SHorizontalBox::Slot().AutoWidth() [ Hint(GameText::KeyEnter, GameText::Exchange, EMenybutikk::Moonglass) ]
			+ SHorizontalBox::Slot().AutoWidth() [ Clickable(BuildHint(GameText::KeyEscape, GameText::Back), [](AMenyActor& Menu) { Menu.Back(); }) ]
		];
}

TSharedRef<SWidget> SMenyRot::BuildVersionNumber()
{
	return Text(MenyVersjoner::GetCurrent(), Body(16.f, EWeight::Medium, 40), Cream(0.7f));
}

TSharedRef<SWidget> SMenyRot::BuildVersion(const FMenyVersjon& Version, bool bLast)
{
	const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ Text(Version.Version, Heading(32.f, 20), Gold()) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(18.f, 0.f, 0.f, 0.f) [ Text(Version.Title, Body(24.f, EWeight::SemiBold), Cream()) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 10.f) [ Text(Version.Date, Body(16.f), Cream(0.65f)) ];
	for (const FString& Change : Version.Changes)
	{
		const TSharedRef<STextBlock> Line = Text(Change, Body(20.f), Cream(0.9f));
		Line->SetWrapTextAt(740.f);
		Column->AddSlot().AutoHeight().Padding(0.f, 4.f) [ Line ];
	}
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			// Streken binder versjonene sammen, fra den nyeste ned til den foerste.
			SNew(SMenyTegning).Size(FVector2D(44.0, 40.0)).Draw([bLast](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				constexpr float X = 12.f;
				constexpr float Y = 28.f;
				if (!bLast) { DrawBox(Out, Layer, Geometry, FVector2f(X - 0.75f, Y + 14.f), FVector2f(1.5f, FMath::Max(0.f, Geometry.GetLocalSize().Y - 28.f)), Gold(0.45f * Fade)); }
				DrawDiamond(Out, Layer + 1, Geometry, FVector2f(X, Y), 5.f, Gold(Fade));
				DrawDiamondLine(Out, Layer + 1, Geometry, FVector2f(X, Y), 10.f, Gold(0.8f * Fade), 1.2f);
			})
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 0.f, bLast ? 0.f : 38.f) [ Column ];
}

TSharedRef<SWidget> SMenyRot::BuildUpdates()
{
	SAssignNew(Updates, SScrollBox)
		.ScrollBarThickness(FVector2D(5.0, 5.0))
		.ConsumeMouseWheel(EConsumeMouseWheel::Always);
	const TArray<FMenyVersjon>& Versions = MenyVersjoner::All();
	for (int32 Index = 0; Index < Versions.Num(); ++Index)
	{
		Updates->AddSlot() [ BuildVersion(Versions[Index], Index == Versions.Num() - 1) ];
	}
	if (Versions.Num() == 0) { Updates->AddSlot() [ Text(GameText::NoUpdates, Body(20.f), Cream(0.78f)) ]; }
	return SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.9f, 0.f, 0.35f, 0.35f) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 84.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Updates, Heading(48.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 12.f, 0.f, 26.f) [ Rule(700.f, false) ]
			+ SVerticalBox::Slot().AutoHeight() [ SNew(SBox).WidthOverride(840.f).MaxDesiredHeight(740.f) [ Updates.ToSharedRef() ] ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ BuildHint(GameText::KeysUpDown, GameText::HintScroll) ]
			+ SHorizontalBox::Slot().AutoWidth() [ Clickable(BuildHint(GameText::KeyEscape, GameText::Back), [](AMenyActor& Menu) { Menu.Back(); }) ]
		];
}

TSharedRef<SWidget> SMenyRot::BuildSetting(EMenyinnstilling Row)
{
	static const TCHAR* const Labels[FMenyInnstillinger::NumRows] = { GameText::MasterVolume, GameText::MusicVolume, GameText::EffectsVolume, GameText::WindowMode, GameText::Resolution, GameText::Quality, GameText::VSync, GameText::FrameLimit, GameText::DamageNumbers };
	const int32 Index = static_cast<int32>(Row);
	auto IsUsable = [this, Row] { return Owner.IsValid() && Owner->GetSettings().IsEnabled(Row); };
	const TSharedRef<STextBlock> Value = Text(FString(), Body(20.f, EWeight::Medium), Cream());
	Value->SetText(TAttribute<FText>::CreateLambda([this, Row] { return Owner.IsValid() ? T(Owner->GetSettings().GetValue(Row)) : FText::GetEmpty(); }));
	Value->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([IsUsable] { return FSlateColor(Cream(IsUsable() ? 1.f : 0.5f)); }));

	const TSharedRef<SHorizontalBox> Control = SNew(SHorizontalBox);
	if (FMenyInnstillinger::IsVolume(Row))
	{
		Control->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SMenySkyver)
			.Percent_Lambda([this, Row] { return Owner.IsValid() ? Owner->GetSettings().GetVolume(Row) : 0; })
			.OnChange_Lambda([this, Row, Index](int32 Percent) { if (Owner.IsValid()) { Owner->Mark(Index); Owner->SetVolume(Row, Percent); } })
		];
		Control->AddSlot().AutoWidth().VAlign(VAlign_Center) [ SNew(SBox).WidthOverride(80.f).HAlign(HAlign_Right) [ Value ] ];
	}
	else
	{
		auto Arrow = [this, Row, Index, IsUsable](const TCHAR* Sign, int32 Step)
		{
			const TSharedRef<STextBlock> Glyph = Text(Sign, Heading(34.f, 0), Gold());
			Glyph->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([IsUsable] { return FSlateColor(Gold(IsUsable() ? 1.f : 0.25f)); }));
			return Clickable(SNew(SBox).WidthOverride(44.f).HeightOverride(48.f).HAlign(HAlign_Center).VAlign(VAlign_Center) [ Glyph ],
				[Row, Index, Step](AMenyActor& Menu) { Menu.Mark(Index); Menu.ChangeSetting(Row, Step); });
		};
		Control->AddSlot().AutoWidth().VAlign(VAlign_Center) [ Arrow(TEXT("\u2039"), -1) ];
		Control->AddSlot().AutoWidth().VAlign(VAlign_Center) [ SNew(SBox).WidthOverride(262.f).HAlign(HAlign_Center) [ Value ] ];
		Control->AddSlot().AutoWidth().VAlign(VAlign_Center) [ Arrow(TEXT("\u203a"), 1) ];
	}
	return SNew(SBox).WidthOverride(800.f).HeightOverride(56.f)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyKnapp)
			.Size(22.f)
			.Text(T(Labels[Index]))
			.Marked_Lambda([this, Index] { return Owner.IsValid() && Owner->GetFlow().GetMarked() == Index; })
			.OnMark_Lambda([this, Index] { if (Owner.IsValid()) { Owner->Mark(Index); } })
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0.f, 0.f, 20.f, 0.f) [ Control ]
	];
}
