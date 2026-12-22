#include "SRundeShow.h"

#include "../GameText.h"
#include "../Records/CardList.h"
#include "../Records/RecordBook.h"
#include "../Shop/HordeProgress.h"
#include "Figursider/FigurPositur.h"
#include "Figursider/SideTegning.h"
#include "Figursider/SideTekst.h"
#include "KortVisning.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "RekordVisning.h"
#include "RundeTegning.h"
#include "RundeVisning.h"
#include "SMenyTegning.h"
#include "ValutaDeler.h"

using namespace MenyStil;
using RundeTegning::EAlign;
using RundeTegning::FPen;
using RundeTegning::Put;

namespace
{
	TWeakPtr<SRundeShow> ShownShow;
	/** Runden det sist ble vist for, saa det ikke starter igjen naar man kommer tilbake til resultatet. */
	FDateTime LastShow(0);
	/** Playful, det andre klippet til figuren. Alle har den, ogsaa foer den er laast opp i menyen. */
	constexpr int32 RecordPose = 2;
	/** Midten av figuren paa resultatet. */
	const FVector2f FigureSpot(1555.f, 540.f);

	/** Straaler som begynner utenfor figuren, for alt som tegnes her, ligger foran den. */
	void DrawHalo(const FPen& Pen, const FVector2f& Center, float Turn, float Alpha)
	{
		constexpr int32 NumRays = 16;
		for (int32 Ray = 0; Ray < NumRays; ++Ray)
		{
			const float Angle = Turn + UE_TWO_PI * Ray / NumRays;
			const FVector2f Way(FMath::Cos(Angle), FMath::Sin(Angle));
			// Figuren er hoey og smal, saa straalene over og under henne er borte.
			const float Clear = FMath::Clamp((FMath::Abs(Way.X) - 0.3f) / 0.25f, 0.f, 1.f);
			if (Clear <= 0.f) { continue; }
			const FLinearColor Tint = Gold(Alpha * Clear * Pen.Fade);
			const float Reach = Ray % 2 == 0 ? 980.f : 760.f;
			for (const float Width : { 90.f, 54.f, 24.f })
			{
				const TArray<FVector2f> Points = { Center + Way * 270.f, Center + Way * 420.f, Center + Way * Reach };
				const TArray<FLinearColor> Colors = { Tint.CopyWithNewOpacity(0.f), Tint, Tint.CopyWithNewOpacity(0.f) };
				FSlateDrawElement::MakeLines(Pen.Out, Pen.Layer, Pen.Geometry.ToPaintGeometry(), Points, Colors, ESlateDrawEffect::None, FLinearColor::White, true, Width);
			}
		}
	}
}

bool SRundeShow::IsCovering()
{
	const TSharedPtr<SRundeShow> Shown = ShownShow.Pin();
	return Shown && Shown->Show.IsOn();
}

TSharedPtr<SRundeShow> SRundeShow::GetShown() { return ShownShow.Pin(); }

void SRundeShow::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	ShownShow = SharedThis(this);
	Star = ValutaDeler::GetBrush(TEXT("starlight_80"));
	SetVisibility(TAttribute<EVisibility>::CreateLambda([this] { return Show.IsOn() ? EVisibility::Visible : EVisibility::Collapsed; }));
	ChildSlot
	[
		SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			const FVector2f Size = Geometry.GetLocalSize();
			Draw(FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade });
		})
	];

	const UHordeProgress* Progress = UHordeProgress::Get(InOwner);
	const int32 Last = Progress ? Progress->GetLastRun() : INDEX_NONE;
	// Bildene av resultatet skal vise selve resultatet.
	if (Last == INDEX_NONE || AMenyActor::IsPhotographing()) { return; }
	const FPastRun& Run = Progress->GetStats().Past[Last];
	if (Run.When == LastShow) { return; }
	LastShow = Run.When;
	Seconds = Run.Seconds;
	Before = Progress->GetBestBeforeRun();
	Unlocked = Progress->GetLastUnlocks();
	const bool bRecord = FRundeShow::IsRecord(Seconds, Before);
	if (bRecord) { Strike(); }
	Show.Start(bRecord, FStjernehaug::GetBunches(Progress->GetLastReward() + Progress->GetLastBonus(), Run.Seconds, Run.BossTimes), Unlocked.Num() > 0);
}

