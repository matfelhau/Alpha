#include "SDelekort.h"

#include "../GameText.h"
#include "../Records/CardList.h"
#include "../Records/RecordBook.h"
#include "../Shop/HordeProgress.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformProcess.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "Misc/Paths.h"
#include "RekordVisning.h"
#include "RundeHistorie.h"
#include "RundeTegning.h"
#include "RundeVisning.h"
#include "SMenyKnapp.h"
#include "SMenyTegning.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWindow.h"

using namespace MenyStil;
using RundeTegning::EAlign;
using RundeTegning::FPen;
using RundeTegning::Put;

namespace
{
	const FName ShareId(TEXT("share-card"));
	int32 SharedRun = INDEX_NONE;
	TWeakPtr<SDelekort> ShownShare;

	/** Kortet paa skjermen. Figuren staar midt i den hoeyre delen, der det er aapent. */
	const FVector2f CardCorner(860.f, 130.f);
	const FVector2f CardSize(980.f, 780.f);
	constexpr float TextWidth = 420.f;

	void DrawShareCard(const FPen& Pen, const FRundeDetaljer& View)
	{
		const FVector2f End = CardCorner + CardSize;
		const float Open = CardCorner.X + TextWidth;
		// Alt utenom vinduet mot figuren er moerkt.
		const FLinearColor Around = Ink(0.86f * Pen.Fade);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(CardCorner.X, Pen.H), Around);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(End.X, 0.f), FVector2f(FMath::Max(0.f, Pen.W - End.X), Pen.H), Around);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(CardCorner.X, 0.f), FVector2f(CardSize.X, CardCorner.Y), Around);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(CardCorner.X, End.Y), FVector2f(CardSize.X, FMath::Max(0.f, Pen.H - End.Y)), Around);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, CardCorner, FVector2f(TextWidth, CardSize.Y), Ink(Pen.Fade));
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Open, CardCorner.Y), FVector2f(150.f, CardSize.Y), Ink(Pen.Fade), Ink(0.f), true);
		RundeTegning::Stroke(FPen{ Pen.Out, Pen.Layer + 2, Pen.Geometry, Pen.W, Pen.H, Pen.Fade }, { CardCorner, FVector2f(End.X, CardCorner.Y), End, FVector2f(CardCorner.X, End.Y), CardCorner }, Gold(Pen.Fade), 3.f);

		const float Left = CardCorner.X + 48.f;
		float Y = CardCorner.Y + 84.f;
		Put(Pen, Rekordtekst::GetCharacter(View.Run.Character), Heading(42.f, 20), Left, Y, EAlign::Left, Cream());
		Put(Pen, View.Name, Heading(24.f, 20), Left, Y + 62.f, EAlign::Left, Gold());
		Y += 184.f;
		Put(Pen, RundeTekst::Countdown(FMath::FloorToInt32(View.Run.Seconds)), Heading(78.f, 10), Left - 2.f, Y, EAlign::Left, Gold());
		if (View.Best.Num() > 0 && View.Best[0].bBetter) { Put(Pen, GameText::BestTime, Body(20.f, EWeight::SemiBold), Left, Y + 70.f, EAlign::Left, Cream()); }
		Y += 138.f;
		Put(Pen, GameText::Run::KillsIn(RundeTekst::Grouped(View.Run.Kills)), Body(24.f), Left, Y, EAlign::Left, Cream());
		Put(Pen, FString::Printf(TEXT("%s %d"), GameText::Level, View.Run.Level), Body(24.f), Left, Y + 46.f, EAlign::Left, Cream());
		Put(Pen, FString::Printf(TEXT("%s %s"), GameText::Run::Rank, RunRank::GetLetter(View.Ranks.Total)), Body(24.f), Left, Y + 92.f, EAlign::Left, Cream());

		// Kortene med hoeyest nivaa.
		const EHordeElement Element = RecordRules::GetElement(View.Run.Element);
		TArray<TPair<int32, FCardId>> Cards;
		for (const FCardId& Id : CardList::All())
		{
			const int32 Level = Id.Type == ECardType::Level && Id.Card != EHordeUpgrade::Mend ? View.Run.GetLevel(CardList::GetKey(Id)) : 0;
			if (Level > 0) { Cards.Emplace(Level, Id); }
		}
		Cards.StableSort([](const TPair<int32, FCardId>& One, const TPair<int32, FCardId>& Other) { return One.Key > Other.Key; });
		for (int32 Index = 0; Index < FMath::Min(4, Cards.Num()); ++Index)
		{
			const bool bElement = Cards[Index].Value.Card == EHordeUpgrade::Potency;
			const FName Icon = bElement ? FName(TEXT("Potency")) : CardList::GetKey(Cards[Index].Value);
			const FLinearColor Tint = bElement ? MenyFigurer::GetTint(Element) : Gold();
			DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 42.f + 92.f * Index, End.Y - 96.f), 40.f, Icon, Tint.CopyWithNewOpacity(Pen.Fade));
		}
	}
}

