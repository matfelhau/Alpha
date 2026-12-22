#include "SSummonSide.h"

#include "../GameText.h"
#include "../HordeRoster.h"
#include "../Shop/HordeProgress.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RundeVisning.h"
#include "ValutaDeler.h"

using namespace MenyStil;
using namespace RundeTegning;

/** Eget navnerom, saa korte navn ikke kolliderer naar Unreal bygger flere filer sammen. */
namespace SummonTegning
{
	constexpr float Left = 100.f;
	constexpr float Column = 580.f;
	constexpr float PanelWidth = 860.f;
	constexpr float HoldSeconds = 0.4f;
	/** Midten av figuren paa skjermen. */
	constexpr float FigureX = 0.66f;

	/** Navn, farge og tekst til det som vises stort. */
	struct FSubject
	{
		FString Name;
		FString Line;
		/** Tom for vaapen. */
		FString Element;
		FLinearColor Tint = Gold();
	};

	FString GetName(FName Id)
	{
		if (const FHordeCharacter* Character = UHordeRoster::Get().Find(Id)) { return Character->Name; }
		const FHordeWeapon* Weapon = UHordeRoster::Get().FindWeapon(Id);
		return Weapon ? Weapon->Name : FString();
	}

	FString GetShortName(FName Id)
	{
		const FString Name = GetName(Id);
		FString First;
		return UHordeRoster::Get().Find(Id) && Name.Split(TEXT(" "), &First, nullptr) ? First : Name;
	}

	FSubject GetSubject(const AMenyActor* Menu, FName Id)
	{
		FSubject Subject;
		Subject.Name = GetName(Id);
		const FHordeWeapon* Weapon = UHordeRoster::Get().FindWeapon(Id);
		const FName Figure = Weapon ? Weapon->SignatureOf : Id;
		const int32 Index = MenyFigurer::All().IndexOfByPredicate([Figure](const FMenyFigur& Entry) { return Entry.Id == Figure; });
		if (Index != INDEX_NONE)
		{
			const EHordeElement Element = MenyFigurer::GetElement(UHordeSelection::Get(Menu), Index);
			Subject.Tint = MenyFigurer::GetTint(Element);
			if (!Weapon)
			{
				Subject.Element = MenyFigurer::GetElementName(Element);
				Subject.Line = MenyFigurer::All()[Index].Tagline;
			}
			else { Subject.Line = GameText::SignatureOf(GetName(Figure)); }
		}
		else if (Weapon)
		{
			Subject.Tint = Rarity(Weapon->Rarity);
			Subject.Line = MenyFigurer::GetWeaponKind(Weapon->Hold);
		}
		return Subject;
	}

	void Frame(const FPen& Pen, const FVector2f& Place, const FVector2f& Size, const FLinearColor& Tint, float Thick)
	{
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, FVector2f(Size.X, Thick), Tint);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place + FVector2f(0.f, Size.Y - Thick), FVector2f(Size.X, Thick), Tint);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, FVector2f(Thick, Size.Y), Tint);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place + FVector2f(Size.X - Thick, 0.f), FVector2f(Thick, Size.Y), Tint);
	}

	void Line(const FPen& Pen, float X, float Y, float Width)
	{
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X + 7.f, Y), 6.f, Gold(Pen.Fade));
		DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X + 22.f, Y - 0.75f), FVector2f(Width - 22.f, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
	}

	void Stars(const FPen& Pen, int32 Count, float X, float Y, float Radius, const FLinearColor& Tint)
	{
		for (int32 Star = 0; Star < Count; ++Star) { DrawStar(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(X + Radius * (1.f + 2.7f * Star), Y), Radius, Tint); }
	}

	/** Moerkt til venstre og nederst, saa teksten kan leses, og aapent rundt figuren. */
	void Veil(const FPen& Pen, const FLinearColor& Tint)
	{
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.28f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(700.f, Pen.H), Ink(0.72f * Pen.Fade));
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(700.f, 0.f), FVector2f(420.f, Pen.H), Ink(0.72f * Pen.Fade), Ink(0.f), true);
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Pen.W - 520.f, 0.f), FVector2f(520.f, Pen.H), Tint.CopyWithNewOpacity(0.f), Tint.CopyWithNewOpacity(0.28f * Pen.Fade), true);
		DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, Pen.H - 330.f), FVector2f(Pen.W, 330.f), Ink(0.f), Ink(0.92f * Pen.Fade), false);
		// Bare hjoernene paa hver side, saa rammen ikke gaar over figuren.
		const float Middle = Pen.W * FigureX;
		for (const float Side : { -1.f, 1.f })
		{
			Stroke(Pen, { FVector2f(Middle + Side * 330.f, 290.f), FVector2f(Middle + Side * 440.f, 430.f), FVector2f(Middle + Side * 330.f, 570.f) }, Tint.CopyWithNewOpacity(0.7f * Pen.Fade), 2.f);
			DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Middle + Side * 440.f, 430.f), 9.f, Gold(Pen.Fade));
		}
	}

	float Hint(const FPen& Pen, const TCHAR* Key, const TCHAR* Meaning, float X, float Y)
	{
		const float Wide = Put(Pen, Key, Body(15.f, EWeight::SemiBold, 40), X, Y, EAlign::Left, Gold());
		return X + Wide + 9.f + Put(Pen, Meaning, Body(15.f), X + Wide + 9.f, Y, EAlign::Left, Cream(0.85f)) + 34.f;
	}

	FPen Above(const FPen& Pen, int32 Layers) { return FPen{ Pen.Out, Pen.Layer + Layers, Pen.Geometry, Pen.W, Pen.H, Pen.Fade }; }
}

void SSummonSide::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	using namespace SummonTegning;
	Owner = InOwner;
	Pool = FSummonPool::FromRoster(UHordeRoster::Get());
	SetCanTick(true);
}

// --- Trekkene ---

const FWallet& SSummonSide::GetWallet() const
{
	static const FWallet Empty;
	const UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
	return Progress ? Progress->GetWallet() : Empty;
}

const FSummonBook& SSummonSide::GetBook() const
{
	static const FSummonBook Empty;
	const UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
	return Progress ? Progress->GetSummons() : Empty;
}

bool SSummonSide::HasSaveFailed() const
{
	const UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
	return Progress && Progress->HasSaveFailed();
}

