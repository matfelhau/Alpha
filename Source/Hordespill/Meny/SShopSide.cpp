#include "SShopSide.h"

#include "../GameText.h"
#include "../Shop/HordeProgress.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "SMenyKnapp.h"
#include "SMenySkyver.h"
#include "SMenyTegning.h"
#include "SMenyVare.h"
#include "ValutaDeler.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;
using namespace MenyDeler;

void SShopSide::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	auto Shown = [this](EShopTab Tab) { return TAttribute<EVisibility>::CreateLambda([this, Tab] { return Flow.GetTab() == Tab ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; }); };
	auto TabHint = [Shown](const TCHAR* Key, const TCHAR* Meaning, EShopTab Tab) { return SNew(SBox).Visibility(Shown(Tab)) [ Hint(Key, Meaning) ]; };
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot() [ Veil(0.5f, 0.f, 0.35f, 0.72f) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 84.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Shop, Heading(48.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 12.f, 0.f, 14.f) [ Rule(820.f, false) ]
			+ SVerticalBox::Slot().AutoHeight() [ BuildTabs() ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 100.f, 130.f, 0.f) [ ValutaDeler::Balance(*InOwner, true) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 340.f, 0.f, 0.f) [ SNew(SBox).Visibility(Shown(EShopTab::Supplies)) [ BuildSupplies() ] ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 304.f, 0.f, 0.f) [ SNew(SBox).WidthOverride(1660.f).Visibility(Shown(EShopTab::Moonglass)) [ BuildMoonglass() ] ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ TabHint(GameText::KeysTabs, GameText::HintMove, EShopTab::Supplies) ]
			+ SHorizontalBox::Slot().AutoWidth() [ TabHint(GameText::KeysTabs, GameText::HintChange, EShopTab::Moonglass) ]
			+ SHorizontalBox::Slot().AutoWidth() [ Hint(GameText::KeysOption, GameText::HintTabs) ]
			+ SHorizontalBox::Slot().AutoWidth() [ TabHint(GameText::KeyEnter, GameText::Buy, EShopTab::Supplies) ]
			+ SHorizontalBox::Slot().AutoWidth() [ TabHint(GameText::KeyEnter, GameText::Exchange, EShopTab::Moonglass) ]
			+ SHorizontalBox::Slot().AutoWidth() [ Clickable(Hint(GameText::KeyEscape, GameText::Back), [this] { if (Owner.IsValid()) { Owner->Back(); } }) ]
		]
	];
}

FReply SShopSide::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	const bool bLess = Key == EKeys::A || Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left;
	const bool bMore = Key == EKeys::D || Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right;
	if (bLess || bMore)
	{
		// Kan holdes inne.
		if (Flow.GetTab() == EShopTab::Moonglass) { Flow.MoveExchange(bMore ? 1 : -1, GetWallet().Moonglass); }
		else { Flow.Move(bMore ? 1 : -1); }
		return FReply::Handled();
	}
	if (Event.IsRepeat()) { return FReply::Unhandled(); }
	if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) { Confirm(); return FReply::Handled(); }
	if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder) { Flow.MoveTab(-1); return FReply::Handled(); }
	if (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder) { Flow.MoveTab(1); return FReply::Handled(); }
	return FReply::Unhandled();
}

// --- Kjoep og veksling ---

const FWallet& SShopSide::GetWallet() const
{
	static const FWallet Empty;
	const UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
	return Progress ? Progress->GetWallet() : Empty;
}

int32 SShopSide::GetExchange() const { return Flow.GetExchange(GetWallet().Moonglass); }

void SShopSide::SetExchangePercent(int32 Percent) { Flow.SetExchangePercent(Percent, GetWallet().Moonglass); }

void SShopSide::Confirm()
{
	if (Flow.GetTab() == EShopTab::Supplies) { Buy(Flow.GetMarked()); }
	else { Exchange(); }
}

void SShopSide::Buy(int32 Index)
{
	const TConstArrayView<FShopItem> Items = FWallet::GetItems();
	if (Flow.GetTab() != EShopTab::Supplies || !Items.IsValidIndex(Index)) { return; }
	Flow.Mark(Index);
	if (UHordeProgress* Progress = UHordeProgress::Get(Owner.Get())) { Progress->Buy(Items[Index].Id); }
}

void SShopSide::Exchange()
{
	UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
	if (Progress && Progress->Exchange(GetExchange())) { Flow.ClearExchange(); }
}

// --- Innholdet ---

