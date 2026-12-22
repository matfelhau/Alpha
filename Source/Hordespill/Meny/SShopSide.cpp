#include "SShopSide.h"

#include "../GameText.h"
#include "../HordeRoster.h"
#include "../Lyd/HordeLyd.h"
#include "../Shop/HordeProgress.h"
#include "../Weapons/WeaponSim.h"
#include "InputCoreTypes.h"
#include "MenyActor.h"
#include "MenyDeler.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "SMenyKnapp.h"
#include "SMenySkyver.h"
#include "SMenyTegning.h"
#include "SMenyVare.h"
#include "ValutaDeler.h"
#include "VareTegning.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace MenyStil;
using namespace MenyDeler;

void SShopSide::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	Pool = FSummonPool::FromRoster(UHordeRoster::Get());
	Weapons = Pool.FourStars;
	for (const FName& Id : Pool.Signatures) { if (GetBook().Weapons.Contains(Id)) { Weapons.Add(Id); } }
	Flow.SetNumWeapons(Weapons.Num());
	auto Shown = [this](EShopTab Tab) { return TAttribute<EVisibility>::CreateLambda([this, Tab] { return Flow.GetTab() == Tab ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; }); };
	auto TabHint = [Shown](const TCHAR* Key, const TCHAR* Meaning, EShopTab Tab) { return SNew(SBox).Visibility(Shown(Tab)) [ Hint(Key, Meaning) ]; };
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot() [ SNew(SBox).Visibility(Shown(EShopTab::Supplies)) [ Veil(0.5f, 0.f, 0.35f, 0.72f) ] ]
		+ SOverlay::Slot() [ SNew(SBox).Visibility(Shown(EShopTab::Moonglass)) [ Veil(0.5f, 0.f, 0.35f, 0.72f) ] ]
		// Aapent i midten, for der staar vaapenet.
		+ SOverlay::Slot() [ SNew(SBox).Visibility(Shown(EShopTab::Weapons)) [ Veil(0.86f, 0.86f, 0.35f, 0.15f) ] ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 84.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ Text(GameText::Shop, Heading(48.f, 60), Cream()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 12.f, 0.f, 14.f) [ Rule(820.f, false) ]
			+ SVerticalBox::Slot().AutoHeight() [ BuildTabs() ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 100.f, 130.f, 0.f) [ ValutaDeler::Balance(*InOwner, true) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 330.f, 0.f, 0.f) [ SNew(SBox).Visibility(Shown(EShopTab::Supplies)) [ BuildSupplies() ] ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(118.f, 340.f, 0.f, 0.f) [ SNew(SBox).WidthOverride(470.f).Visibility(Shown(EShopTab::Weapons)) [ BuildWeapons() ] ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 300.f, 130.f, 0.f) [ SNew(SBox).WidthOverride(500.f).Visibility(Shown(EShopTab::Weapons)) [ BuildWeaponDetails() ] ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 304.f, 0.f, 0.f) [ SNew(SBox).WidthOverride(1660.f).Visibility(Shown(EShopTab::Moonglass)) [ BuildMoonglass() ] ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth() [ TabHint(GameText::KeysTabs, GameText::HintMove, EShopTab::Supplies) ]
			+ SHorizontalBox::Slot().AutoWidth() [ TabHint(GameText::KeysTabs, GameText::HintChange, EShopTab::Moonglass) ]
			+ SHorizontalBox::Slot().AutoWidth() [ TabHint(GameText::KeysUpDown, GameText::HintMove, EShopTab::Weapons) ]
			+ SHorizontalBox::Slot().AutoWidth() [ TabHint(GameText::KeysTabs, GameText::Turn, EShopTab::Weapons) ]
			+ SHorizontalBox::Slot().AutoWidth() [ Hint(GameText::KeysOption, GameText::HintTabs) ]
			+ SHorizontalBox::Slot().AutoWidth() [ TabHint(GameText::KeyEnter, GameText::Select, EShopTab::Weapons) ]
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
		else if (Flow.GetTab() == EShopTab::Weapons) { Flow.Turn(bMore ? 15.f : -15.f); }
		else { Flow.Move(bMore ? 1 : -1); }
		return FReply::Handled();
	}
	const bool bUp = Key == EKeys::W || Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up;
	const bool bDown = Key == EKeys::S || Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down;
	if (bUp || bDown)
	{
		if (Flow.GetTab() == EShopTab::Weapons) { Flow.Move(bDown ? 1 : -1); }
		return FReply::Handled();
	}
	if (Event.IsRepeat()) { return FReply::Unhandled(); }
	if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) { Confirm(); return FReply::Handled(); }
	if (Key == EKeys::Q || Key == EKeys::Gamepad_LeftShoulder) { Flow.MoveTab(-1); return FReply::Handled(); }
	if (Key == EKeys::E || Key == EKeys::Gamepad_RightShoulder) { Flow.MoveTab(1); return FReply::Handled(); }
	return FReply::Unhandled();
}