void SSummonSide::PickTarget(int32 Index)
{
	const TArray<FName>& Targets = Pool.GetTargets(Flow.GetBanner());
	UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
	const bool bWeapon = Flow.GetBanner() == ESummonBanner::Weapons;
	// Et klikk paa den som alt er valgt, gjoer den til det spilleren sparer til.
	if (!Progress || !Targets.IsValidIndex(Index) || (Targets[Index] == GetBook().GetTarget(Pool, Flow.GetBanner()) && GetBook().bSavingForWeapon == bWeapon)) { return; }
	Progress->SetSummonTarget(Flow.GetBanner(), Targets[Index]);
}

void SSummonSide::MoveTarget(int32 Step)
{
	const TArray<FName>& Targets = Pool.GetTargets(Flow.GetBanner());
	if (Flow.IsRevealing() || Flow.GetPanel() != ESummonPanel::None || Targets.Num() == 0) { return; }
	const int32 Now = Targets.IndexOfByKey(GetBook().GetTarget(Pool, Flow.GetBanner()));
	PickTarget((Now + Step + Targets.Num()) % Targets.Num());
}

void SSummonSide::ExchangeForPull()
{
	if (UHordeProgress* Progress = UHordeProgress::Get(Owner.Get())) { Progress->Exchange(SummonRules::Price); }
}

void SSummonSide::Confirm()
{
	if (Flow.IsRevealing()) { Flow.Next(); return; }
	if (CloseTop()) { return; }
	const int32 Count = FSummonFlyt::GetCount(Flow.GetMarked());
	if (GetWallet().Starlight < GetBook().GetPrice(Flow.GetBanner(), Count)) { Flow.Toggle(ESummonPanel::Starlight); return; }
	if (UHordeProgress* Progress = UHordeProgress::Get(Owner.Get())) { Flow.Start(Progress->Summon(Flow.GetBanner(), Count)); }
}

bool SSummonSide::CloseTop()
{
	if (Flow.IsRevealing()) { Flow.Skip(); return true; }
	if (Flow.GetPanel() == ESummonPanel::None) { return false; }
	Flow.Toggle(Flow.GetPanel());
	return true;
}

FMenyUtsnitt SSummonSide::GetView() const
{
	FMenyUtsnitt View;
	View.Shot = FVector(520.0, 0.32, 116.0);
	if (!Flow.IsRevealing()) { View.Subject = GetBook().GetTarget(Pool, Flow.GetBanner()); }
	else if (!Flow.IsAtGate() && Flow.GetFocus() != INDEX_NONE) { View.Subject = Flow.GetResults()[Flow.GetFocus()].Id; }
	const FHordeWeapon* Weapon = UHordeRoster::Get().FindWeapon(View.Subject);
	View.bEmpty = Weapon ? !UHordeRoster::HasWeaponModel(*Weapon) : !UHordeRoster::Get().Find(View.Subject);
	return View;
}

void SSummonSide::ShowSample(float Seconds)
{
	TArray<FSummonResult> Results;
	Results.SetNum(10);
	for (FSummonResult& Entry : Results) { Entry.Shards = SummonRules::ShardsPerPrize; }
	for (const int32 Index : { 1, 4 })
	{
		Results[Index].Prize = ESummonPrize::Boon;
		Results[Index].bVitality = Index == 4;
		Results[Index].Shards = 0;
	}
	auto Set = [&Results](int32 Index, ESummonPrize Prize, int32 Stars, FName Id)
	{
		Results[Index].Prize = Prize;
		Results[Index].Stars = Stars;
		Results[Index].Id = Id;
		Results[Index].Shards = 0;
		Results[Index].bNew = true;
	};
	if (Pool.FourStars.Num() > 0) { Set(2, ESummonPrize::Weapon, 4, Pool.FourStars[0]); }
	if (Pool.Characters.Num() > 0) { Set(7, ESummonPrize::Character, 5, Pool.Characters[0]); }
	Flow.Start(Results);
	for (float Time = 0.f; Time < Seconds; Time += 0.1f) { Flow.Tick(0.1f); }
}

// --- Taster og mus ---

FReply SSummonSide::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	const bool bConfirm = Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom;
	if (Event.IsRepeat())
	{
		if (bConfirm) { Flow.SkipGate(); }
		return FReply::Handled();
	}
	if (bConfirm) { Confirm(); return FReply::Handled(); }
	if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right) { return CloseTop() ? FReply::Handled() : FReply::Unhandled(); }
	if (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up
		|| Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
	{
		if (Flow.GetPanel() == ESummonPanel::None) { Flow.Mark(1 - Flow.GetMarked()); }
		return FReply::Handled();
	}
	if (Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) { MoveTarget(-1); return FReply::Handled(); }
	if (Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) { MoveTarget(1); return FReply::Handled(); }
	if (Key == EKeys::Q || Key == EKeys::E || Key == EKeys::Gamepad_LeftShoulder || Key == EKeys::Gamepad_RightShoulder) { Flow.MoveBanner(); return FReply::Handled(); }
	if (Key == EKeys::F || Key == EKeys::Gamepad_FaceButton_Left) { Flow.Toggle(ESummonPanel::Details); return FReply::Handled(); }
	if (Key == EKeys::H || Key == EKeys::Gamepad_FaceButton_Top) { Flow.Toggle(ESummonPanel::History); return FReply::Handled(); }
	return FReply::Unhandled();
}

