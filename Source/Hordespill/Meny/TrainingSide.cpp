// Training Ground: panelet der man velger fiender, og skaden per sekund mens man oever.
#include "../Fiender/EnemyText.h"
#include "../Fiender/TrainingSim.h"
#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "HudLag.h"
#include "InnstillingLagring.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "RundeVisning.h"
#include "Widgets/SLeafWidget.h"

namespace TrainingSidePriv
{
	using namespace MenyStil;
	using namespace RundeTegning;
	using ERow = FTrainingSetup::ERow;

	const FName PageId(TEXT("training"));

	const FVector2f PanelPlace(60.f, 60.f);
	const FVector2f PanelSize(640.f, 960.f);
	constexpr float Left = 110.f;
	constexpr float Right = 640.f;
	constexpr float FirstRow = 235.f;
	constexpr float RowTall = 150.f;
	const FVector2f ButtonPlace(Left, 862.f);
	const FVector2f ButtonSize(Right - Left, 98.f);
	/** Midten av pilene til hoeyre paa hver rad. */
	constexpr float LessX = Right - 56.f;
	constexpr float MoreX = Right - 8.f;

	FString GetLabel(ERow Row)
	{
		switch (Row)
		{
		case ERow::Enemy: return GameText::TrainingEnemy;
		case ERow::Count: return GameText::TrainingCount;
		case ERow::Boss: return GameText::TrainingBoss;
		default: return GameText::TrainingLevel;
		}
	}

	FString GetValue(const FTrainingSetup& Setup, ERow Row)
	{
		switch (Row)
		{
		case ERow::Enemy: return EnemyText::GetName(Setup.Enemy);
		case ERow::Count: return FString::FromInt(Setup.GetCount());
		case ERow::Boss: return Setup.Boss == EHordeKind::Count ? FString(GameText::TrainingOff) : FString(EnemyText::GetName(Setup.Boss));
		default: return FString::FromInt(Setup.Level);
		}
	}

