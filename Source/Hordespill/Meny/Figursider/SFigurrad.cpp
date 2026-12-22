#include "SFigurrad.h"

#include "InputCoreTypes.h"
#include "SFigurside.h"
#include "SideTegning.h"
#include "Widgets/Layout/SBox.h"

using namespace MenyStil;
using namespace SideTegning;

const FVector2f FFigurrad::Size(640.f, 120.f);

void FFigurrad::Draw(const RundeTegning::FPen& Pen) const
{
	const TArray<FFigurradvalg> Choices = Read();
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		const bool bHot = IsHovered(0, Index);
		const FVector2f Place(GetX(Index, Choices.Num()), 44.f);
		DrawSign(Pen, Choices[Index].Icon, Place, bHot ? 35.f : 31.f, Gold(bHot ? 1.f : 0.75f), bHot);
		RundeTegning::Put(Pen, Choices[Index].Label, Body(11.5f), Place.X, 98.f, EAlign::Center, Cream(bHot ? 1.f : 0.85f));
		// Tasten staar i hjoernet over tegnet, for teksten trenger hele bredden.
		RundeTegning::Put(Pen, FString::FromInt(Index + 1), Body(11.5f, EWeight::SemiBold), Place.X - 25.f, 20.f, EAlign::Center, Gold());
	}
}

TArray<FSidefelt> FFigurrad::GetFields() const
{
	TArray<FSidefelt> Fields;
	const int32 Count = Read().Num();
	for (int32 Index = 0; Index < Count; ++Index) { Fields.Add({ FVector2f(GetX(Index, Count) - 0.5f * Spacing, 0.f), FVector2f(Spacing, Size.Y), 0, Index }); }
	return Fields;
}

bool FFigurrad::OpenPage(int32 Index)
{
	const TArray<FFigurradvalg> Choices = Read();
	if (!Choices.IsValidIndex(Index)) { return false; }
	OnOpen(Choices[Index].Page);
	return true;
}

void SFigurrad::Construct(const FArguments&, const TSharedRef<FFigurrad>& InRow)
{
	Row = InRow;
	SetVisibility(EVisibility::SelfHitTestInvisible);
	// Litt til venstre for midten, saa aatte valg ikke naar bort til knappen i feltet til hoeyre.
	ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 96.f, 78.f)
	[
		SNew(SFigurside, InRow).Stage(FFigurrad::Size)
	];
}

FReply SFigurrad::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	if (Event.IsRepeat()) { return FReply::Unhandled(); }
	static const FKey Numbers[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight };
	static const FKey Pads[] = { EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Numbers); ++Index)
	{
		if (Event.GetKey() == Numbers[Index] || Event.GetKey() == Pads[Index]) { return Row->OpenPage(Index) ? FReply::Handled() : FReply::Unhandled(); }
	}
	return FReply::Unhandled();
}