TArray<SSummonSide::FButton> SSummonSide::GetButtons(const FVector2f& Size) const
{
	using namespace SummonTegning;
	TArray<FButton> Buttons;
	if (Flow.IsRevealing()) { return Buttons; }
	if (Flow.GetPanel() != ESummonPanel::None)
	{
		// Panelet ligger over alt annet. Et klikk utenfor det lukker det ogsaa.
		if (Flow.GetPanel() == ESummonPanel::Starlight && GetWallet().Moonglass >= SummonRules::Price) { Buttons.Add({ EButton::Exchange, 0, FVector2f(Size.X - 290.f, 374.f), FVector2f(190.f, 48.f) }); }
		Buttons.Add({ EButton::ClosePanel, 0, FVector2f(Size.X - PanelWidth + 70.f, Size.Y - 78.f), FVector2f(140.f, 46.f) });
		Buttons.Add({ EButton::ClosePanel, 1, FVector2f::ZeroVector, FVector2f(Size.X - PanelWidth, Size.Y) });
		return Buttons;
	}
	Buttons.Add({ EButton::Banner, 0, FVector2f(Left, 176.f), FVector2f(140.f, 48.f) });
	Buttons.Add({ EButton::Banner, 1, FVector2f(Left + 180.f, 176.f), FVector2f(120.f, 48.f) });
	const int32 Targets = Pool.GetTargets(Flow.GetBanner()).Num();
	// Blir det mange, krymper de saa alle faar plass.
	const float Step = FMath::Min(176.f, 700.f / FMath::Max(Targets, 1));
	for (int32 Index = 0; Index < Targets; ++Index) { Buttons.Add({ EButton::Target, Index, FVector2f(Size.X - 250.f, 250.f + Step * Index), FVector2f(150.f, Step - 18.f) }); }
	for (int32 Index = 0; Index < 2; ++Index) { Buttons.Add({ EButton::Pull, Index, FVector2f(Left, Size.Y - 254.f + 82.f * Index), FVector2f(Column, 70.f) }); }
	Buttons.Add({ EButton::Details, 0, FVector2f(Size.X - 330.f, Size.Y - 77.f), FVector2f(106.f, 46.f) });
	Buttons.Add({ EButton::History, 0, FVector2f(Size.X - 208.f, Size.Y - 77.f), FVector2f(108.f, 46.f) });
	Buttons.Add({ EButton::Back, 0, FVector2f(Left + 800.f, Size.Y - 77.f), FVector2f(110.f, 46.f) });
	return Buttons;
}

const SSummonSide::FButton* SSummonSide::Find(const TArray<FButton>& Buttons, const FVector2f& Place)
{
	using namespace SummonTegning;
	return Buttons.FindByPredicate([&Place](const FButton& Button)
	{
		const FVector2f Inside = Place - Button.Place;
		return Inside.X >= 0.f && Inside.Y >= 0.f && Inside.X <= Button.Size.X && Inside.Y <= Button.Size.Y;
	});
}

FVector2f SSummonSide::ToLocal(const FGeometry& Geometry, const FPointerEvent& Event)
{
	using namespace SummonTegning;
	return FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
}

void SSummonSide::Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds)
{
	using namespace SummonTegning;
	SLeafWidget::Tick(Geometry, Time, DeltaSeconds);
	// Et hakk i bildet skal ikke hoppe over lyset.
	Flow.Tick(FMath::Min(DeltaSeconds, 0.1f));
	if (!Owner.IsValid() || !Flow.IsAtGate()) { bHolding = false; }
	HoldTime = bHolding ? HoldTime + DeltaSeconds : 0.f;
	if (HoldTime >= HoldSeconds) { Flow.SkipGate(); }
}

FReply SSummonSide::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	using namespace SummonTegning;
	// Bare ekte bevegelse markerer, saa en musepeker som ligger stille ikke tar over for tastene.
	if (Owner.IsValid() && !Event.GetCursorDelta().IsNearlyZero())
	{
		const TArray<FButton> Buttons = GetButtons(FVector2f(Geometry.GetLocalSize()));
		const FButton* Button = Find(Buttons, ToLocal(Geometry, Event));
		if (Button && Button->Kind == EButton::Pull) { Flow.Mark(Button->Index); }
	}
	return FReply::Unhandled();
}

FReply SSummonSide::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	using namespace SummonTegning;
	// SMenyRot tar imot klikket etterpaa, saa menyen beholder tastaturet.
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Owner.IsValid()) { return FReply::Unhandled(); }
	if (Flow.IsAtGate()) { bHolding = true; return FReply::Unhandled(); }
	if (Flow.IsRevealing()) { Confirm(); return FReply::Unhandled(); }
	const TArray<FButton> Buttons = GetButtons(FVector2f(Geometry.GetLocalSize()));
	const FButton* Button = Find(Buttons, ToLocal(Geometry, Event));
	if (!Button) { return FReply::Unhandled(); }
	switch (Button->Kind)
	{
	case EButton::Banner: Flow.ShowBanner(Button->Index == 0 ? ESummonBanner::Characters : ESummonBanner::Weapons); break;
	case EButton::Target: PickTarget(Button->Index); break;
	case EButton::Pull: Flow.Mark(Button->Index); Confirm(); break;
	case EButton::Details: Flow.Toggle(ESummonPanel::Details); break;
	case EButton::History: Flow.Toggle(ESummonPanel::History); break;
	case EButton::Exchange: ExchangeForPull(); break;
	default: if (!CloseTop()) { Owner->Back(); } break;
	}
	return FReply::Unhandled();
}

FReply SSummonSide::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	using namespace SummonTegning;
	bHolding = false;
	return FReply::Unhandled();
}

FCursorReply SSummonSide::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	using namespace SummonTegning;
	if (!Owner.IsValid()) { return FCursorReply::Unhandled(); }
	const TArray<FButton> Buttons = GetButtons(FVector2f(Geometry.GetLocalSize()));
	return Find(Buttons, ToLocal(Geometry, Event)) ? FCursorReply::Cursor(EMouseCursor::Hand) : FCursorReply::Unhandled();
}

// --- Tegningen ---

int32 SSummonSide::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	using namespace SummonTegning;
	if (!Owner.IsValid()) { return Layer; }
	const FVector2f Size = FVector2f(Geometry.GetLocalSize());
	const FPen Pen{ Out, Layer, Geometry, Size.X, Size.Y, Style.GetColorAndOpacityTint().A };
	if (Flow.IsAtGate()) { DrawGate(Pen); }
	else if (Flow.IsRevealing()) { DrawReveal(Pen); }
	else
	{
		DrawPage(Pen);
		if (Flow.GetPanel() != ESummonPanel::None) { DrawPanel(Above(Pen, 8)); }
	}
	return Layer + 16;
}

void SSummonSide::DrawPicture(const FPen& Pen, const TCHAR* File, const FVector2f& Center, float Size) const
{
	using namespace SummonTegning;
	TSharedPtr<FSlateBrush>& Brush = Pictures.FindOrAdd(File);
	if (!Brush) { Brush = ValutaDeler::GetBrush(File); }
	const FVector2f Side(Size, Size);
	FSlateDrawElement::MakeBox(Pen.Out, Pen.Layer + 3, Pen.Geometry.ToPaintGeometry(Side, FSlateLayoutTransform(Center - Side * 0.5f)), Brush.Get(), ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Pen.Fade));
}