void SRundeShow::ShowSample(ERundeScene Scene)
{
	const bool bRecord = Scene == ERundeScene::Record;
	Seconds = 866.f;
	Before = 692.f;
	if (bRecord) { Strike(); }
	Unlocked = {
		{ EUnlock::Boss, RecordRules::GetKey(EHordeKind::Bellwether) },
		{ EUnlock::Enemy, RecordRules::GetKey(EHordeKind::Skitter) },
		{ EUnlock::Card, CardList::GetKey(EHordeUpgrade::Tempo, EHordeElement::Fire) },
		{ EUnlock::Card, CardList::GetKey(EHordeUpgrade::Reach, EHordeElement::Fire) } };
	Show.Start(bRecord, Scene == ERundeScene::Count ? FStjernehaug::GetBunches(284, 866.f, { 430.f, 700.f }) : TArray<int32>(), Scene == ERundeScene::Unlocked);
}

void SRundeShow::Strike() const
{
	UFigurPositur* Poses = UFigurPositur::Get(Owner.Get());
	const int32 Selected = MenyFigurer::GetSelected(Owner.Get());
	if (!Poses || !MenyFigurer::All().IsValidIndex(Selected)) { return; }
	Poses->Strike(MenyFigurer::All()[Selected].Id, RecordPose, [Menu = Owner] { return Menu.IsValid() && Menu->GetFlow().GetRoot() == EMenyside::Result; });
}

void SRundeShow::Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds)
{
	SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
	Show.Tick(FMath::Min(DeltaSeconds, 0.1f));
}

FReply SRundeShow::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!Show.IsOn()) { return FReply::Unhandled(); }
	// En tast som ble holdt inne da runden sluttet, er ikke et nytt trykk.
	if (!Event.IsRepeat()) { Show.Press(); }
	return FReply::Handled();
}

FReply SRundeShow::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	return Show.Press() ? FReply::Handled() : FReply::Unhandled();
}

void SRundeShow::Draw(const FPen& Pen) const
{
	if (!Show.IsOn()) { return; }
	const FPen Shown{ Pen.Out, Pen.Layer, Pen.Geometry, Pen.W, Pen.H, Pen.Fade * Show.GetShown() };
	const float Cover = Pen.Fade * Show.GetCover();
	if (Show.GetScene() == ERundeScene::Record)
	{
		// Helt tett over tallene, og aapent mot figuren.
		constexpr float Solid = 1080.f;
		constexpr float Soft = 380.f;
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Solid, Pen.H), Ink(Cover));
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Solid, 0.f), FVector2f(Soft, Pen.H), Ink(Cover), Ink(0.f), true);
		DrawRecord(Shown);
	}
	else
	{
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(Cover));
		if (Show.GetScene() == ERundeScene::Count) { DrawCount(Shown); }
		else { DrawUnlocked(Shown); }
	}
	Put(Shown, GameText::Run::SkipHint, Body(17.f), 100.f, Pen.H - 58.f, EAlign::Left, Cream(0.6f));
}

void SRundeShow::DrawRecord(const FPen& Pen) const
{
	const float Time = Show.GetTime();
	DrawHalo(SideTegning::Above(Pen, 1), FigureSpot, 0.1f + 0.05f * Time, 0.13f);
	constexpr float Left = 100.f;
	// Rekorden glir paa plass.
	const float Slide = 40.f * (1.f - FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(Time / 0.5f, 0.f, 1.f), 3.f));
	Put(Pen, GameText::Run::NewBestTime, Body(44.f, EWeight::SemiBold), Left + 4.f - Slide, 270.f, EAlign::Left, Gold());
	Put(Pen, RundeTekst::Countdown(FMath::FloorToInt32(Seconds)), Body(210.f, EWeight::SemiBold), Left - Slide, 470.f, EAlign::Left, Gold());
	const int32 More = FMath::FloorToInt32(Seconds) - FMath::FloorToInt32(Before);
	Put(Pen, GameText::Run::OnOldRecord(RundeTekst::Countdown(More)), Body(36.f, EWeight::SemiBold), Left + 4.f - Slide, 674.f, EAlign::Left, FLinearColor(FColor(0x8F, 0xE0, 0x8B)));
}

