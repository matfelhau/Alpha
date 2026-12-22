#include "../GameText.h"
#include "InputCoreTypes.h"
#include "HudPlass.h"
#include "MenyActor.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "SRundeEksempel.h"
#include "Widgets/SCompoundWidget.h"

namespace HudFlyttingPriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	const FName PageId(TEXT("move-hud"));
	const FVector2f PanelSize(560.f, 372.f);
	constexpr float Inset = 50.f;
	/** Skyverne i ruten: 0 = Size, 1 = Opacity. */
	constexpr float SliderY[] = { 158.f, 256.f };
	constexpr float ResetY = 326.f;

	const TCHAR* GetPartName(EHudDel Part)
	{
		switch (Part)
		{
		case EHudDel::Cluster: return GameText::HudCluster;
		case EHudDel::Exp: return GameText::HudExp;
		case EHudDel::Powerups: return GameText::Powerups;
		case EHudDel::Clock: return GameText::HudClock;
		case EHudDel::Kills: return GameText::HudKills;
		case EHudDel::Map: return GameText::Minimap;
		case EHudDel::Streak: return GameText::HudStreak;
		case EHudDel::Helpers: return GameText::HudHelpers;
		case EHudDel::Quest: return GameText::HudQuest;
		default: return GameText::Callouts;
		}
	}

	/** Skjermen under runden med eksempeltall, der hver del kan dras. */
	class SHudFlytting : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SHudFlytting) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& Args, AMenyActor* Menu)
		{
			Owner = Menu;
			ChildSlot [ SNew(SRundeEksempel, Menu) ];
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			const int32 Above = SCompoundWidget::OnPaint(Args, Geometry, Culling, Out, Layer, Style, bParentEnabled) + 1;
			if (!Owner.IsValid()) { return Above; }
			const float Fade = Style.GetColorAndOpacityTint().A;
			const float Scale = GetScale(Geometry);
			const FVector2f Size = Geometry.GetLocalSize() / Scale;
			const FGeometry Page = Geometry.MakeChild(Size, FSlateLayoutTransform(Scale));
			const FHudPlass& Places = Owner->GetSettings().Places;
			for (int32 Index = 0; Index < FHudPlass::Num; ++Index)
			{
				const FBox2f Box = Places.GetBox(static_cast<EHudDel>(Index), Size);
				if (Index != static_cast<int32>(Chosen))
				{
					DrawDashes(Out, Above, Page, Box, Gold(0.75f * Fade));
					continue;
				}
				DrawBox(Out, Above, Page, Box.Min, Box.Max - Box.Min, Gold(0.12f * Fade));
				DrawFrame(Out, Above + 1, Page, Box, 3.f, Gold(Fade));
			}

			// Ruten viker mens en del dras, saa den kan legges under.
			const FVector2f Place = GetPanel(Size);
			const FPen Pen{ Out, Above + 3, Page, Size.X, Size.Y, Fade * (Held == EHold::Part ? 0.2f : 1.f) };
			DrawBox(Out, Above + 2, Page, Place, PanelSize, Gold(0.5f * Pen.Fade));
			DrawBox(Out, Above + 3, Page, Place + FVector2f(1.5f, 1.5f), PanelSize - FVector2f(3.f, 3.f), Ink(0.96f * Pen.Fade));
			const FHudDelplass& Part = Places.Get(Chosen);
			Put(Pen, GetPartName(Chosen), Heading(34.f, 20), Place.X + Inset, Place.Y + 56.f, EAlign::Left, Gold());
			for (int32 Slider = 0; Slider < 2; ++Slider)
			{
				const int32 Percent = Slider == 0 ? Part.Size : Part.Opacity;
				const float Y = Place.Y + SliderY[Slider];
				const float Length = PanelSize.X - 2.f * Inset;
				const float Filled = Length * GetFraction(Slider, Percent);
				Put(Pen, Slider == 0 ? GameText::HudSize : GameText::HudOpacity, Heading(24.f, 20), Place.X + Inset, Y - 38.f, EAlign::Left, Cream());
				Put(Pen, FString::Printf(TEXT("%d%%"), Percent), Body(19.f, EWeight::SemiBold), Place.X + PanelSize.X - Inset, Y - 38.f, EAlign::Right, Gold());
				DrawBox(Out, Pen.Layer + 1, Page, FVector2f(Place.X + Inset, Y - 1.5f), FVector2f(Length, 3.f), Cream(0.25f * Pen.Fade));
				DrawBox(Out, Pen.Layer + 2, Page, FVector2f(Place.X + Inset, Y - 1.5f), FVector2f(Filled, 3.f), Gold(Pen.Fade));
				DrawDiamond(Out, Pen.Layer + 3, Page, FVector2f(Place.X + Inset + Filled, Y), 10.f, Gold(Pen.Fade));
			}
			Put(Pen, GameText::HudReset, Body(19.f, EWeight::SemiBold), Place.X + PanelSize.X * 0.5f, Place.Y + ResetY, EAlign::Center, Places.IsDefault() ? Cream(0.4f) : Gold());

			// Tasthjelpen staar i ruten sin egen rad, for nederst ligger EXP-linja.
			float X = Place.X;
			const float Y = Place.Y + PanelSize.Y + 26.f;
			DrawBox(Out, Above + 2, Page, FVector2f(X - 14.f, Y - 20.f), FVector2f(PanelSize.X + 28.f, 40.f), Ink(0.8f * Pen.Fade));
			auto Hint = [&](const TCHAR* Key, const TCHAR* Meaning)
			{
				X += Put(Pen, Key, Body(14.f, EWeight::SemiBold, 40), X, Y, EAlign::Left, Gold()) + 7.f;
				X += Put(Pen, Meaning, Body(14.f), X, Y, EAlign::Left, Cream(0.85f)) + 20.f;
			};
			Hint(GameText::KeysOption, GameText::HintPart);
			Hint(TEXT("WASD"), GameText::HintMove);
			Hint(TEXT("1 / 2"), GameText::HudSize);
			Hint(TEXT("3 / 4"), GameText::HudOpacity);
			Hint(TEXT("R"), GameText::HudReset);
			Hint(GameText::KeyEscape, GameText::Back);
			return Above + 12;
		}

		virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
		{
			if (!Owner.IsValid()) { return FReply::Unhandled(); }
			const FKey Key = Event.GetKey();
			const FVector2f Size = Geometry.GetLocalSize() / GetScale(Geometry);
			FHudPlass Places = Owner->GetSettings().Places;
			const FHudDelplass Part = Places.Get(Chosen);
			constexpr float Step = 10.f;
			constexpr int32 Percent = 5;
			if (Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) { Places.Move(Chosen, FVector2f(-Step, 0.f), Size); }
			else if (Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) { Places.Move(Chosen, FVector2f(Step, 0.f), Size); }
			else if (Key == EKeys::W || Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up) { Places.Move(Chosen, FVector2f(0.f, -Step), Size); }
			else if (Key == EKeys::S || Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down) { Places.Move(Chosen, FVector2f(0.f, Step), Size); }
			else if (Key == EKeys::One || Key == EKeys::Gamepad_LeftTrigger) { Places.SetSize(Chosen, Part.Size - Percent); }
			else if (Key == EKeys::Two || Key == EKeys::Gamepad_RightTrigger) { Places.SetSize(Chosen, Part.Size + Percent); }
			else if (Key == EKeys::Three || Key == EKeys::Gamepad_FaceButton_Left) { Places.SetOpacity(Chosen, Part.Opacity - Percent); }
			else if (Key == EKeys::Four || Key == EKeys::Gamepad_FaceButton_Top) { Places.SetOpacity(Chosen, Part.Opacity + Percent); }
			else if (Key == EKeys::R || Key == EKeys::Gamepad_Special_Left) { Places = FHudPlass(); }
			else if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder || Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder)
			{
				const int32 Way = Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder ? -1 : 1;
				if (!Event.IsRepeat()) { Chosen = static_cast<EHudDel>((static_cast<int32>(Chosen) + Way + FHudPlass::Num) % FHudPlass::Num); }
				return FReply::Handled();
			}
			else { return FReply::Unhandled(); }
			Owner->SetPlaces(Places);
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			if (!Owner.IsValid() || Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
			const float Scale = GetScale(Geometry);
			const FVector2f Size = Geometry.GetLocalSize() / Scale;
			const FVector2f Point = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())) / Scale;
			const FVector2f Inside = Point - GetPanel(Size);
			if (Inside.X >= 0.f && Inside.Y >= 0.f && Inside.X <= PanelSize.X && Inside.Y <= PanelSize.Y)
			{
				if (FMath::Abs(Inside.Y - ResetY) < 24.f)
				{
					Owner->SetPlaces(FHudPlass());
					return FReply::Unhandled();
				}
				Held = FMath::Abs(Inside.Y - SliderY[0]) < 26.f ? EHold::Size : FMath::Abs(Inside.Y - SliderY[1]) < 26.f ? EHold::Opacity : EHold::None;
				if (Held == EHold::None) { return FReply::Unhandled(); }
				Slide(Inside.X);
			}
			else
			{
				const EHudDel Found = Owner->GetSettings().Places.Find(Point, Size);
				if (Found == EHudDel::Count) { return FReply::Unhandled(); }
				Chosen = Found;
				Held = EHold::Part;
			}
			LastPoint = Point;
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}

		virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			if (Held == EHold::None || !Owner.IsValid()) { return FReply::Unhandled(); }
			const float Scale = GetScale(Geometry);
			const FVector2f Size = Geometry.GetLocalSize() / Scale;
			const FVector2f Point = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())) / Scale;
			if (Held != EHold::Part)
			{
				Slide(Point.X - GetPanel(Size).X);
				return FReply::Handled();
			}
			FHudPlass Places = Owner->GetSettings().Places;
			const FBox2f Before = Places.GetBox(Chosen, Size);
			Places.Move(Chosen, Point - LastPoint, Size);
			// Bare det den faktisk flyttet seg, saa den foelger musa igjen etter aa ha staatt i kanten.
			LastPoint += Places.GetBox(Chosen, Size).Min - Before.Min;
			Owner->SetPlaces(Places);
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			if (Held == EHold::None || Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
			Held = EHold::None;
			return FReply::Handled().ReleaseMouseCapture();
		}

		virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override { Held = EHold::None; }

		virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override
		{
			if (!Owner.IsValid()) { return FCursorReply::Unhandled(); }
			const float Scale = GetScale(Geometry);
			const FVector2f Size = Geometry.GetLocalSize() / Scale;
			const FVector2f Point = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())) / Scale;
			const FVector2f Inside = Point - GetPanel(Size);
			if (Held != EHold::Part && Inside.X >= 0.f && Inside.Y >= 0.f && Inside.X <= PanelSize.X && Inside.Y <= PanelSize.Y) { return FCursorReply::Cursor(EMouseCursor::Hand); }
			return FCursorReply::Cursor(Held == EHold::Part || Owner->GetSettings().Places.Find(Point, Size) != EHudDel::Count ? EMouseCursor::CardinalCross : EMouseCursor::Default);
		}

	private:
		enum class EHold : uint8 { None, Part, Size, Opacity };

		/** Samme skala som SRundeHud, saa rammene treffer. */
		static float GetScale(const FGeometry& Geometry)
		{
			const FVector2f Size = Geometry.GetLocalSize();
			return FMath::Clamp(FMath::Min(Size.X / 1920.f, Size.Y / 1080.f), 0.3f, 4.f);
		}
		/** Til venstre for det som staar til hoeyre fra foer. */
		static FVector2f GetPanel(const FVector2f& Size) { return FVector2f(Size.X - 940.f, 330.f); }
		static int32 GetLowest(int32 Slider) { return Slider == 0 ? FHudPlass::MinSize : FHudPlass::MinOpacity; }
		static int32 GetHighest(int32 Slider) { return Slider == 0 ? FHudPlass::MaxSize : 100; }
		static float GetFraction(int32 Slider, int32 Percent) { return static_cast<float>(Percent - GetLowest(Slider)) / static_cast<float>(GetHighest(Slider) - GetLowest(Slider)); }

		/** X er i ruten. Tar steg paa 5 prosent. */
		void Slide(float X)
		{
			const int32 Slider = Held == EHold::Size ? 0 : 1;
			const float Fraction = FMath::Clamp((X - Inset) / (PanelSize.X - 2.f * Inset), 0.f, 1.f);
			const int32 Percent = 5 * FMath::RoundToInt32(FMath::Lerp(static_cast<float>(GetLowest(Slider)), static_cast<float>(GetHighest(Slider)), Fraction) / 5.f);
			FHudPlass Places = Owner->GetSettings().Places;
			if (Slider == 0) { Places.SetSize(Chosen, Percent); }
			else { Places.SetOpacity(Chosen, Percent); }
			Owner->SetPlaces(Places);
		}

		static void DrawFrame(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Page, const FBox2f& Box, float Thick, const FLinearColor& Tint)
		{
			const FVector2f Size = Box.Max - Box.Min;
			DrawBox(Out, Layer, Page, Box.Min, FVector2f(Size.X, Thick), Tint);
			DrawBox(Out, Layer, Page, FVector2f(Box.Min.X, Box.Max.Y - Thick), FVector2f(Size.X, Thick), Tint);
			DrawBox(Out, Layer, Page, Box.Min, FVector2f(Thick, Size.Y), Tint);
			DrawBox(Out, Layer, Page, FVector2f(Box.Max.X - Thick, Box.Min.Y), FVector2f(Thick, Size.Y), Tint);
		}

		static void DrawDashes(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Page, const FBox2f& Box, const FLinearColor& Tint)
		{
			constexpr float Dash = 14.f;
			constexpr float Apart = 22.f;
			for (float X = Box.Min.X; X < Box.Max.X; X += Apart)
			{
				const float Length = FMath::Min(Dash, Box.Max.X - X);
				for (const float Y : { Box.Min.Y, Box.Max.Y - 2.5f }) { DrawBox(Out, Layer, Page, FVector2f(X, Y), FVector2f(Length, 2.5f), Tint); }
			}
			for (float Y = Box.Min.Y; Y < Box.Max.Y; Y += Apart)
			{
				const float Length = FMath::Min(Dash, Box.Max.Y - Y);
				for (const float X : { Box.Min.X, Box.Max.X - 2.5f }) { DrawBox(Out, Layer, Page, FVector2f(X, Y), FVector2f(2.5f, Length), Tint); }
			}
		}

		TWeakObjectPtr<AMenyActor> Owner;
		EHudDel Chosen = EHudDel::Cluster;
		EHold Held = EHold::None;
		FVector2f LastPoint = FVector2f(0.f, 0.f);
	};

	// Aapnes fra Gameplay i Settings.
	const TMeldt<FMenySide> PagePart(FMenySide{ .Id = PageId, .Title = GameText::MoveHud,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SHudFlytting, &Menu); } });

	const TMeldt<FMenyBilde> PhotoPart(FMenyBilde{ .Id = TEXT("31_move_hud"), .Wait = 1.5f, .Before = [](AMenyActor& Menu)
		{
			if (Menu.GetFlow().GetSide() != EMenyside::Main)
			{
				if (Menu.GetFlow().GetDepth() > 0) { Menu.Back(); }
				return false;
			}
			Menu.OpenPage(PageId);
			return true;
		} });
}