void SSummonSide::DrawPage(const FPen& Pen) const
{
	using namespace SummonTegning;
	const FSummonBook& Book = GetBook();
	const ESummonBanner Banner = Flow.GetBanner();
	const bool bCharacters = Banner == ESummonBanner::Characters;
	const FName Target = Book.GetTarget(Pool, Banner);
	const FSubject Subject = GetSubject(Owner.Get(), Target);
	Veil(Pen, Subject.Tint);

	Put(Pen, GameText::Summon, Heading(51.f, 40), Left - 2.f, 92.f, EAlign::Left, Cream());
	Line(Pen, Left, 156.f, Column);
	const float Wide = Put(Pen, FString::FormatAsNumber(GetWallet().Starlight), Body(21.f, EWeight::SemiBold), Pen.W - 206.f, 80.f, EAlign::Right, Cream());
	Put(Pen, GameText::Starlight, Body(16.f), Pen.W - 194.f, 80.f, EAlign::Left, Cream(0.85f));
	DrawPicture(Pen, TEXT("starlight_80"), FVector2f(Pen.W - 240.f - Wide, 80.f), 44.f);
	if (HasSaveFailed()) { Put(Pen, GameText::SaveFailed, Body(18.f, EWeight::SemiBold), Pen.W - 100.f, 128.f, EAlign::Right, Gold()); }

	// Stjerner, navn og det han eller hun er kjent for.
	Stars(Pen, 5, Left, 292.f, 17.f, Gold(Pen.Fade));
	const int32* Owned = (bCharacters ? Book.Characters : Book.Weapons).Find(Target);
	if (Owned) { Put(Pen, GameText::OwnedMark, Body(15.f), Left + 256.f, 293.f, EAlign::Left, Cream(0.8f)); }
	FString First = Subject.Name;
	FString Last;
	const bool bTwo = bCharacters && Subject.Name.Split(TEXT(" "), &First, &Last);
	float Y = bTwo ? 376.f : 420.f;
	Put(Pen, First, Heading(bCharacters ? 82.f : 66.f, 10), Left - 4.f, Y, EAlign::Left, Cream());
	if (bTwo)
	{
		Y += 114.f;
		Put(Pen, Last, Heading(82.f, 10), Left - 4.f, Y, EAlign::Left, Cream());
	}
	Y += 92.f;
	float X = Left;
	if (!Subject.Element.IsEmpty())
	{
		DrawElement(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left + 27.f, Y), 27.f, Subject.Element, Subject.Tint.CopyWithNewOpacity(Pen.Fade));
		X += 70.f;
		X += Put(Pen, Subject.Element, Heading(22.5f, 20), X, Y, EAlign::Left, Subject.Tint) + 26.f;
	}
	Put(Pen, Subject.Line, Body(17.25f), X, Y, EAlign::Left, Cream());

	auto Gauge = [&](const TCHAR* Label, int32 Rest, int32 Most, const FLinearColor& Tint, float At)
	{
		Put(Pen, Label, Body(17.25f), Left, At, EAlign::Left, Cream());
		Put(Pen, FString::FromInt(Rest), Heading(28.5f, 0), Left + Column, At - 4.f, EAlign::Right, Tint);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left, At + 24.f), FVector2f(Column, 4.f), Cream(0.17f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, At + 24.f), FVector2f(Column * (Most - Rest) / Most, 4.f), Tint.CopyWithNewOpacity(Pen.Fade));
	};
	Gauge(GameText::FourStarWithin, Book.GetPullsToFour(Banner), SummonRules::FourBy, Rarity(4), Pen.H - 402.f);
	Gauge(bCharacters ? GameText::FiveStarWithin : GameText::PickWithin, Book.GetPullsToFive(Banner), bCharacters ? SummonRules::CharacterFiveBy : SummonRules::WeaponFiveBy, Gold(), Pen.H - 324.f);

	ValutaDeler::DrawSaving(Pen, Owner.Get(), Pen.W * FigureX - 230.f, Pen.H - 200.f, 460.f);

	Put(Pen, GameText::YourPick, Heading(18.f, 20), Pen.W - 175.f, 222.f, EAlign::Center, Gold());
	for (const FButton& Button : GetButtons(FVector2f(Pen.W, Pen.H)))
	{
		const FVector2f Middle = Button.Place + Button.Size * 0.5f;
		switch (Button.Kind)
		{
		case EButton::Banner:
		{
			const bool bShown = (Button.Index == 0) == bCharacters;
			Put(Pen, Button.Index == 0 ? GameText::Characters : GameText::Weapons, Body(19.5f, EWeight::Medium), Middle.X, Middle.Y - 4.f, EAlign::Center, bShown ? Gold() : Cream(0.7f));
			if (!bShown) { break; }
			const float Under = Button.Place.Y + Button.Size.Y;
			DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Button.Place.X, Under), FVector2f(Button.Size.X, 1.5f), Gold(0.7f * Pen.Fade));
			DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Middle.X, Under + 0.75f), 5.f, Gold(Pen.Fade));
			break;
		}
		case EButton::Target:
		{
			const FName Id = Pool.GetTargets(Banner)[Button.Index];
			const bool bPicked = Id == Target;
			const FSubject Other = GetSubject(Owner.Get(), Id);
			DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Button.Place, Button.Size, Ink(0.8f * Pen.Fade));
			DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, Button.Place, Button.Size, Other.Tint.CopyWithNewOpacity((bPicked ? 0.45f : 0.2f) * Pen.Fade), Other.Tint.CopyWithNewOpacity(0.f), false);
			Frame(Pen, Button.Place, Button.Size, Gold((bPicked ? 1.f : 0.35f) * Pen.Fade), bPicked ? 2.5f : 1.5f);
			const FVector2f Sign(Middle.X, Button.Place.Y + (Button.Size.Y - 34.f) * 0.5f);
			const float Radius = FMath::Min(42.f, (Button.Size.Y - 50.f) * 0.5f);
			if (Radius > 8.f)
			{
				if (bCharacters) { DrawElement(Pen.Out, Pen.Layer + 1, Pen.Geometry, Sign, Radius, Other.Element, Other.Tint.CopyWithNewOpacity(Pen.Fade)); }
				else { DrawUpgrade(Pen.Out, Pen.Layer + 1, Pen.Geometry, Sign, Radius, TEXT("Power"), Other.Tint.CopyWithNewOpacity(Pen.Fade)); }
			}
			Put(Pen, GetShortName(Id), Body(13.5f, bPicked ? EWeight::SemiBold : EWeight::Regular), Middle.X, Button.Place.Y + Button.Size.Y - 19.f, EAlign::Center, bPicked ? Gold() : Cream());
			break;
		}
		case EButton::Pull: DrawPull(Pen, Button); break;
		case EButton::Details:
		case EButton::History:
			DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Button.Place, Button.Size, Ink(0.75f * Pen.Fade));
			Frame(Pen, Button.Place, Button.Size, Gold(0.4f * Pen.Fade), 1.5f);
			Put(Pen, Button.Kind == EButton::Details ? GameText::Details : GameText::History, Body(15.75f), Middle.X, Middle.Y, EAlign::Center, Cream());
			break;
		case EButton::Back: Hint(Pen, GameText::KeyEscape, GameText::Back, Button.Place.X + 10.f, Middle.Y); break;
		default: break;
		}
	}

	float At = Left;
	const float Bottom = Pen.H - 54.f;
	At = Hint(Pen, GameText::KeysTabs, GameText::YourPick, At, Bottom);
	At = Hint(Pen, GameText::KeysOption, GameText::HintTabs, At, Bottom);
	At = Hint(Pen, GameText::KeysUpDown, GameText::HintMove, At, Bottom);
	At = Hint(Pen, GameText::KeyEnter, GameText::Select, At, Bottom);
	At = Hint(Pen, TEXT("F"), GameText::Details, At, Bottom);
	Hint(Pen, TEXT("H"), GameText::History, At, Bottom);
}