void SRundeShow::DrawCount(const FPen& Pen) const
{
	const float Time = Show.GetTime();
	const float Middle = Pen.W * 0.5f;
	SideTegning::DrawGlow(SideTegning::Above(Pen, 1), FVector2f(Middle, Pen.H), FVector2f(1000.f, 560.f), Gold(0.3f));
	constexpr float Side = 84.f;
	const float Floor = Pen.H - 70.f;
	for (const FStjernehaug::FStar& Each : Show.GetStars().GetStars())
	{
		const float Fallen = FMath::Clamp((Time - Each.Start) / FStjernehaug::FallSeconds, 0.f, 1.f);
		if (Fallen <= 0.f) { continue; }
		const FVector2f Goal(Middle + Each.Place.X * 780.f, Floor - Each.Place.Y * 420.f);
		const FVector2f Spot(Goal.X, FMath::Lerp(-Side, Goal.Y, Fallen * Fallen));
		FSlateDrawElement::MakeRotatedBox(Pen.Out, Pen.Layer + 2, Pen.Geometry.ToPaintGeometry(FVector2f(Side, Side), FSlateLayoutTransform(Spot - FVector2f(Side, Side) * 0.5f)), Star.Get(), ESlateDrawEffect::None,
			Each.Turn + 2.5f * (1.f - Fallen), TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement, FLinearColor(1.f, 1.f, 1.f, Pen.Fade));
	}
	Put(SideTegning::Above(Pen, 2), GameText::Run::Earned(RundeTekst::Grouped(Show.GetStars().GetCounted(Time))), Body(190.f, EWeight::SemiBold), Middle, 340.f, EAlign::Center, Gold());
}