TSharedPtr<SDelekort> SDelekort::GetShown() { return ShownShare.Pin(); }

void SDelekort::Open(AMenyActor& Menu, int32 Index)
{
	SharedRun = Index;
	Menu.OpenPage(ShareId);
}

SDelekort::~SDelekort() { StopListening(); }

void SDelekort::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	ShownShare = SharedThis(this);
	if (const UHordeProgress* Progress = UHordeProgress::Get(InOwner)) { View = FRundeDetaljer::Read(Progress->GetStats(), SharedRun, FDateTime::Now()); }
	auto Button = [this](const TCHAR* Name, int32 Index, EGoal Wanted)
	{
		return SNew(SBox).WidthOverride(420.f).HeightOverride(84.f)
			[
				SNew(SMenyKnapp).Centered(true).Text(MenyDeler::T(Name))
				.Marked_Lambda([this, Index] { return Marked == Index; })
				.OnMark_Lambda([this, Index] { Marked = Index; })
				.OnPress_Lambda([this, Wanted] { Capture(Wanted); })
			];
	};
	const TSharedRef<STextBlock> Line = MenyDeler::Text(FString(), Body(19.f, EWeight::SemiBold), Gold());
	Line->SetText(TAttribute<FText>::CreateLambda([this] { return MenyDeler::T(Message); }));
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FVector2f Size = Geometry.GetLocalSize();
				DrawShareCard(FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade }, View);
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(CardCorner.X, CardCorner.Y, 0.f, 0.f)
		[
			SAssignNew(Card, SBox).WidthOverride(CardSize.X).HeightOverride(CardSize.Y)
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 84.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ MenyDeler::Text(GameText::Run::Share, Heading(48.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 12.f, 0.f, 70.f) [ MenyDeler::Rule(600.f, false) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 0.f, 0.f, 24.f) [ Button(GameText::Run::CopyImage, 0, EGoal::Copy) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 0.f, 0.f, 36.f) [ Button(GameText::Run::SaveImage, 1, EGoal::Save) ]
			+ SVerticalBox::Slot().AutoHeight() [ Line ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeyEnter, GameText::Select) ]
			+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Clickable(MenyDeler::Hint(GameText::KeyEscape, GameText::Back), [this] { if (Owner.IsValid()) { Owner->Back(); } }) ]
		]
	];
}

FReply SDelekort::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up || Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
	{
		if (!Event.IsRepeat()) { Marked = 1 - Marked; }
		return FReply::Handled();
	}
	if (Key != EKeys::Enter && Key != EKeys::SpaceBar && Key != EKeys::Gamepad_FaceButton_Bottom) { return FReply::Unhandled(); }
	if (!Event.IsRepeat()) { Capture(Marked == 0 ? EGoal::Copy : EGoal::Save); }
	return FReply::Handled();
}