void SSummonSide::DrawPull(const FPen& Pen, const FButton& Button) const
{
	using namespace SummonTegning;
	const ESummonBanner Banner = Flow.GetBanner();
	const int32 Count = FSummonFlyt::GetCount(Button.Index);
	const int32 Price = GetBook().GetPrice(Banner, Count);
	const bool bEnough = GetWallet().Starlight >= Price;
	const bool bMarked = Flow.GetMarked() == Button.Index;
	const float Middle = Button.Place.Y + Button.Size.Y * 0.5f;
	const float End = Button.Place.X + Button.Size.X - 26.f;
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Button.Place, Button.Size, Ink(0.8f * Pen.Fade));
	if (bMarked && bEnough) { DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, Button.Place, Button.Size, Gold(0.5f * Pen.Fade), Gold(0.14f * Pen.Fade), true); }
	Frame(Pen, Button.Place, Button.Size, Gold((bMarked ? (bEnough ? 1.f : 0.6f) : 0.35f) * Pen.Fade), 1.5f);
	if (bMarked) { DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Button.Place.X, Middle), 9.f, Gold(Pen.Fade)); }
	Put(Pen, GameText::SummonTimes(Count), Heading(25.5f, 20), Button.Place.X + 32.f, Middle, EAlign::Left, !bEnough ? Cream(0.42f) : bMarked ? Gold() : Cream());
	if (!bEnough) { Put(Pen, GameText::GetStarlight, Body(16.5f, EWeight::SemiBold), End, Middle, EAlign::Right, Gold()); return; }
	if (Price == 0) { Put(Pen, GameText::Free, Body(19.5f, EWeight::SemiBold), End, Middle, EAlign::Right, Gold()); return; }
	const float Wide = Put(Pen, FString::FormatAsNumber(Price), Body(19.5f, EWeight::SemiBold), End, Middle, EAlign::Right, Cream());
	DrawPicture(Pen, TEXT("starlight_80"), FVector2f(End - Wide - 28.f, Middle), 34.f);
}

