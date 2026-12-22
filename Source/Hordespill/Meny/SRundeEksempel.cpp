#include "SRundeEksempel.h"

#include "../Fiender/EnemyText.h"
#include "HudLag.h"
#include "MenyActor.h"
#include "MenyInnstillinger.h"
#include "MenyStil.h"
#include "RundeVisning.h"
#include "SMenyTegning.h"
#include "SRundeHud.h"
#include "Widgets/SOverlay.h"

namespace RundeEksempelPriv
{
	/** Bildet er litt forstoerret fra foer, saa det ogsaa kan vises lenger unna. */
	constexpr float BaseZoom = 1.25f;
	/** Saa ofte tallene kommer, og saa lenge de staar. */
	constexpr float Beat = 1.6f;
	constexpr float NumberLife = 1.1f;

	struct FEksempeltall
	{
		/** Andel av bildet. */
		FVector2f Place;
		int32 Amount;
		ESkadetall Sort;
	};

	const FEksempeltall Numbers[] = {
		{ FVector2f(0.575f, 0.37f), 74, ESkadetall::Big },
		{ FVector2f(0.628f, 0.45f), 28, ESkadetall::Small },
		{ FVector2f(0.587f, 0.50f), 31, ESkadetall::Small },
		{ FVector2f(0.545f, 0.56f), 67, ESkadetall::Big },
		{ FVector2f(0.593f, 0.61f), 6, ESkadetall::Burn },
		{ FVector2f(0.677f, 0.53f), 25, ESkadetall::Small },
		{ FVector2f(0.570f, 0.72f), 80, ESkadetall::Big },
	};
}

void SRundeEksempel::Construct(const FArguments& Args, AMenyActor* InOwner)
{
	Owner = InOwner;
	SetCanTick(true);
	SetVisibility(EVisibility::HitTestInvisible);
	SetClipping(EWidgetClipping::ClipToBounds);

	const TSharedRef<FRundeVisning> NewView = MakeShared<FRundeVisning>();
	View = NewView;
	View->Shown = 1.f;
	View->Health = View->SettledHealth = View->TrailHealth = 74.f;
	View->MaxHealth = 100.f;
	View->Level = 9;
	View->Exp = 0.64f;
	View->ExpLeft = 31;
	View->Kills = 612;
	View->RunTime = 252.f;
	const TCHAR* const Icons[] = { TEXT("Power"), TEXT("Tempo"), TEXT("Vitality"), TEXT("Swift") };
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Icons)); ++Index)
	{
		FRundePowerup& Powerup = View->Powerups.AddDefaulted_GetRef();
		Powerup.Icon = Icons[Index];
		Powerup.Level = 4 - Index;
	}
	FRundeBoss Boss;
	Boss.Name = EnemyText::GetName(EHordeKind::MotherLantern);
	Boss.Time = 360.f;
	View->Timeline.Update(View->RunTime, MakeArrayView(&Boss, 1));
	FRundeEvne& First = View->Abilities.AddDefaulted_GetRef();
	First.Icon = TEXT("Trail");
	First.Key = TEXT("Q");
	FRundeEvne& Second = View->Abilities.AddDefaulted_GetRef();
	Second.Icon = TEXT("Burst");
	Second.Key = TEXT("E");
	Second.Cooldown = 12.f;
	Second.Left = 4.f;

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SMenyTegning).Draw([this](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				const FVector2f Size = Geometry.GetLocalSize();
				const FSlateBrush* Image = Owner.IsValid() ? Owner->GetPreviewImage() : nullptr;
				if (!Image)
				{
					// Bildet ligger utenfor git. Uten det blir bakgrunnen en enkel eng.
					MenyStil::DrawGradient(Out, Layer, Geometry, FVector2f::ZeroVector, Size, FLinearColor(FColor(0x6E, 0x8F, 0x35)).CopyWithNewOpacity(Fade), FLinearColor(FColor(0x4A, 0x72, 0x2B)).CopyWithNewOpacity(Fade), false);
					return;
				}
				const FVector2f Large = Size * View->Zoom;
				const FVector2f Offset = (Size - Large) * 0.5f + Shake * Size.Y;
				FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(Large, FSlateLayoutTransform(Offset)), Image, ESlateDrawEffect::None, FLinearColor::White.CopyWithNewOpacity(Fade));
			})
		]
		+ SOverlay::Slot() [ SNew(SRundeHud, NewView).Layers(FRundeLagListe::MakeSample(InOwner)) ]
	];
}

void SRundeEksempel::Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds)
{
	using namespace RundeEksempelPriv;
	SCompoundWidget::Tick(Geometry, Time, DeltaSeconds);
	if (!Owner.IsValid()) { return; }
	const FMenyInnstillinger& Settings = Owner->GetSettings();
	const TArray<EMenyinnstilling> Rows = FMenyInnstillinger::GetRows(Owner->GetFlow().GetSettingsTab());
	const int32 Marked = Owner->GetFlow().GetMarked();
	const EMenyinnstilling Row = Rows.IsValidIndex(Marked) ? Rows[Marked] : EMenyinnstilling::Count;
	const float Step = FMath::Min(DeltaSeconds, 0.05f);
	Clock = FMath::Fmod(Clock + Step, 600.f);

	View->Places = Settings.Places;
	View->Zoom = FMath::Lerp(View->Zoom, BaseZoom / FMenyInnstillinger::GetCameraScale(Settings.CameraDistance), 1.f - FMath::Exp(-8.f * Step));
	const float Age = FMath::Fmod(Clock, Beat);
	View->Numbers.Reset();
	for (const FEksempeltall& Number : Numbers)
	{
		if (Age > NumberLife || Settings.DamageNumbers == EMenyskadetall::Off || (Settings.DamageNumbers == EMenyskadetall::Big && Number.Sort != ESkadetall::Big)) { continue; }
		FRundeTall& Shown = View->Numbers.AddDefaulted_GetRef();
		Shown.Place = FVector2f(0.5f, 0.5f) + (Number.Place - FVector2f(0.5f, 0.5f)) * View->Zoom;
		Shown.Amount = Number.Amount;
		Shown.Sort = Number.Sort;
		Shown.Rise = Age / NumberLife;
		Shown.Shown = FMath::Clamp((NumberLife - Age) / 0.35f, 0.f, 1.f);
	}
	// Ristingen vises bare naar raden er markert. Ellers er bildet i ro.
	const float Kick = Row == EMenyinnstilling::ScreenShake ? 0.02f * FMath::Exp(-7.f * Age) * Settings.ScreenShake / 100.f : 0.f;
	Shake = FVector2f(FMath::Sin(Clock * 71.f), FMath::Cos(Clock * 59.f)) * Kick;
	// Det samme for den rolige skjermen: borte og fram igjen.
	const bool bCalm = Row == EMenyinnstilling::QuietHud && Settings.Parts[FMenyInnstillinger::GetPart(EMenyinnstilling::QuietHud)] && FMath::Fmod(Clock, 5.f) > 2.5f;
	View->Awake = FMath::FInterpConstantTo(View->Awake, bCalm ? 0.f : 1.f, Step, bCalm ? 1.3f : 6.f);
}