void SRundeShow::DrawUnlocked(const FPen& Pen) const
{
	const float Middle = Pen.W * 0.5f;
	const float Time = Show.GetTime();
	DrawRays(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Middle, 590.f), 1050.f, 0.11f + 0.04f * Time, Gold(0.07f * Pen.Fade));
	Put(Pen, GameText::Run::Unlocked, Heading(76.f, 40), Middle, 150.f, EAlign::Center, Cream());
	DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Middle - 290.f, 225.f), FVector2f(270.f, 1.5f), Gold(0.f), Gold(0.9f * Pen.Fade), true);
	DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Middle + 20.f, 225.f), FVector2f(270.f, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
	DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Middle, 226.f), 8.f, Gold(Pen.Fade));

	// Flere enn tre blir for mye aa se paa. Resten staar i Field Guide, Cards og Pose.
	constexpr int32 Most = 3;
	const FVector2f Size(440.f, 580.f);
	const int32 Count = FMath::Min(Most, Unlocked.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FUnlock& Each = Unlocked[Index];
		// Ett kort av gangen.
		const float In = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp((Time - 0.15f - 0.22f * Index) / 0.4f, 0.f, 1.f), 3.f);
		if (In <= 0.f) { continue; }
		const FVector2f Corner(Middle + 520.f * (Index - 0.5f * (Count - 1)) - Size.X * 0.5f, 300.f + 40.f * (1.f - In));
		const FVector2f Picture(Corner.X + Size.X * 0.5f, Corner.Y + 215.f);
		const FPen Front{ Pen.Out, Pen.Layer + 2, Pen.Geometry, Pen.W, Pen.H, Pen.Fade * In };
		DrawBox(Front.Out, Front.Layer, Front.Geometry, Corner, Size, Ink(Front.Fade));
		DrawGradient(Front.Out, Front.Layer + 1, Front.Geometry, Corner, FVector2f(Size.X, Size.Y * 0.6f), Gold(0.24f * Front.Fade), Gold(0.f), false);
		SideTegning::DrawGlow(SideTegning::Above(Front, 1), Picture, FVector2f(215.f, 215.f), Gold(0.4f));
		SideTegning::DrawFrame(SideTegning::Above(Front, 2), Corner, Size, 3.f, Gold());
		const FPen Top = SideTegning::Above(Front, 2);

		const FVector2f Room(340.f, 340.f);
		FString Label;
		FString Name;
		if (Each.Type == EUnlock::Card)
		{
			Label = GameText::Run::NewCard;
			const FCardId* Id = CardList::All().FindByPredicate([&Each](const FCardId& Entry) { return CardList::GetKey(Entry) == Each.Key; });
			if (Id)
			{
				const FMenyKort Card = Korttekst::Make(*Id);
				Name = Card.Name;
				DrawUpgrade(Top.Out, Top.Layer, Top.Geometry, Picture, 110.f, Card.Icon, (Id->HasElement() ? MenyFigurer::GetTint(Id->Element) : Gold()).CopyWithNewOpacity(Top.Fade));
			}
		}
		else if (Each.Type == EUnlock::Pose)
		{
			Label = GameText::Run::NewPose(Rekordtekst::GetCharacter(Each.Key));
			Name = Each.Pose >= 0 && Each.Pose < UE_ARRAY_COUNT(SideTekst::PoseNames) ? SideTekst::PoseNames[Each.Pose] : TEXT("");
			const FSlateBrush* Drawn = SideBilder::FindPose(Each.Key, Each.Pose);
			if (!Drawn) { Drawn = SideBilder::FindPortrait(Each.Key); }
			if (Drawn) { SideTegning::DrawWhole(Top, *Drawn, Picture, Room); }
			else { SideTegning::DrawSign(Top, TEXT("Heart"), Picture, 110.f, Gold()); }
		}
		else
		{
			Label = Each.Type == EUnlock::Boss ? GameText::Run::BossBeaten : GameText::FieldGuide;
			for (int32 Kind = 0; Kind < EnemyKinds::Num; ++Kind)
			{
				if (RecordRules::GetKey(static_cast<EHordeKind>(Kind)) == Each.Key) { Name = Rekordtekst::GetName(static_cast<EHordeKind>(Kind)); }
			}
			const FName Sign = Each.Key == RecordRules::GetKey(EHordeKind::Bellwether) ? TEXT("Bell") : Each.Key == RecordRules::GetKey(EHordeKind::MotherLantern) ? TEXT("Lantern") : TEXT("Skull");
			if (const FSlateBrush* Drawn = SideBilder::FindEnemy(Each.Key)) { SideTegning::DrawWhole(Top, *Drawn, Picture, Room); }
			else { SideTegning::DrawSign(Top, Sign, Picture, 110.f, Gold()); }
		}
		Put(Top, Label, Body(24.f, EWeight::SemiBold), Picture.X, Corner.Y + 446.f, EAlign::Center, Gold());
		Put(Top, Name, Heading(Name.Len() > 16 ? 34.f : 42.f, 20), Picture.X, Corner.Y + 502.f, EAlign::Center, Cream());
	}
	if (Unlocked.Num() > Most) { Put(Pen, GameText::Run::AndMore(Unlocked.Num() - Most), Body(24.f), Middle, 936.f, EAlign::Center, Cream(0.8f)); }
}

namespace
{
	const TMeldt<FMenyTillegg> Meldt(FMenyTillegg{ .Id = TEXT("run-show"), .Side = EMenyside::Result, .Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SRundeShow, &Menu); } });

	FMenyBilde MakePhoto(const TCHAR* Id, const TCHAR* After, float Wait, ERundeScene Scene)
	{
		return FMenyBilde{ .Id = Id, .After = After, .Wait = Wait, .Before = [Scene](AMenyActor& Menu)
			{
				const TSharedPtr<SRundeShow> Shown = SRundeShow::GetShown();
				// Uten et resultat aa ligge over, hoppes bildet over.
				if (!Shown || Menu.GetFlow().GetSide() != EMenyside::Result) { return true; }
				Menu.ShowRun(false);
				Shown->ShowSample(Scene);
				return true;
			} };
	}
	const TMeldt<FMenyBilde> RecordPhoto(MakePhoto(TEXT("09_show_record"), TEXT("09_result_run_long"), 1.8f, ERundeScene::Record));
	const TMeldt<FMenyBilde> CountPhoto(MakePhoto(TEXT("09_show_count"), TEXT("09_show_record"), 2.6f, ERundeScene::Count));
	const TMeldt<FMenyBilde> UnlockedPhoto(MakePhoto(TEXT("09_show_unlocked"), TEXT("09_show_count"), 2.4f, ERundeScene::Unlocked));
}