void SSummonSide::DrawPanel(const FPen& Pen) const
{
	using namespace SummonTegning;
	const FSummonBook& Book = GetBook();
	const ESummonBanner Banner = Flow.GetBanner();
	const bool bCharacters = Banner == ESummonBanner::Characters;
	const float Edge = Pen.W - PanelWidth;
	const float X = Edge + 70.f;
	const float End = Pen.W - 100.f;
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Edge, Pen.H), Ink(0.55f * Pen.Fade));
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Edge, 0.f), FVector2f(PanelWidth, Pen.H), Ink(0.97f * Pen.Fade));
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Edge, 0.f), FVector2f(1.5f, Pen.H), Gold(0.5f * Pen.Fade));
	auto Title = [&](const TCHAR* Name, const FString& Below)
	{
		Put(Pen, Name, Heading(42.f, 30), X, 94.f, EAlign::Left, Cream());
		Line(Pen, X, 146.f, End - X);
		Put(Pen, Below, Body(16.5f), X, 184.f, EAlign::Left, Cream(0.88f));
	};
	auto Row = [&](float Y, const FString& Name, const FString& Value, const FLinearColor& Tint, int32 Rank)
	{
		if (Rank >= 4) { DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X + 9.f, Y), 9.f, Rarity(Rank, Pen.Fade)); }
		else if (Rank == 3) { DrawDiamondLine(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X + 9.f, Y), 9.f, Gold(0.6f * Pen.Fade), 1.5f); }
		Put(Pen, Name, Body(16.5f), X + 34.f, Y, EAlign::Left, Tint);
		Put(Pen, Value, Body(16.5f, EWeight::SemiBold), End, Y, EAlign::Right, Cream());
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X, Y + 25.f), FVector2f(End - X, 1.f), Gold(0.2f * Pen.Fade));
	};
	auto Percent = [](float Share) { return GameText::Percent(FMath::RoundToInt32(Share * 100.f)); };

	switch (Flow.GetPanel())
	{
	case ESummonPanel::Details:
	{
		// Alle tallene leses fra reglene trekkene bruker, saa de alltid stemmer.
		const float Five = bCharacters ? SummonRules::CharacterFive : SummonRules::WeaponFive;
		const float Four = bCharacters ? SummonRules::CharacterFour : SummonRules::WeaponFour;
		const float Boon = bCharacters ? SummonRules::CharacterBoon : SummonRules::WeaponBoon;
		const int32 By = bCharacters ? SummonRules::CharacterFiveBy : SummonRules::WeaponFiveBy;
		const FString Pick = GetName(Book.GetTarget(Pool, Banner));
		Title(GameText::Details, GameText::ChancesAreFor(bCharacters ? GameText::Characters : GameText::Weapons));
		float Y = 248.f;
		Row(Y, GameText::FiveStar(Pick), Percent(Five), Gold(), 5);
		Row(Y += 52.f, GameText::FourStarWeapon, Percent(Four), Rarity(4), 4);
		for (const FName& Weapon : Pool.FourStars)
		{
			Y += 40.f;
			Put(Pen, GetName(Weapon), Body(15.f), X + 60.f, Y, EAlign::Left, Cream(0.85f));
			Put(Pen, GameText::PercentExact(100.f * Four / Pool.FourStars.Num()), Body(15.f), End, Y, EAlign::Right, Cream(0.85f));
		}
		Row(Y += 52.f, GameText::EitherBoon, Percent(Boon), Cream(), 3);
		Row(Y += 52.f, GameText::ShardCount(SummonRules::ShardsPerPrize), Percent(1.f - Five - Four - Boon), Cream(), 3);
		Put(Pen, GameText::Guarantees, Heading(19.5f, 20), X, Y += 72.f, EAlign::Left, Gold());
		for (const FString& Text : { GameText::NeverWithoutFour(SummonRules::FourBy), GameText::NeverWithoutPick(By, Pick), FString(GameText::CountStartsOver), FString(GameText::CountsAreSeparate), FString(GameText::PickCanChange) })
		{
			Put(Pen, Text, Body(15.75f), X, Y += 33.f, EAlign::Left, Cream());
		}
		Put(Pen, GameText::OnAverage, Heading(19.5f, 20), X, Y += 60.f, EAlign::Left, Gold());
		Put(Pen, GameText::AverageFive(FMath::RoundToInt32(SummonRules::GetAverage(Five, By))), Body(15.75f), X, Y += 36.f, EAlign::Left, Cream());
		break;
	}
	case ESummonPanel::History:
	{
		Title(GameText::History, Book.Pulls == 0 ? FString(GameText::NoSummons) : GameText::SummonsMade(Book.Pulls, Book.Pulls > SummonRules::MaxHistory ? SummonRules::MaxHistory : 0));
		const float Half = (End - X - 44.f) * 0.5f;
		for (int32 Index = 0; Index < Book.History.Num(); ++Index)
		{
			const FSummonResult& Result = Book.History[Index];
			const float At = X + (Index >= 10 ? Half + 44.f : 0.f);
			const float Y = 250.f + 58.f * (Index % 10);
			if (Result.Stars >= 4) { DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(At + 9.f, Y), 9.f, Rarity(Result.Stars, Pen.Fade)); }
			else { DrawDiamondLine(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(At + 9.f, Y), 9.f, Gold(0.6f * Pen.Fade), 1.5f); }
			Put(Pen, GetPrizeName(Result), Body(15.f, Result.Stars == 5 ? EWeight::SemiBold : EWeight::Regular), At + 32.f, Y, EAlign::Left, Result.Stars == 5 ? Gold() : Result.Stars == 4 ? Rarity(4) : Cream());
			Put(Pen, FString::FromInt(Book.Pulls - Index), Body(13.5f), At + Half, Y, EAlign::Right, Cream(0.7f));
			DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(At, Y + 28.f), FVector2f(Half, 1.f), Gold(0.2f * Pen.Fade));
		}
		break;
	}
	default:
	{
		Title(GameText::GetStarlight, GameText::StarlightLeft(GetWallet().Starlight, SummonRules::Price));
		auto Way = [&](float Y, const TCHAR* File, const TCHAR* Name, const FString& Below)
		{
			DrawPicture(Pen, File, FVector2f(X + 25.f, Y), 50.f);
			Put(Pen, Name, Heading(21.f, 20), X + 72.f, Y - 15.f, EAlign::Left, Cream());
			Put(Pen, Below, Body(15.f), X + 72.f, Y + 18.f, EAlign::Left, Cream(0.85f));
			DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X, Y + 48.f), FVector2f(End - X, 1.f), Gold(0.2f * Pen.Fade));
		};
		Way(292.f, TEXT("starlight_80"), GameText::PlayARun, GameText::LongerRuns);
		Way(398.f, TEXT("moonglass_80"), GameText::ExchangeMoonglass, GameText::YouHave(GetWallet().Moonglass));
		break;
	}
	}
	for (const FButton& Button : GetButtons(FVector2f(Pen.W, Pen.H)))
	{
		// Resten av skjermen lukker ogsaa, men har ingen ramme.
		if (Button.Kind == EButton::ClosePanel && Button.Index == 1) { continue; }
		Frame(Pen, Button.Place, Button.Size, Gold(0.5f * Pen.Fade), 1.5f);
		const FVector2f Middle = Button.Place + Button.Size * 0.5f;
		if (Button.Kind == EButton::Exchange) { Put(Pen, GameText::OneForOne(SummonRules::Price), Body(15.75f), Middle.X, Middle.Y, EAlign::Center, Cream()); }
		else { Hint(Pen, GameText::KeyEscape, GameText::Close, Button.Place.X + 18.f, Middle.Y); }
	}
}

FString SSummonSide::GetPrizeName(const FSummonResult& Result)
{
	using namespace SummonTegning;
	switch (Result.Prize)
	{
	case ESummonPrize::Boon: return Result.bVitality ? GameText::BoonVitality : GameText::BoonPower;
	case ESummonPrize::Shards: return GameText::ShardCount(Result.Shards);
	default: return GetName(Result.Id);
	}
}

