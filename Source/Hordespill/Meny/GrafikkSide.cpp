#include "../GameText.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "GrafikkSammenlign.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyInnstillinger.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "Scalability.h"
#include "Styling/SlateBrush.h"
#include "TextureResource.h"
#include "UObject/StrongObjectPtr.h"
#include "UnrealClient.h"
#include "Widgets/SLeafWidget.h"

namespace GrafikkSidePriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	const FName PageId(TEXT("compare-graphics"));
	/** Bare til bildeserien. */
	bool bComparing = false;

	FString GetLevelName(int32 Level)
	{
		FMenyInnstillinger Values;
		Values.Quality = Level;
		return Values.GetValue(EMenyinnstilling::Quality);
	}

	/** Bytter kvaliteten mens siden maaler, og setter alt tilbake naar den er ferdig eller lukkes. */
	class FLaanteInnstillinger
	{
	public:
		FLaanteInnstillinger() : Levels(Scalability::GetQualityLevels()), MaxFps(GEngine ? GEngine->GetMaxFPS() : 0.f)
		{
			// Uten grense, ellers blir tallene like.
			if (GEngine) { GEngine->SetMaxFPS(0.f); }
			if (IConsoleVariable* VSync = FindVSync())
			{
				VSyncBefore = VSync->GetInt();
				VSync->Set(0, ECVF_SetByGameSetting);
			}
		}
		~FLaanteInnstillinger()
		{
			Scalability::SetQualityLevels(Levels);
			if (GEngine) { GEngine->SetMaxFPS(MaxFps); }
			if (IConsoleVariable* VSync = FindVSync()) { VSync->Set(VSyncBefore, ECVF_SetByGameSetting); }
		}
		FLaanteInnstillinger(const FLaanteInnstillinger&) = delete;
		FLaanteInnstillinger& operator=(const FLaanteInnstillinger&) = delete;

		void Use(int32 Level) const
		{
			Scalability::FQualityLevels Wanted = Levels;
			Wanted.SetFromSingleQualityLevel(Level);
			Scalability::SetQualityLevels(Wanted);
		}

	private:
		static IConsoleVariable* FindVSync() { return IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync")); }

		Scalability::FQualityLevels Levels;
		float MaxFps;
		int32 VSyncBefore = 0;
	};

	/** Kvalitetene side om side, med en linje som kan dras. */
	class SGrafikkSide : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SGrafikkSide) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& Args, AMenyActor* Menu)
		{
			Owner = Menu;
			SetCanTick(true);
			Borrowed = MakeUnique<FLaanteInnstillinger>();
			LastTime = FPlatformTime::Seconds();
			bComparing = true;
		}

		virtual ~SGrafikkSide() override { Finish(); }

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }

		virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override
		{
			SLeafWidget::Tick(Geometry, Time, DeltaSeconds);
			// Menyen beholder siden til neste gang den aapnes, saa det laante maa tilbake mens den toner ut.
			const TOptional<EMenyside> Page = MenyMelding::GetSide(PageId);
			if (!Owner.IsValid() || !Page.IsSet() || Owner->GetFlow().GetSide() != Page.GetValue())
			{
				if (Borrowed) { Finish(); }
				bClosed = true;
			}
			if (bClosed) { return; }
			const double Now = FPlatformTime::Seconds();
			const float Real = static_cast<float>(Now - LastTime);
			LastTime = Now;
			switch (Plan.Update(Real))
			{
			case FGrafikkplan::EStep::SetLevel:
				if (Borrowed) { Borrowed->Use(Plan.GetLevel()); }
				break;
			case FGrafikkplan::EStep::TakeImage:
				if (!Listening.IsValid()) { Listening = UGameViewportClient::OnScreenshotCaptured().AddRaw(this, &SGrafikkSide::OnImage); }
				// Uten menyen. Med noen som lytter, blir det ingen fil.
				FScreenshotRequest::RequestScreenshot(false);
				break;
			case FGrafikkplan::EStep::Finish: Finish(); break;
			default: break;
			}
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			const FVector2f Size = Geometry.GetLocalSize();
			const float Fade = Style.GetColorAndOpacityTint().A;
			const FPen Pen{ Out, Layer + 4, Geometry, Size.X, Size.Y, Fade };
			if (!Plan.IsDone())
			{
				DrawBox(Out, Layer, Geometry, FVector2f(0.f, Size.Y * 0.5f - 90.f), FVector2f(Size.X, 180.f), Ink(0.85f * Fade));
				Put(Pen, GameText::CompareGraphics, Heading(40.f, 30), Size.X * 0.5f, Size.Y * 0.5f - 34.f, EAlign::Center, Cream());
				Put(Pen, GameText::ComparingNow(GetLevelName(Plan.GetLevel()), Plan.GetLevel() + 1, FGrafikkplan::NumLevels), Body(20.f), Size.X * 0.5f, Size.Y * 0.5f + 28.f, EAlign::Center, Cream(0.85f));
				return Layer + 10;
			}
			const float Line = Size.X * Choice.Line;
			DrawSide(Out, Layer, Geometry, 0, 0.f, Line, Fade);
			DrawSide(Out, Layer, Geometry, 1, Line, Size.X, Fade);
			DrawGradient(Out, Layer + 1, Geometry, FVector2f(0.f, Size.Y - 150.f), FVector2f(Size.X, 150.f), Ink(0.f), Ink(0.85f * Fade), false);
			DrawBox(Out, Layer + 2, Geometry, FVector2f(Line - 2.f, 0.f), FVector2f(4.f, Size.Y), Gold(Fade));
			const FVector2f Handle(Line, Size.Y * 0.5f);
			DrawDiamond(Out, Layer + 3, Geometry, Handle, 40.f, Ink(Fade));
			DrawDiamondLine(Out, Layer + 4, Geometry, Handle, 40.f, Gold(Fade), 2.f);
			for (const float Way : { -1.f, 1.f }) { DrawArrow(Pen, Handle + FVector2f(13.f * Way, 0.f), Way, Cream(Fade)); }
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const FBox2f Box = GetLabel(Side, Size);
				DrawBox(Out, Layer + 3, Geometry, Box.Min, Box.GetSize(), Gold(0.7f * Fade));
				DrawBox(Out, Layer + 4, Geometry, Box.Min + FVector2f(1.5f, 1.5f), Box.GetSize() - FVector2f(3.f, 3.f), Ink(Fade));
				const FVector2f Middle = Box.GetCenter();
				Put(Pen, GameText::QualityFps(GetLevelName(Choice.Sides[Side]), Plan.GetFps(Choice.Sides[Side])), Body(24.f, EWeight::SemiBold), Middle.X, Middle.Y, EAlign::Center, Gold());
				for (const float Way : { -1.f, 1.f }) { DrawArrow(Pen, Middle + FVector2f((Box.GetSize().X * 0.5f - 22.f) * Way, 0.f), Way, Cream(Fade)); }
			}
			float X = 130.f;
			auto Hint = [&](const FString& Key, const FString& Meaning)
			{
				X += Put(Pen, Key, Body(15.f, EWeight::SemiBold, 40), X, Size.Y - 58.f, EAlign::Left, Gold()) + 9.f;
				X += Put(Pen, Meaning, Body(15.f), X, Size.Y - 58.f, EAlign::Left, Cream(0.85f)) + 34.f;
			};
			Hint(GameText::KeysTabs, GameText::HintLine);
			Hint(TEXT("Q"), GameText::HintLeftSide);
			Hint(TEXT("E"), GameText::HintRightSide);
			Hint(GameText::KeyEnter, GameText::UseQuality(GetLevelName(Choice.Sides[1])));
			Hint(GameText::KeyEscape, GameText::Back);
			Put(Pen, GameText::ComparedHere, Body(15.f), Size.X - 60.f, Size.Y - 58.f, EAlign::Right, Cream(0.65f));
			return Layer + 10;
		}

		virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
		{
			const FKey Key = Event.GetKey();
			if (Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right) { return FReply::Unhandled(); }
			if (!Plan.IsDone()) { return FReply::Handled(); }
			if (Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) { Choice.SetLine(Choice.Line - 0.03f); return FReply::Handled(); }
			if (Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) { Choice.SetLine(Choice.Line + 0.03f); return FReply::Handled(); }
			if (Event.IsRepeat()) { return FReply::Handled(); }
			if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder) { Choice.Change(0, 1); return FReply::Handled(); }
			if (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder) { Choice.Change(1, 1); return FReply::Handled(); }
			if ((Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) && Owner.IsValid()) { Owner->UseQuality(Choice.Sides[1]); return FReply::Handled(); }
			return FReply::Unhandled();
		}

		virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			if (!Plan.IsDone() || Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
			const FVector2f Place = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
			const FVector2f Size = Geometry.GetLocalSize();
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const FBox2f Box = GetLabel(Side, Size);
				if (!Box.IsInside(Place)) { continue; }
				Choice.Change(Side, Place.X < Box.GetCenter().X ? -1 : 1);
				return FReply::Unhandled();
			}
			bDragging = true;
			Choice.SetLine(Place.X / FMath::Max(1.f, Size.X));
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}

		virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			if (!bDragging) { return FReply::Unhandled(); }
			const FVector2f Place = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
			Choice.SetLine(Place.X / FMath::Max(1.f, Geometry.GetLocalSize().X));
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			if (!bDragging || Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
			bDragging = false;
			return FReply::Handled().ReleaseMouseCapture();
		}

		virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override { bDragging = false; }

		virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override
		{
			if (!Plan.IsDone()) { return FCursorReply::Unhandled(); }
			const FVector2f Place = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
			const FVector2f Size = Geometry.GetLocalSize();
			const bool bLabel = GetLabel(0, Size).IsInside(Place) || GetLabel(1, Size).IsInside(Place);
			return FCursorReply::Cursor(bLabel ? EMouseCursor::Hand : EMouseCursor::ResizeLeftRight);
		}

	private:
		/** Midt over hver halvdel, og like store hele tiden saa pilene staar stille. */
		static FBox2f GetLabel(int32 Side, const FVector2f& Size)
		{
			const FVector2f Middle(Size.X * (Side == 0 ? 0.25f : 0.75f), 84.f);
			const FVector2f Half(190.f, 30.f);
			return FBox2f(Middle - Half, Middle + Half);
		}

		static void DrawArrow(const FPen& Pen, const FVector2f& Center, float Way, const FLinearColor& Tint)
		{
			Stroke(Pen, { Center + FVector2f(-4.f * Way, -9.f), Center + FVector2f(4.f * Way, 0.f), Center + FVector2f(-4.f * Way, 9.f) }, Tint, 2.5f);
		}

		void DrawSide(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, int32 Side, float From, float To, float Fade) const
		{
			const FVector2f Size = Geometry.GetLocalSize();
			const int32 Level = Choice.Sides[Side];
			if (!Images[Level].IsValid())
			{
				DrawBox(Out, Layer, Geometry, FVector2f(From, 0.f), FVector2f(To - From, Size.Y), Ink(Fade));
				return;
			}
			// Hele bildet, men bare den ene siden av linjen synes.
			Out.PushClip(FSlateClippingZone(Geometry.ToPaintGeometry(FVector2f(To - From, Size.Y), FSlateLayoutTransform(FVector2f(From, 0.f)))));
			FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(), &Brushes[Level], ESlateDrawEffect::None, FLinearColor::White.CopyWithNewOpacity(Fade));
			Out.PopClip();
		}

		void OnImage(int32 Width, int32 Height, const TArray<FColor>& Pixels)
		{
			const int32 Level = Plan.GetLevel();
			if (Width > 0 && Height > 0 && Pixels.Num() == Width * Height)
			{
				if (UTexture2D* Image = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8))
				{
					Image->SRGB = true;
					FTexture2DMipMap& Mip = Image->GetPlatformData()->Mips[0];
					FColor* Target = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
					// Alfa er tilfeldig i skjermbildet.
					for (int32 Index = 0; Index < Pixels.Num(); ++Index) { Target[Index] = FColor(Pixels[Index].R, Pixels[Index].G, Pixels[Index].B, 255); }
					Mip.BulkData.Unlock();
					Image->UpdateResource();
					Images[Level].Reset(Image);
					Brushes[Level].SetResourceObject(Image);
					Brushes[Level].DrawAs = ESlateBrushDrawType::Image;
				}
			}
			Plan.AddImage();
		}

		void Finish()
		{
			if (Listening.IsValid()) { UGameViewportClient::OnScreenshotCaptured().Remove(Listening); }
			Listening.Reset();
			Borrowed.Reset();
			bComparing = false;
		}

		TWeakObjectPtr<AMenyActor> Owner;
		FGrafikkplan Plan;
		FGrafikkvalg Choice;
		TUniquePtr<FLaanteInnstillinger> Borrowed;
		FDelegateHandle Listening;
		TStrongObjectPtr<UTexture2D> Images[FGrafikkplan::NumLevels];
		FSlateBrush Brushes[FGrafikkplan::NumLevels];
		double LastTime = 0.0;
		bool bDragging = false;
		bool bClosed = false;
	};

	// Aapnes fra Display i Settings.
	const TMeldt<FMenySide> PagePart(FMenySide{ .Id = PageId, .Title = GameText::CompareGraphics,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SGrafikkSide, &Menu); },
		.View = [](AMenyActor&) { return FMenyUtsnitt{ .Shot = FVector(560.0, 0.0, 100.0) }; } });

	const TMeldt<FMenyBilde> PhotoPart(FMenyBilde{ .Id = TEXT("30_compare_graphics"), .Wait = 1.f, .Before = [](AMenyActor& Menu)
		{
			const TOptional<EMenyside> Page = MenyMelding::GetSide(PageId);
			if (Page.IsSet() && Menu.GetFlow().GetSide() == Page.GetValue()) { return !bComparing; }
			if (Menu.GetFlow().GetSide() != EMenyside::Main)
			{
				if (Menu.GetFlow().GetDepth() > 0) { Menu.Back(); }
				return false;
			}
			Menu.OpenPage(PageId);
			return false;
		} });
}