FReply SShopSide::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	return Flow.GetTab() == EShopTab::Weapons && Event.GetEffectingButton() == EKeys::LeftMouseButton ? FReply::Handled().CaptureMouse(SharedThis(this)) : FReply::Unhandled();
}

FReply SShopSide::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!HasMouseCapture()) { return FReply::Unhandled(); }
	Flow.Turn(-0.5f * static_cast<float>(Event.GetCursorDelta().X));
	return FReply::Handled();
}

FReply SShopSide::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	return HasMouseCapture() ? FReply::Handled().ReleaseMouseCapture() : FReply::Unhandled();
}

FMenyUtsnitt SShopSide::GetView() const
{
	FMenyUtsnitt View;
	const FHordeWeapon* Weapon = GetWeapon();
	// De andre fanene har varene i midten, og en figur ville staatt bak dem.
	View.bEmpty = !Weapon || !UHordeRoster::HasWeaponModel(*Weapon);
	if (View.bEmpty) { return View; }
	View.Shot = FVector(560.0, 0.02, 116.0);
	View.Subject = Weapon->Id;
	View.Yaw = Flow.GetYaw();
	return View;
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
	else if (Flow.GetTab() == EShopTab::Weapons) { Trade(); }
	else { Exchange(); }
}

void SShopSide::Buy(int32 Index)
{
	const TConstArrayView<FShopItem> Items = FWallet::GetItems();
	if (Flow.GetTab() != EShopTab::Supplies || !Items.IsValidIndex(Index)) { return; }
	Flow.Mark(Index);
	if (UHordeProgress* Progress = UHordeProgress::Get(Owner.Get())) { PlayEffect(Progress->Buy(Items[Index].Id)); }
}

void SShopSide::Exchange()
{
	UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
	if (Progress && Progress->Exchange(GetExchange()))
	{
		Flow.ClearExchange();
		PlayEffect(true);
	}
}

const FSummonBook& SShopSide::GetBook() const
{
	static const FSummonBook Empty;
	const UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
	return Progress ? Progress->GetSummons() : Empty;
}

const FHordeWeapon* SShopSide::GetWeapon() const
{
	return Flow.GetTab() == EShopTab::Weapons && Weapons.IsValidIndex(Flow.GetMarked()) ? UHordeRoster::Get().FindWeapon(Weapons[Flow.GetMarked()]) : nullptr;
}

bool SShopSide::CanTrade() const
{
	const FHordeWeapon* Weapon = GetWeapon();
	return Weapon && (GetBook().CanTemper(GetWallet(), Weapon->Id) || GetBook().CanBuyFourStar(GetWallet(), Pool, Weapon->Id));
}

void SShopSide::Trade()
{
	const FHordeWeapon* Weapon = GetWeapon();
	UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
	if (!Weapon || !Progress) { return; }
	PlayEffect(GetBook().Weapons.Contains(Weapon->Id) ? Progress->Temper(Weapon->Id) : Progress->BuyFourStar(Weapon->Id));
}

void SShopSide::PlayEffect(bool bWentThrough) const
{
	const UWorld* World = Owner.IsValid() ? Owner->GetWorld() : nullptr;
	UHordeLyd* Sounds = World && bWentThrough ? World->GetSubsystem<UHordeLyd>() : nullptr;
	if (Sounds) { Sounds->Play(ELyd::ShopBuy); }
}

// --- Innholdet ---