void SSummonSide::DrawGate(const FPen& Pen) const
{
	using namespace SummonTegning;
	const float Open = Flow.GetGate();
	const int32 Now = Flow.GetGateStars();
	const FLinearColor Tint = Rarity(Now);
	const FVector2f Middle(Pen.W * 0.5f, Pen.H * 0.5f);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.97f * Pen.Fade));
	constexpr int32 Rays = 16;
	for (int32 Ray = 0; Ray < Rays; ++Ray)
	{
		const float Angle = UE_TWO_PI * Ray / Rays + Open * 0.35f;
		const FVector2f Way(FMath::Sin(Angle), -FMath::Cos(Angle));
		// Bredere utover: tre streker oppaa hverandre.
		for (int32 Part = 0; Part < 3; ++Part)
		{
			const float From = 130.f + 260.f * Part;
			Stroke(Pen, { Middle + Way * From, Middle + Way * FMath::Max(From, FMath::Lerp(130.f, 1250.f, Open)) }, Tint.CopyWithNewOpacity(0.16f * Pen.Fade), 14.f + 26.f * Part);
		}
	}
	const float Pulse = 1.f + 0.05f * FMath::Sin(Open * 22.f);
	for (int32 Ring = 0; Ring < 3; ++Ring) { DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Middle, (170.f + 90.f * Ring) * FMath::Lerp(0.6f, 1.f, Open) * Pulse, Tint.CopyWithNewOpacity((0.9f - 0.25f * Ring) * Pen.Fade), 3.f - 0.7f * Ring); }
	DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, Middle, 150.f * FMath::Lerp(0.5f, 1.f, Open), Tint.CopyWithNewOpacity(FMath::Lerp(0.35f, 0.95f, Open) * Pen.Fade));
	DrawPicture(Above(Pen, 1), TEXT("starlight_80"), Middle, 80.f);
	// De andre fargene ligger ved siden av, saa man ser hva lyset kan bli.
	int32 Place = 0;
	for (const int32 Rank : { 3, 4, 5 })
	{
		if (Rank == Now) { continue; }
		const FVector2f At(Middle.X + (Place++ == 0 ? -710.f : 710.f), Middle.Y);
		DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, At, 50.f, Rarity(Rank, 0.18f * Pen.Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, At, 50.f, Rarity(Rank, 0.8f * Pen.Fade), 2.f);
	}
	Hint(Pen, GameText::HoldEnter, GameText::SkipLabel, Left, Pen.H - 54.f);
	// Et glimt idet porten aapner seg.
	const float Flash = FMath::Clamp((Open - 0.88f) / 0.12f, 0.f, 1.f);
	if (Flash > 0.f) { DrawBox(Pen.Out, Pen.Layer + 6, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Cream(0.85f * Flash * Pen.Fade)); }
}

void SSummonSide::DrawPrize(const FPen& Pen, const FSummonResult& Result, const FVector2f& Place, const FVector2f& Size, bool bLarge) const
{
	using namespace SummonTegning;
	const FVector2f Sign(Place.X + Size.X * 0.5f, Place.Y + (Size.Y - 34.f) * 0.5f + 4.f);
	const float Radius = bLarge ? 150.f : 34.f;
	switch (Result.Prize)
	{
	case ESummonPrize::Shards: DrawPicture(Pen, TEXT("shards_320"), Sign, Radius * 2.f); break;
	case ESummonPrize::Boon: DrawUpgrade(Pen.Out, Pen.Layer + 1, Pen.Geometry, Sign, Radius, Result.bVitality ? TEXT("Vitality") : TEXT("Power"), Gold(Pen.Fade)); break;
	case ESummonPrize::Weapon: Stars(Pen, Result.Stars, Sign.X - 8.f * (1.f + 1.35f * (Result.Stars - 1)), Sign.Y, 8.f, Rarity(Result.Stars, Pen.Fade)); break;
	default:
	{
		const FSubject Subject = GetSubject(Owner.Get(), Result.Id);
		DrawElement(Pen.Out, Pen.Layer + 1, Pen.Geometry, Sign, Radius, Subject.Element, Subject.Tint.CopyWithNewOpacity(Pen.Fade));
		break;
	}
	}
}