TSharedRef<SWidget> SShopSide::BuildTabs()
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (const EShopTab Tab : { EShopTab::Supplies, EShopTab::Moonglass })
	{
		const TSharedRef<STextBlock> Label = Text(Tab == EShopTab::Supplies ? GameText::Supplies : GameText::Moonglass, Body(19.f, EWeight::Medium), Cream());
		Label->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([this, Tab] { return FSlateColor(Flow.GetTab() == Tab ? Gold() : Cream(0.7f)); }));
		Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 50.f, 0.f)
		[
			Clickable(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 4.f) [ Label ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SMenyTegning).Size(FVector2D(1.0, 14.0)).Draw([this, Tab](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
					{
						if (Flow.GetTab() != Tab) { return; }
						const FVector2f Size = Geometry.GetLocalSize();
						const FVector2f Middle = Size * 0.5f;
						DrawGradient(Out, Layer, Geometry, FVector2f(0.f, Middle.Y - 0.75f), FVector2f(Middle.X, 1.5f), Gold(0.f), Gold(0.9f * Fade), true);
						DrawGradient(Out, Layer, Geometry, FVector2f(Middle.X, Middle.Y - 0.75f), FVector2f(Middle.X, 1.5f), Gold(0.9f * Fade), Gold(0.f), true);
						DrawDiamond(Out, Layer + 1, Geometry, Middle, 5.f, Gold(Fade));
					})
				],
				[this, Tab] { Flow.ShowTab(Tab); })
		];
	}
	return Row;
}

TSharedRef<SWidget> SShopSide::BuildSupply(int32 Index)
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
	case EShopItem::Embers: Picture = ValutaDeler::Icon(TEXT("embers_320"), 180.f); Name = GameText::Embers; Description = GameText::EmbersText; Amount = GameText::Times(ShopRules::EmbersAmount); break;
	default: Picture = ValutaDeler::Icon(TEXT("shards_320"), 180.f); Name = GameText::Shard; Description = GameText::ShardText; Amount = GameText::Times(1); break;
	}
	const TSharedRef<SHorizontalBox> Price = SNew(SHorizontalBox);
	if (Item.bReady)
	{
		Price->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f) [ ValutaDeler::Icon(TEXT("starlight_80"), 44.f) ];
		const TSharedRef<STextBlock> Number = Text(FString::FormatAsNumber(Item.Price), Body(22.f, EWeight::SemiBold), Cream());
		Number->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([this, Id] { return FSlateColor(Cream(GetWallet().CanBuy(Id) ? 1.f : 0.5f)); }));
		Price->AddSlot().AutoWidth().VAlign(VAlign_Center) [ Number ];
	}
	else
	{
		Price->AddSlot().AutoWidth().VAlign(VAlign_Center) [ Text(GameText::ComingSoon, Body(18.f, EWeight::Medium), Cream(0.65f)) ];
	}
	return SNew(SMenyVare)
		.Marked_Lambda([this, Index] { return Flow.GetMarked() == Index; })
		.Usable_Lambda([this, Id] { return GetWallet().CanBuy(Id); })
		.Picture() [ Picture ]
		.Name(Name)
		.Amount(Amount)
		.Description(Description)
		.Status_Lambda([this, Id, Cost = Item.Price, bReady = Item.bReady]
		{
			const FWallet& Wallet = GetWallet();
			return T(bReady && Wallet.Starlight < Cost ? FString(GameText::NotEnough) : GameText::Owned(Wallet.GetOwned(Id)));
		})
		.Price() [ Price ]
		.OnMark_Lambda([this, Index] { Flow.Mark(Index); })
		.OnPress_Lambda([this, Index] { Buy(Index); });
}

TSharedRef<SWidget> SShopSide::BuildSupplies()
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < FWallet::GetItems().Num(); ++Index)
	{
		Row->AddSlot().AutoWidth().Padding(Index > 0 ? 40.f : 0.f, 0.f, 0.f, 0.f) [ BuildSupply(Index) ];
	}
	return Row;
}