TSharedRef<SWidget> SShopSide::BuildTabs()
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (const EShopTab Tab : { EShopTab::Supplies, EShopTab::Weapons, EShopTab::Moonglass })
	{
		const TSharedRef<STextBlock> Label = Text(Tab == EShopTab::Supplies ? GameText::Supplies : Tab == EShopTab::Weapons ? GameText::Weapons : GameText::Moonglass, Body(19.f, EWeight::Medium), Cream());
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
	FName Sign;
	const TCHAR* Image = TEXT("");
	FLinearColor Tint = VareTegning::GetWarm();
	const TCHAR* Name = TEXT("");
	const TCHAR* Description = TEXT("");
	FString Amount;
	switch (Id)
	{
	case EShopItem::BoonPower: Sign = TEXT("Power"); Name = GameText::BoonPower; Description = GameText::BoonPowerText; Amount = GameText::OneRun; break;
	case EShopItem::BoonVitality: Sign = TEXT("Vitality"); Name = GameText::BoonVitality; Description = GameText::BoonVitalityText; Amount = GameText::OneRun; break;
	case EShopItem::Embers: Image = TEXT("embers_320"); Tint = VareTegning::GetFire(); Name = GameText::Embers; Description = GameText::EmbersText; Amount = GameText::Times(ShopRules::EmbersAmount); break;
	default: Image = TEXT("shards_320"); Tint = VareTegning::GetShard(); Name = GameText::Shard; Description = GameText::ShardText; Amount = GameText::Times(1); break;
	}
	const TSharedRef<SHorizontalBox> Price = SNew(SHorizontalBox);
	if (Item.bReady)
	{
		// Paa den gule stripen faar stjernen moerk kant og tallet moerk farge, ellers drukner de.
		auto Filled = [this, Id, Index] { return Flow.GetMarked() == Index && GetWallet().CanBuy(Id); };
		Price->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
		[
			SNew(SMenyTegning).Size(FVector2D(48.0, 48.0)).Draw([Brush = ValutaDeler::GetBrush(TEXT("starlight_80")), Filled](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FVector2f Center = FVector2f(Geometry.GetLocalSize()) * 0.5f;
				if (Filled())
				{
					for (int32 Corner = 0; Corner < 8; ++Corner)
					{
						const float Angle = UE_PI * 0.25f * Corner;
						VareTegning::DrawPicture(Out, Layer, Geometry, *Brush, Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * 1.8f, 48.f, FLinearColor(0.f, 0.f, 0.f, 0.8f * Fade));
					}
				}
				VareTegning::DrawPicture(Out, Layer + 1, Geometry, *Brush, Center, 48.f, FLinearColor(1.f, 1.f, 1.f, Fade));
			})
		];
		const TSharedRef<STextBlock> Number = Text(FString::FormatAsNumber(Item.Price), Body(22.f, EWeight::SemiBold), Cream());
		Number->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([this, Id, Filled] { return FSlateColor(Filled() ? FLinearColor(FColor(0x17, 0x18, 0x2E)) : Cream(GetWallet().CanBuy(Id) ? 1.f : 0.5f)); }));
		Price->AddSlot().AutoWidth().VAlign(VAlign_Center) [ Number ];
	}
	else
	{
		Price->AddSlot().AutoWidth().VAlign(VAlign_Center) [ Text(GameText::ComingSoon, Body(18.f, EWeight::Medium), Cream(0.65f)) ];
	}
	return SNew(SMenyVare)
		.Marked_Lambda([this, Index] { return Flow.GetMarked() == Index; })
		.Usable_Lambda([this, Id] { return GetWallet().CanBuy(Id); })
		.Ready(Item.bReady)
		.Sign(Sign)
		.Image(Image)
		.Tint(Tint)
		.Name(Name)
		.Amount(Amount)
		.Description(Description)
		.Status_Lambda([this, Item]
		{
			const FWallet& Wallet = GetWallet();
			if (!Item.bReady || Wallet.GetSpendable(Item) >= Item.Price) { return T(GameText::Owned(Wallet.GetOwned(Item.Id))); }
			return T(Wallet.Starlight >= Item.Price ? GameText::NeedsEarned : GameText::NotEnough);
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

TSharedRef<SWidget> SShopSide::BuildWeapons()
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (int32 Index = 0; Index < Weapons.Num(); ++Index)
	{
		const FName Id = Weapons[Index];
		List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
		[
			SNew(SMenyKnapp)
			.Size(24.f)
			.Text(T(UHordeRoster::Get().FindWeapon(Id)->Name))
			.Note_Lambda([this, Id] { return GetBook().Weapons.Contains(Id) ? T(GameText::OwnedMark) : T(GameText::ShardCount(SummonRules::ChosenWeaponShards)); })
			.Marked_Lambda([this, Index] { return Flow.GetMarked() == Index; })
			.OnMark_Lambda([this, Index] { Flow.Mark(Index); })
			.OnPress_Lambda([this, Index] { Flow.Mark(Index); })
		];
	}
	return List;
}

TSharedRef<SWidget> SShopSide::BuildWeaponDetails()
{
	// Alt leses av det markerte vaapenet, saa ingenting bygges paa nytt naar man blar.
	auto Line = [this](const FSlateFontInfo& Font, const FLinearColor& Tint, TFunction<FString(const FHordeWeapon&)> Read)
	{
		const TSharedRef<STextBlock> Block = Text(FString(), Font, Tint);
		Block->SetAutoWrapText(true);
		Block->SetText(TAttribute<FText>::CreateLambda([this, Read = MoveTemp(Read)] { const FHordeWeapon* Weapon = GetWeapon(); return Weapon ? T(Read(*Weapon)) : FText::GetEmpty(); }));
		return Block;
	};
	auto Steps = [this](const FHordeWeapon& Weapon) { return GetBook().GetTemper(Weapon.Id); };
	auto Percent = [](int32 Step) { return FMath::RoundToInt32(100.f * SummonRules::TemperDamage * Step); };
	auto Action = [this, Steps](const FHordeWeapon& Weapon) -> FString
	{
		if (!GetBook().Weapons.Contains(Weapon.Id)) { return GameText::GetFor(SummonRules::ChosenWeaponShards); }
		return Steps(Weapon) + 1 < SummonRules::MaxCopies ? GameText::TemperFor(SummonRules::TemperShards) : FString(GameText::FullyTempered);
	};
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight() [ Line(Heading(42.f, 10), Cream(), [](const FHordeWeapon& Weapon) { return Weapon.Name; }) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
		[
			SNew(SMenyTegning).Size(FVector2D(300.0, 34.0)).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FHordeWeapon* Weapon = GetWeapon();
				for (int32 Star = 0; Weapon && Star < Weapon->Rarity; ++Star) { DrawStar(Out, Layer, Geometry, FVector2f(14.f + 38.f * Star, 17.f), 14.f, Rarity(Weapon->Rarity, Fade)); }
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f) [ Line(Body(17.f, EWeight::SemiBold), Gold(), [](const FHordeWeapon& Weapon) { return MenyFigurer::GetWeaponKind(Weapon.Hold); }) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 22.f, 0.f, 0.f) [ Line(Body(20.f), Cream(), [](const FHordeWeapon& Weapon) { return WeaponRules::GetText(WeaponRules::GetEffect(Weapon.Id)); }) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 34.f, 0.f, 0.f) [ Text(GameText::Temper, Heading(22.f, 20), Gold()) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
		[
			SNew(SMenyTegning).Size(FVector2D(220.0, 48.0)).Draw([this, Steps](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FHordeWeapon* Weapon = GetWeapon();
				for (int32 Step = 0; Weapon && Step < SummonRules::MaxCopies - 1; ++Step)
				{
					const FVector2f Place(24.f + 62.f * Step, 24.f);
					if (Step < Steps(*Weapon)) { DrawDiamond(Out, Layer, Geometry, Place, 17.f, Gold(Fade)); }
					DrawDiamondLine(Out, Layer + 1, Geometry, Place, 22.f, Gold(0.8f * Fade), 1.8f);
				}
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
		[
			Line(Body(18.f), Cream(), [Steps, Percent](const FHordeWeapon& Weapon)
			{
				const int32 Now = Steps(Weapon);
				return Now + 1 < SummonRules::MaxCopies ? GameText::TemperChange(Percent(Now), Percent(Now + 1)) : GameText::MoreDamage(Percent(Now));
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 40.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ ValutaDeler::Icon(TEXT("shards_320"), 52.f) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f) [ ValutaDeler::Amount(Body(18.f, EWeight::SemiBold), [this] { return GameText::YourShards(GetWallet().Shards); }) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
		[
			SNew(SBox).HeightOverride(64.f)
			[
				SNew(SMenyKnapp)
				.Centered(true)
				.Size(20.f)
				.Text_Lambda([this, Action] { const FHordeWeapon* Weapon = GetWeapon(); return Weapon ? T(Action(*Weapon)) : FText::GetEmpty(); })
				.Usable_Lambda([this] { return CanTrade(); })
				.OnPress_Lambda([this] { Trade(); })
			]
		];
}

TSharedRef<SWidget> SShopSide::BuildMoonglass()
{
	auto Card = [](const FLinearColor& Tint, float Strength, const FLinearColor& Line, float Thickness) -> TSharedRef<SWidget>
	{
		return SNew(SMenyTegning).Draw([=](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
		{
			VareTegning::DrawFrame(Out, Layer, Geometry, FVector2f::ZeroVector, Geometry.GetLocalSize(), Tint, Strength, Line, Thickness, Fade);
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
		+ SOverlay::Slot() [ Card(VareTegning::GetWarm(), 0.36f, Gold(), 2.5f) ]
		+ SOverlay::Slot().VAlign(VAlign_Center).Padding(44.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ ValutaDeler::Icon(TEXT("moonglass_160"), 108.f) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f) [ SNew(SBox).WidthOverride(200.f) [ ValutaDeler::Amount(Heading(43.f, 10), Chosen) ] ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 24.f, 0.f)
			[
				SNew(SMenyTegning).Size(FVector2D(72.0, 24.0)).Draw([](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
				{
					DrawArrow(Out, Layer, Geometry, FVector2f(2.f, 12.f), 66.f, Gold(Fade));
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ ValutaDeler::Icon(TEXT("starlight_160"), 100.f) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f, 0.f, 0.f) [ SNew(SBox).WidthOverride(200.f) [ ValutaDeler::Amount(Heading(43.f, 10), Chosen) ] ]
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
	struct FPack { int32 Moons; int32 Amount; int32 Price; };
	static const FPack Packs[] = { { 1, 100, 10 }, { 2, 500, 50 }, { 3, 1000, 100 }, { 4, 3000, 300 } };
	const TSharedRef<SHorizontalBox> Shelf = SNew(SHorizontalBox);
	for (const FPack& Pack : Packs)
	{
		Shelf->AddSlot().AutoWidth().Padding(&Pack == Packs ? 0.f : 40.f, 0.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(385.f).HeightOverride(348.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot() [ Card(VareTegning::GetMoon(), 0.16f + 0.03f * Pack.Moons, Gold(0.45f), 1.f) ]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
				[
					SNew(SMenyTegning).Size(FVector2D(385.0, 240.0)).Draw([Brush = ValutaDeler::GetBrush(TEXT("moon_320")), Moons = VareTegning::GetMoons(Pack.Moons, FVector2f(192.5f, 126.f))](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
					{
						for (const FVector2f& Center : Moons.Centers)
						{
							VareTegning::DrawMotif(Out, Layer, Geometry, Center, Moons.Radius, VareTegning::GetMoon(), Fade);
							VareTegning::DrawPicture(Out, Layer + 2, Geometry, *Brush, Center, 1.92f * Moons.Radius, FLinearColor(1.f, 1.f, 1.f, Fade));
						}
					})
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 12.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(FString::FormatAsNumber(Pack.Amount), Heading(37.f, 10), Cream()) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center) [ Text(GameText::Kroner(Pack.Price), Body(18.f, EWeight::Medium), Cream(0.6f)) ]
				]
			]
		];
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom) [ Text(GameText::Exchange, Heading(27.f, 30), Gold()) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom) [ Text(GameText::EarnedOnly, Body(18.f), Cream(0.85f)) ]
		]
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
	/** Siden som er oppe. Kameraet og bildene spoer den. */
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
		.View = [](AMenyActor&)
		{
			const TSharedPtr<SShopSide> Page = Shown.Pin();
			return Page ? Page->GetView() : FMenyUtsnitt();
		} });

	static const TMeldt<FMenyBilde> Bought(FMenyBilde{ .Id = TEXT("20_shop_bought"), .After = TEXT("20_shop"), .Wait = 1.f, .Before = With([](SShopSide& Page) { Page.Confirm(); }) });
	static const TMeldt<FMenyBilde> Weapons(FMenyBilde{ .Id = TEXT("20_shop_weapons"), .After = TEXT("20_shop_bought"), .Wait = 3.f, .Before = With([](SShopSide& Page) { Page.GetFlow().ShowTab(EShopTab::Weapons); }) });
	// Kjoeper det foerste vaapenet, med Shards til overs til aa vise neste pris.
	static const TMeldt<FMenyBilde> Temper(FMenyBilde{ .Id = TEXT("20_shop_temper"), .After = TEXT("20_shop_weapons"), .Wait = 1.f, .Before = With([](SShopSide& Page) { Page.Confirm(); Page.GetFlow().Turn(60.f); }) });
	static const TMeldt<FMenyBilde> Moonglass(FMenyBilde{ .Id = TEXT("20_shop_moonglass"), .After = TEXT("20_shop_temper"), .Wait = 1.f,
		.Before = With([](SShopSide& Page) { Page.GetFlow().ShowTab(EShopTab::Moonglass); Page.SetExchangePercent(67); }) });
	static const TMeldt<FMenyBilde> Exchanged(FMenyBilde{ .Id = TEXT("20_shop_exchanged"), .After = TEXT("20_shop_moonglass"), .Wait = 1.f, .Before = With([](SShopSide& Page) { Page.Confirm(); }) });
}