void SSummonSide::DrawReveal(const FPen& Pen) const
{
	using namespace SummonTegning;
	const TArray<FSummonResult>& Results = Flow.GetResults();
	const int32 Focus = Flow.GetFocus();
	FSubject Subject;
	if (Results.IsValidIndex(Focus))
	{
		const FSummonResult& Result = Results[Focus];
		const bool bThing = Result.Prize == ESummonPrize::Boon || Result.Prize == ESummonPrize::Shards;
		if (bThing)
		{
			Subject.Name = GetPrizeName(Result);
			Subject.Line = Result.Prize == ESummonPrize::Shards ? GameText::ShardText : Result.bVitality ? GameText::BoonVitalityText : GameText::BoonPowerText;
			Subject.Tint = Rarity(3);
		}
		else { Subject = GetSubject(Owner.Get(), Result.Id); }
		Veil(Pen, Subject.Tint);
		if (bThing) { DrawPrize(Pen, Result, FVector2f(Pen.W * FigureX - 200.f, 200.f), FVector2f(400.f, 460.f), true); }

		Stars(Pen, Result.Stars, Left, 188.f, 18.f, Rarity(Result.Stars, Pen.Fade));
		if (Result.bNew)
		{
			const FVector2f NewTag(Left + 48.6f * Result.Stars + 22.f, 166.f);
			DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, NewTag, FVector2f(94.f, 44.f), Gold(0.2f * Pen.Fade));
			Frame(Pen, NewTag, FVector2f(94.f, 44.f), Gold(Pen.Fade), 1.5f);
			Put(Pen, GameText::NewUpgrade, Heading(18.f, 20), NewTag.X + 47.f, NewTag.Y + 22.f, EAlign::Center, Gold());
		}
		FString First = Subject.Name;
		FString Last;
		const bool bCharacter = Result.Prize == ESummonPrize::Character;
		const bool bTwo = bCharacter && Subject.Name.Split(TEXT(" "), &First, &Last);
		float Y = 310.f;
		Put(Pen, First, Heading(bCharacter ? 112.f : 60.f, 10), Left - 4.f, Y, EAlign::Left, Cream());
		if (bTwo)
		{
			Y += 176.f;
			Put(Pen, Last, Heading(112.f, 10), Left - 4.f, Y, EAlign::Left, Cream());
		}
		Y += 114.f;
		Line(Pen, Left, Y, 620.f);
		Y += 74.f;
		if (!Subject.Element.IsEmpty())
		{
			DrawElement(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left + 38.f, Y), 38.f, Subject.Element, Subject.Tint.CopyWithNewOpacity(Pen.Fade));
			Put(Pen, Subject.Element, Heading(29.f, 20), Left + 96.f, Y, EAlign::Left, Subject.Tint);
			Y += 80.f;
		}
		// En doblett sier hva den gir i stedet for det man alt vet om figuren.
		FString Text = Subject.Line;
		if (bCharacter && !Result.bNew)
		{
			const int32 Number = GetBook().GetAwakening(Results, Focus);
			Text = Result.Shards > 0 ? GameText::ShardsInstead(Result.Shards) : GameText::AwakeningNumber(Number) + TEXT(". ") + GameText::AwakeningSoon;
		}
		else if (Result.Prize == ESummonPrize::Weapon && Result.Shards > 0) { Text = GameText::ShardsInstead(Result.Shards); }
		// En kopi av et vaapen er et steg med Temper.
		else if (Result.Prize == ESummonPrize::Weapon && !Result.bNew) { Text = GameText::TemperDamage(FMath::RoundToInt32(100.f * SummonRules::TemperDamage * GetBook().GetTemper(Result.Id))); }
		Put(Pen, Text, Body(22.f), Left + 2.f, Y, EAlign::Left, Cream(0.92f));
	}
	else { DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.9f * Pen.Fade)); }

	// Kortene paa rad. Det som vises stort, er loeftet.
	const float Step = (Pen.W - 2.f * Left - 158.f) / 9.f;
	const float Top = Pen.H - 228.f;
	const FPen Cards = Above(Pen, 5);
	for (int32 Index = 0; Index < Results.Num(); ++Index)
	{
		const FSummonResult& Result = Results[Index];
		const bool bFocus = Index == Focus;
		const FVector2f Place(Left + Step * Index, bFocus ? Top - 12.f : Top);
		const FVector2f Size(158.f, bFocus ? 156.f : 134.f);
		const FVector2f Middle = Place + Size * 0.5f;
		DrawBox(Cards.Out, Cards.Layer, Cards.Geometry, Place, Size, Ink(0.85f * Pen.Fade));
		if (Index >= Flow.GetShown())
		{
			Frame(Cards, Place, Size, Gold(0.2f * Pen.Fade), 1.5f);
			DrawDiamondLine(Cards.Out, Cards.Layer + 1, Cards.Geometry, Middle, 31.f, Gold(0.35f * Pen.Fade), 1.5f);
			continue;
		}
		if (Result.Stars >= 4) { DrawGradient(Cards.Out, Cards.Layer, Cards.Geometry, Place, Size, Rarity(Result.Stars, 0.5f * Pen.Fade), Rarity(Result.Stars, 0.06f * Pen.Fade), false); }
		Frame(Cards, Place, Size, Result.Stars >= 4 ? Rarity(Result.Stars, Pen.Fade) : Gold((bFocus ? 0.8f : 0.3f) * Pen.Fade), bFocus ? 2.5f : 1.5f);
		if (bFocus) { DrawDiamond(Cards.Out, Cards.Layer + 2, Cards.Geometry, FVector2f(Middle.X, Place.Y), 8.f, Gold(Pen.Fade)); }
		DrawPrize(Cards, Result, Place, Size, false);
		const FString Name = Result.Prize == ESummonPrize::Boon ? FString(GameText::Boon) : Result.Prize == ESummonPrize::Character ? GetShortName(Result.Id) : GetPrizeName(Result);
		Put(Cards, Name, Body(13.5f, Result.Stars == 5 ? EWeight::SemiBold : EWeight::Regular), Middle.X, Place.Y + Size.Y - 21.f, EAlign::Center, Result.Stars == 5 ? Gold() : Cream(0.88f));
	}
	const bool bAll = Flow.GetShown() >= Results.Num();
	const float Next = Hint(Pen, GameText::KeyEnter, bAll ? GameText::Continue : GameText::NextLabel, Left, Pen.H - 58.f);
	if (!bAll) { Hint(Pen, GameText::KeyEscape, GameText::SkipLabel, Next, Pen.H - 58.f); }
	Put(Pen, GameText::ShownOf(Flow.GetShown(), Results.Num()), Body(16.f, EWeight::SemiBold), Pen.W - Left, Pen.H - 58.f, EAlign::Right, Cream());
}

// --- Innmelding ---

namespace SummonMelding
{
	/** Siden som er oppe. Kameraet og bildene spoer den. */
	static TWeakPtr<SSummonSide> Shown;

	static TFunction<bool(AMenyActor&)> With(TFunction<void(SSummonSide&)> Do)
	{
		return [Do = MoveTemp(Do)](AMenyActor&)
		{
			if (const TSharedPtr<SSummonSide> Page = Shown.Pin()) { Do(*Page); }
			return true;
		};
	}

	static const TMeldt<FMenySide> Side(FMenySide{ .Id = TEXT("summon"), .Title = GameText::Summon, .In = { EMenyside::Main }, .Order = 22,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget>
		{
			const TSharedRef<SSummonSide> Page = SNew(SSummonSide, &Menu);
			Shown = Page;
			return Page;
		},
		.View = [](AMenyActor&)
		{
			const TSharedPtr<SSummonSide> Page = Shown.Pin();
			return Page ? Page->GetView() : FMenyUtsnitt();
		} });

	static const TMeldt<FMenyBilde> Details(FMenyBilde{ .Id = TEXT("20_summon_details"), .After = TEXT("20_summon"), .Wait = 0.5f,
		.Before = With([](SSummonSide& Page) { Page.GetFlow().Toggle(ESummonPanel::Details); }) });
	static const TMeldt<FMenyBilde> Weapons(FMenyBilde{ .Id = TEXT("20_summon_weapons"), .After = TEXT("20_summon_details"), .Wait = 3.f,
		.Before = With([](SSummonSide& Page) { Page.CloseTop(); Page.GetFlow().MoveBanner(); }) });
	static const TMeldt<FMenyBilde> Gate(FMenyBilde{ .Id = TEXT("20_summon_gate"), .After = TEXT("20_summon_weapons"), .Wait = 0.f, .Before = With([](SSummonSide& Page) { Page.ShowSample(1.4f); }) });
	static const TMeldt<FMenyBilde> Four(FMenyBilde{ .Id = TEXT("20_summon_four"), .After = TEXT("20_summon_gate"), .Wait = 0.1f, .Before = With([](SSummonSide& Page) { Page.ShowSample(2.7f); }) });
	static const TMeldt<FMenyBilde> Five(FMenyBilde{ .Id = TEXT("20_summon_five"), .After = TEXT("20_summon_four"), .Wait = 3.f,
		.Before = With([](SSummonSide& Page) { Page.GetFlow().SkipGate(); Page.Confirm(); }) });
	static const TMeldt<FMenyBilde> History(FMenyBilde{ .Id = TEXT("20_summon_history"), .After = TEXT("20_summon_five"), .Wait = 0.5f,
		.Before = With([](SSummonSide& Page)
		{
			while (Page.CloseTop()) {}
			Page.GetFlow().Mark(1);
			Page.Confirm();
			while (Page.CloseTop()) {}
			Page.GetFlow().Toggle(ESummonPanel::History);
		}) });
}
