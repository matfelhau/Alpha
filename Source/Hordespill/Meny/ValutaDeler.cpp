#include "ValutaDeler.h"

#include "../GameText.h"
#include "../HordeRoster.h"
#include "../Shop/HordeProgress.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "Misc/Paths.h"
#include "SMenyTegning.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

TSharedRef<FSlateBrush> ValutaDeler::GetBrush(const FString& File)
{
	// Slate slipper bildet naar en brush til den samme filen forsvinner, saa alle deler en.
	static TMap<FString, TWeakPtr<FSlateBrush>> Brushes;
	TWeakPtr<FSlateBrush>& Known = Brushes.FindOrAdd(File);
	if (const TSharedPtr<FSlateBrush> Brush = Known.Pin()) { return Brush.ToSharedRef(); }
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Meny/Ikoner") / File + TEXT(".png"));
	const TSharedRef<FSlateBrush> Brush = MakeShared<FSlateDynamicImageBrush>(FName(*Path), FVector2f(320.f, 320.f));
	Known = Brush;
	return Brush;
}

TSharedRef<SWidget> ValutaDeler::Icon(const FString& File, float Size)
{
	return SNew(SMenyTegning).Size(FVector2D(Size, Size)).Draw([Brush = GetBrush(File), Size](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
	{
		const FVector2f Side(Size, Size);
		const FVector2f Place = (FVector2f(Geometry.GetLocalSize()) - Side) * 0.5f;
		FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(Side, FSlateLayoutTransform(Place)), &Brush.Get(), ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Fade));
	});
}

TSharedRef<SWidget> ValutaDeler::Amount(const FSlateFontInfo& Font, TFunction<FString()> Value)
{
	const TSharedRef<STextBlock> Number = MenyDeler::Text(FString(), Font, MenyStil::Cream());
	Number->SetText(TAttribute<FText>::CreateLambda([Value = MoveTemp(Value)] { return FText::FromString(Value()); }));
	return Number;
}

TSharedRef<SWidget> ValutaDeler::Balance(AMenyActor& Menu, bool bNames)
{
	using namespace MenyStil;
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	auto Add = [&Row, &Menu, bNames](const TCHAR* File, const TCHAR* Name, float Left, int32 FWallet::* Kind)
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Left, 0.f, 12.f, 0.f) [ Icon(File, 44.f) ];
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			Amount(Body(20.f, EWeight::SemiBold), [Owner = TWeakObjectPtr<AMenyActor>(&Menu), Kind]
			{
				const UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
				return FString::FormatAsNumber(Progress ? Progress->GetWallet().*Kind : 0);
			})
		];
		if (bNames) { Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f) [ MenyDeler::Text(Name, Body(16.f), Cream(0.72f)) ]; }
	};
	Add(TEXT("starlight_80"), GameText::Starlight, 0.f, &FWallet::Starlight);
	Add(TEXT("moonglass_80"), GameText::Moonglass, 40.f, &FWallet::Moonglass);
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right) [ Row ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 10.f, 0.f, 0.f) [ SaveWarning(Menu) ];
}

void ValutaDeler::DrawSaving(const RundeTegning::FPen& Pen, const AMenyActor* Menu, float X, float Y, float Width)
{
	using namespace MenyStil;
	using RundeTegning::EAlign;
	const UHordeProgress* Progress = UHordeProgress::Get(Menu);
	const FSummonSaving Saving = Progress ? Progress->GetSaving() : FSummonSaving();
	const FHordeCharacter* Character = UHordeRoster::Get().Find(Saving.Target);
	const FHordeWeapon* Weapon = UHordeRoster::Get().FindWeapon(Saving.Target);
	if (!Character && !Weapon) { return; }
	const float Share = Saving.Goal > 0 ? FMath::Clamp(static_cast<float>(Saving.Starlight) / Saving.Goal, 0.f, 1.f) : 1.f;
	RundeTegning::Put(Pen, GameText::SavingFor(Character ? Character->Name : Weapon->Name), Heading(18.f, 10), X, Y + 14.f, EAlign::Left, Gold());
	RundeTegning::Put(Pen, GameText::SavedOf(Saving.Starlight, Saving.Goal), Body(15.f, EWeight::SemiBold), X + Width, Y + 14.f, EAlign::Right, Cream());
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X, Y + 38.f), FVector2f(Width, 8.f), Cream(0.17f * Pen.Fade));
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(X, Y + 38.f), FVector2f(Width * Share, 8.f), Gold(Pen.Fade));
	RundeTegning::Put(Pen, GameText::RunsLeft(Saving.Runs, SummonRules::RunMinutes), Body(15.f), X, Y + 70.f, EAlign::Left, Cream(0.88f));
}