void SDelekort::Capture(EGoal Wanted)
{
	// Ett bilde om gangen, og aldri oppaa et som -MenyBilder har bestilt.
	if (Goal != EGoal::None || !View.bFound || FScreenshotRequest::IsScreenshotRequested()) { return; }
	Goal = Wanted;
	Message.Reset();
	// Naar noen lytter, skriver ikke Unreal bildet til disk selv.
	Listening = UGameViewportClient::OnScreenshotCaptured().AddSP(this, &SDelekort::OnCaptured);
	FScreenshotRequest::RequestScreenshot(TEXT("Share"), true, false);
}

void SDelekort::StopListening()
{
	if (Listening.IsValid()) { UGameViewportClient::OnScreenshotCaptured().Remove(Listening); }
	Listening.Reset();
}

void SDelekort::OnCaptured(int32 Width, int32 Height, const TArray<FColor>& Pixels)
{
	const EGoal Wanted = Goal;
	Goal = EGoal::None;
	StopListening();
	FDelebilde Image;
	const TSharedPtr<SWindow> Window = Card ? FSlateApplication::Get().FindWidgetWindow(Card.ToSharedRef()) : nullptr;
	if (Window)
	{
		// Bildet kan ha en annen opploesning enn vinduet.
		const FGeometry& Whole = Window->GetCachedGeometry();
		const FGeometry& Part = Card->GetCachedGeometry();
		const FVector2f Full = FVector2f(Whole.GetAbsoluteSize());
		const FVector2f Scale(Width / FMath::Max(1.f, Full.X), Height / FMath::Max(1.f, Full.Y));
		const FVector2f From = (FVector2f(Part.GetAbsolutePosition()) - FVector2f(Whole.GetAbsolutePosition())) * Scale;
		const FVector2f To = From + FVector2f(Part.GetAbsoluteSize()) * Scale;
		Image = FDelebilde{ Width, Height, Pixels }.Crop(FIntRect(FMath::FloorToInt32(From.X), FMath::FloorToInt32(From.Y), FMath::CeilToInt32(To.X), FMath::CeilToInt32(To.Y)));
	}
	bool bDone = false;
	if (Image.IsValid() && Wanted == EGoal::Copy) { bDone = BildeUtklipp::Copy(Image); }
	else if (Image.IsValid() && Wanted == EGoal::Save)
	{
		const FString File = FPaths::Combine(FPlatformProcess::UserDir(), GameText::Run::ShareFolder, FDateTime::Now().ToString(TEXT("Run %Y-%m-%d %H-%M-%S.png")));
		bDone = FImageUtils::SaveImageByExtension(*File, FImageView(Image.Pixels.GetData(), Image.Width, Image.Height));
	}
	// Bare navnet paa mappen, for hele stien har brukernavnet i seg.
	Message = !bDone ? GameText::Run::ShareFailed : Wanted == EGoal::Copy ? GameText::Run::Copied : GameText::Run::SavedTo;
}

namespace
{
	const TMeldt<FMenySide> SharePage(FMenySide{ .Id = ShareId, .Title = GameText::Run::Share,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SDelekort, &Menu); },
		.View = [](AMenyActor&)
		{
			FMenyUtsnitt Shown;
			Shown.Shot = FVector(610.0, 0.62, 106.0);
			if (const TSharedPtr<SDelekort> Share = SDelekort::GetShown()) { Shown.Subject = Share->GetCharacter(); }
			return Shown;
		} });

	const TMeldt<FMenyBilde> SharePhoto(FMenyBilde{ .Id = TEXT("24_share"), .After = TEXT("23_details_path"), .Wait = 2.5f, .Before = [](AMenyActor& Menu)
		{
			const UHordeProgress* Progress = UHordeProgress::Get(&Menu);
			if (!Progress || Progress->GetStats().Past.Num() == 0) { return false; }
			SDelekort::Open(Menu, Progress->GetStats().Past.Num() - 1);
			return true;
		} });
}