TSharedRef<SWidget> SShopSide::BuildMoonglass()
{
	auto Card = [](float Glow) -> TSharedRef<SWidget>
	{
		return SNew(SMenyTegning).Draw([Glow](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			DrawCard(Out, Layer, Geometry, Geometry.GetLocalSize(), Glow, Fade, false);
		});
	};
	auto Arrow = [this](const TCHAR* Sign, int32 Step)
	{
		return Clickable(SNew(SBox).WidthOverride(44.f).HeightOverride(56.f).HAlign(HAlign_Center).VAlign(VAlign_Center) [ Text(Sign, Heading(34.f, 0), Gold()) ],
			[this, Step] { Flow.MoveExchange(Step, GetWallet().Moonglass); });
	};
	auto Chosen = [this] { return FString::FormatAsNumber(GetExchange()); };
	const TSharedRef<SWidget> Row = SNew(SBox).WidthOverride(1660.f).HeightOverride(152.f)
	[
		SNew(SOverlay)
		+ SOverlay::Slot() [ Card(1.f) ]
		+ SOverlay::Slot().VAlign(VAlign_Center).Padding(44.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ ValutaDeler::Icon(TEXT("moonglass_80"), 72.f) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f) [ SNew(SBox).WidthOverride(170.f) [ ValutaDeler::Amount(Heading(35.f, 20), Chosen) ] ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 24.f, 0.f)
			[
				SNew(SMenyTegning).Size(FVector2D(72.0, 24.0)).Draw([](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					DrawArrow(Out, Layer, Geometry, FVector2f(2.f, 12.f), 66.f, Gold(Fade));
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ ValutaDeler::Icon(TEXT("starlight_80"), 76.f) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f, 0.f, 0.f) [ SNew(SBox).WidthOverride(170.f) [ ValutaDeler::Amount(Heading(35.f, 20), Chosen) ] ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ Arrow(TEXT("\u2039"), -1) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(SMenySkyver)
				.Percent_Lambda([this]
				{
					const int32 Most = GetWallet().Moonglass;
					return Most > 0 ? FMath::RoundToInt32(100.0 * GetExchange() / Most) : 0;
				})
				.OnChange_Lambda([this](int32 Percent) { SetExchangePercent(Percent); })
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
					.Usable_Lambda([this] { return GetExchange() > 0; })
					.OnPress_Lambda([this] { Exchange(); })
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
				+ SOverlay::Slot() [ Card(0.f) ]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ ValutaDeler::Icon(Pack.Icon, 165.f) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 8.f) [ Text(FString::FormatAsNumber(Pack.Amount), Heading(33.f, 20), Cream()) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(GameText::Kroner(Pack.Price), Body(18.f, EWeight::Medium), Cream(0.6f)) ]
				]
			]
		];
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f) [ Text(GameText::Exchange, Heading(27.f, 30), Gold()) ]
		+ SVerticalBox::Slot().AutoHeight() [ Row ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 34.f, 0.f, 12.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom) [ Text(GameText::GetMoonglass, Heading(27.f, 30), Gold()) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom) [ Text(GameText::NotForSale, Body(18.f), Cream(0.85f)) ]
		]
		+ SVerticalBox::Slot().AutoHeight() [ Shelf ];
}

// --- Innmelding ---

namespace ShopMelding
{
	/** Siden som er oppe. Bare til bildene. */
	static TWeakPtr<SShopSide> Shown;

	static TFunction<bool(AMenyActor&)> With(TFunction<void(SShopSide&)> Do)
	{
		return [Do = MoveTemp(Do)](AMenyActor&)
		{
			if (const TSharedPtr<SShopSide> Page = Shown.Pin()) { Do(*Page); }
			return true;
		};
	}

	static const TMeldt<FMenySide> Side(FMenySide{ .Id = TEXT("shop"), .Title = GameText::Shop, .In = { EMenyside::Main }, .Order = 24,
		.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget>
		{
			const TSharedRef<SShopSide> Page = SNew(SShopSide, &Menu);
			Shown = Page;
			return Page;
		},
		// Varene staar i midten, og figuren ville staatt bak dem.
		.View = [](AMenyActor&) { FMenyUtsnitt View; View.bEmpty = true; return View; } });

	static const TMeldt<FMenyBilde> Bought(FMenyBilde{ .Id = TEXT("20_shop_bought"), .After = TEXT("20_shop"), .Wait = 1.f, .Before = With([](SShopSide& Page) { Page.Confirm(); }) });
	static const TMeldt<FMenyBilde> Moonglass(FMenyBilde{ .Id = TEXT("20_shop_moonglass"), .After = TEXT("20_shop_bought"), .Wait = 1.f,
		.Before = With([](SShopSide& Page) { Page.GetFlow().ShowTab(EShopTab::Moonglass); Page.SetExchangePercent(67); }) });
	static const TMeldt<FMenyBilde> Exchanged(FMenyBilde{ .Id = TEXT("20_shop_exchanged"), .After = TEXT("20_shop_moonglass"), .Wait = 1.f, .Before = With([](SShopSide& Page) { Page.Confirm(); }) });
}