TSharedRef<SWidget> ValutaDeler::SaveWarning(AMenyActor& Menu)
{
	const TSharedRef<STextBlock> Warning = MenyDeler::Text(GameText::SaveFailed, MenyStil::Body(18.f, MenyStil::EWeight::SemiBold), MenyStil::Gold());
	Warning->SetVisibility(TAttribute<EVisibility>::CreateLambda([Owner = TWeakObjectPtr<AMenyActor>(&Menu)]
	{
		const UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
		return Progress && Progress->HasSaveFailed() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
	}));
	return Warning;
}

/** Eget navnerom, saa korte navn ikke kolliderer naar Unreal bygger flere filer sammen. */
namespace ValutaMelding
{
	static TSharedRef<SWidget> BuildMain(AMenyActor& Menu)
	{
		return SNew(SOverlay) + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 24.f, 0.f, 0.f)
		[
			SNew(SOverlay)
			// Moerk stripe ut til kanten, saa tallene kan leses mot himmelen og traerne.
			+ SOverlay::Slot().VAlign(VAlign_Top)
			[
				SNew(SMenyTegning).Size(FVector2D(520.0, 64.0)).Draw([](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					MenyStil::DrawGradient(Out, Layer, Geometry, FVector2f::ZeroVector, Geometry.GetLocalSize(), MenyStil::Ink(0.f), MenyStil::Ink(0.7f * Fade), true);
				})
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).Padding(0.f, 10.f, 60.f, 0.f) [ ValutaDeler::Balance(Menu, false) ]
		];
	}

	/** Starlight fra runden, til hoeyre for valgene. Over dem staar powerupene og skaden. */
	static TSharedRef<SWidget> BuildResult(AMenyActor& Menu)
	{
		using namespace MenyStil;
		return SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(812.f, 0.f, 0.f, 130.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ ValutaDeler::Icon(TEXT("starlight_80"), 72.f) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(20.f, 0.f, 16.f, 0.f)
				[
					ValutaDeler::Amount(Heading(35.f, 20), [Owner = TWeakObjectPtr<AMenyActor>(&Menu)]
					{
						const UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
						return GameText::Reward(Progress ? Progress->GetLastReward() : 0);
					})
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ MenyDeler::Text(GameText::Starlight, Body(18.f), Gold()) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(28.f, 0.f, 0.f, 0.f)
				[
					ValutaDeler::Amount(Body(18.f), [Owner = TWeakObjectPtr<AMenyActor>(&Menu)]
					{
						const UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
						return GameText::QuestReward(Progress ? Progress->GetLastBonus() : 0);
					})
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(812.f, 0.f, 0.f, 94.f) [ ValutaDeler::SaveWarning(Menu) ]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(1180.f, 0.f, 0.f, 122.f)
			[
				SNew(SMenyTegning).Size(FVector2D(420.0, 90.0)).Draw([Owner = TWeakObjectPtr<AMenyActor>(&Menu)](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					const FVector2f Size = FVector2f(Geometry.GetLocalSize());
					DrawBox(Out, Layer, Geometry, FVector2f(-20.f, -12.f), Size + FVector2f(40.f, 18.f), Ink(0.6f * Fade));
					ValutaDeler::DrawSaving(RundeTegning::FPen{ Out, Layer, Geometry, Size.X, Size.Y, Fade }, Owner.Get(), 0.f, 0.f, Size.X);
				})
			];
	}

	static const TMeldt<FMenyTillegg> Main(FMenyTillegg{ .Id = TEXT("balance"), .Side = EMenyside::Main, .Build = &BuildMain });
	static const TMeldt<FMenyTillegg> Result(FMenyTillegg{ .Id = TEXT("reward"), .Side = EMenyside::Result, .Build = &BuildResult });
}