	/** Valgene gjelder foerst naar man trykker Start eller Reset. Esc lar runden gaa videre som foer. */
	class STrainingSide : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(STrainingSide) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& Args, AMenyActor* Menu)
		{
			Owner = Menu;
			if (const AHordeGameMode* GameMode = AHordeGameMode::Get(Menu)) { Setup = GameMode->GetLastTraining(); }
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			const FVector2f Size = Geometry.GetLocalSize();
			const float Fade = Style.GetColorAndOpacityTint().A;
			const FPen Pen{ Out, Layer + 3, Geometry, Size.X, Size.Y, Fade };
			DrawBox(Out, Layer, Geometry, PanelPlace, PanelSize, Ink(0.93f * Fade));
			Put(Pen, GameText::TrainingGround, Heading(46.f, 20), Left, 140.f, EAlign::Left, Cream());
			for (int32 Index = 0; Index < FTrainingSetup::NumRows; ++Index)
			{
				const ERow Row = static_cast<ERow>(Index);
				const float Y = FirstRow + RowTall * static_cast<float>(Index);
				const bool bMarked = Index == Marked;
				Put(Pen, GetLabel(Row), Body(22.f), Left, Y + 18.f, EAlign::Left, Cream(0.8f));
				Put(Pen, GetValue(Setup, Row), Heading(36.f, 20), Left, Y + 70.f, EAlign::Left, bMarked ? Gold() : Cream());
				DrawBox(Out, Layer + 2, Geometry, FVector2f(Left, Y + 117.f), FVector2f(Right - Left, bMarked ? 2.5f : 1.5f), Gold((bMarked ? 1.f : 0.45f) * Fade));
				for (const float Way : { -1.f, 1.f })
				{
					const FVector2f Center(Way < 0.f ? LessX : MoreX, Y + 74.f);
					Stroke(Pen, { Center + FVector2f(-4.f * Way, -9.f), Center + FVector2f(4.f * Way, 0.f), Center + FVector2f(-4.f * Way, 9.f) }, Gold(Fade), 3.f);
				}
			}
			const bool bButton = Marked == FTrainingSetup::NumRows;
			DrawBox(Out, Layer + 1, Geometry, ButtonPlace, ButtonSize, Gold((bButton ? 1.f : 0.5f) * Fade));
			DrawBox(Out, Layer + 2, Geometry, ButtonPlace + FVector2f(2.f, 2.f), ButtonSize - FVector2f(4.f, 4.f), Ink(Fade));
			Put(Pen, IsInRun() ? GameText::TrainingReset : GameText::TrainingStart, Heading(30.f, 20), ButtonPlace.X + ButtonSize.X * 0.5f, ButtonPlace.Y + ButtonSize.Y * 0.5f, EAlign::Center, bButton ? Gold() : Cream());

			float X = PanelPlace.X + PanelSize.X + 40.f;
			auto Hint = [&](const TCHAR* Key, const TCHAR* Meaning)
			{
				X += Put(Pen, Key, Body(15.f, EWeight::SemiBold, 40), X, Size.Y - 60.f, EAlign::Left, Gold()) + 9.f;
				X += Put(Pen, Meaning, Body(15.f), X, Size.Y - 60.f, EAlign::Left, Cream(0.85f)) + 34.f;
			};
			Hint(GameText::KeysUpDown, GameText::HintMove);
			Hint(GameText::TrainingKeysChange, GameText::HintChange);
			Hint(GameText::KeyEnter, IsInRun() ? GameText::TrainingReset : GameText::TrainingStart);
			Hint(GameText::KeyEscape, GameText::Back);
			return Layer + 5;
		}

		virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
		{
			const FKey Key = Event.GetKey();
			constexpr int32 Num = FTrainingSetup::NumRows + 1;
			if (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up) { Marked = (Marked + Num - 1) % Num; return FReply::Handled(); }
			if (Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down) { Marked = (Marked + 1) % Num; return FReply::Handled(); }
			if (Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) { Change(Marked, -1); return FReply::Handled(); }
			if (Key == EKeys::Right || Key == EKeys::D || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) { Change(Marked, 1); return FReply::Handled(); }
			if (Event.IsRepeat()) { return FReply::Handled(); }
			if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) { Start(); return FReply::Handled(); }
			// Samme tast lukker som aapnet.
			if ((Key == UInnstillingLagring::GetCurrentKeys().Get(EMenytast::Training, false) || Key == UInnstillingLagring::GetCurrentKeys().Get(EMenytast::Training, true)) && IsInRun() && Owner.IsValid()) { Owner->Back(); return FReply::Handled(); }
			return FReply::Unhandled();
		}

		virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			const int32 Row = FindRow(FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())));
			if (Row != INDEX_NONE) { Marked = Row; }
			return FReply::Unhandled();
		}

		virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
			const FVector2f Place = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
			const int32 Row = FindRow(Place);
			if (Row == FTrainingSetup::NumRows)
			{
				Start();
				// Runden har tatt tastaturet, og menyen skal ikke ta det tilbake.
				return FReply::Handled();
			}
			// Hele raden gaar framover, bortsett fra pilen bakover.
			if (Row != INDEX_NONE) { Change(Row, Place.X > LessX - 24.f && Place.X < (LessX + MoreX) * 0.5f ? -1 : 1); }
			// SMenyRot tar resten, saa menyen beholder tastaturet.
			return FReply::Unhandled();
		}

		virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override
		{
			return FindRow(FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()))) != INDEX_NONE ? FCursorReply::Cursor(EMouseCursor::Hand) : FCursorReply::Unhandled();
		}

	private:
		bool IsInRun() const { return Owner.IsValid() && !Owner->IsBeforeRun(); }

		static int32 FindRow(const FVector2f& Place)
		{
			if (Place.X < Left || Place.X > Right + 16.f) { return INDEX_NONE; }
			if (Place.Y >= ButtonPlace.Y && Place.Y <= ButtonPlace.Y + ButtonSize.Y) { return FTrainingSetup::NumRows; }
			const int32 Row = FMath::FloorToInt32((Place.Y - FirstRow) / RowTall);
			return Row >= 0 && Row < FTrainingSetup::NumRows ? Row : INDEX_NONE;
		}

		void Change(int32 Row, int32 Step)
		{
			if (Row < FTrainingSetup::NumRows) { Setup.Change(static_cast<ERow>(Row), Step); }
		}

		void Start()
		{
			AMenyActor* Menu = Owner.Get();
			AHordeGameMode* GameMode = AHordeGameMode::Get(Menu);
			if (!Menu || !GameMode) { return; }
			if (IsInRun())
			{
				Menu->Back();
				GameMode->SetTraining(Setup);
				GameMode->RestartRun();
				return;
			}
			Menu->StartRun();
			// Runden nullstilles naar kameraet er framme, og da gjelder oppsettet.
			if (Menu->GetFlow().GetSide() == EMenyside::Entering) { GameMode->SetTraining(Setup); }
		}

		TWeakObjectPtr<AMenyActor> Owner;
		FTrainingSetup Setup;
		int32 Marked = 0;
	};

	/** Til venstre, for kartet staar til hoeyre. */
	class FSkadeLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			bShow = Horde && Source.GameMode.GetTraining();
			// Fire ganger i sekundet, saa tallet kan leses.
			Wait -= Source.DeltaSeconds;
			if (!bShow || Wait > 0.f) { return; }
			Wait = 0.25f;
			Damage = FMath::RoundToInt32(Horde->GetDamagePerSecond());
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (!bShow) { return; }
			const FVector2f Place(48.f, 150.f);
			const FVector2f Size(400.f, 142.f);
			DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place - FVector2f(2.f, 2.f), Size + FVector2f(4.f, 4.f), Gold(0.85f * Pen.Fade));
			DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, Size, Ink(Pen.Fade));
			Put(Pen, GameText::DamagePerSecond, Body(22.f), Place.X + 28.f, Place.Y + 38.f, EAlign::Left, Cream());
			Put(Pen, RundeTekst::Grouped(Damage), Heading(48.f, 20), Place.X + 28.f, Place.Y + 94.f, EAlign::Left, Gold());
			const float Key = Put(Pen, UInnstillingLagring::GetCurrentKeys().GetName(EMenytast::Training, false), Body(17.f, EWeight::SemiBold), Place.X + 2.f, Place.Y + Size.Y + 26.f, EAlign::Left, Gold());
			Put(Pen, GameText::TrainingHint, Body(17.f), Place.X + Key + 14.f, Place.Y + Size.Y + 26.f, EAlign::Left, Cream(0.9f));
		}

	private:
		bool bShow = false;
		float Wait = 0.f;
		int32 Damage = 0;
	};

	// Rett under Play.
	static const TMeldt<FMenySide> PagePart(FMenySide{ .Id = PageId, .Title = GameText::TrainingGround, .In = { EMenyside::Main }, .Order = 15,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(STrainingSide, &Menu); } });
	static const TMeldt<FRundeLag> DamagePart(FRundeLag{ .Id = TEXT("training-damage"), .Order = 20, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FSkadeLag>(); } });
}
