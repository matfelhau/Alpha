#include "CardDeck.h"

#include "CardPlan.h"

FString FDeckCard::GetKey() const
{
	return Special == INDEX_NONE ? FString(FCardPlan::GetKey(Card)) : FString(SpecialRules::GetCards()[Special].Id);
}

TArray<FDeckCard> FCardDeck::GetCards(FName Character)
{
	TArray<FDeckCard> Cards;
	for (int32 Index = 0; Index < FCardPlan::Num; ++Index) { Cards.Add({ static_cast<EHordeUpgrade>(Index), INDEX_NONE }); }
	const TConstArrayView<FSpecialCard> Specials = SpecialRules::GetCards();
	for (int32 Index = 0; Index < Specials.Num(); ++Index)
	{
		// Bare hennes eget Signature-kort. Hun kan ikke hjelpe seg selv.
		const bool bOwn = Character == Specials[Index].Owner;
		if (Specials[Index].Kind == ESpecialKind::Signature ? !bOwn : Specials[Index].Kind == ESpecialKind::Helper && bOwn) { continue; }
		Cards.Add({ EHordeUpgrade::Count, Index });
	}
	return Cards;
}

TArray<FString> FCardDeck::GetOut(FName Character) const
{
	TArray<FString> Out;
	const FString Id = Character.ToString();
	const FEntry* Entry = Entries.FindByPredicate([&Id](const FEntry& Each) { return Each.Character == Id; });
	if (!Entry) { return Out; }
	const TArray<FDeckCard> Cards = GetCards(Character);
	int32 In = Cards.Num();
	int32 Leveled = FCardPlan::Num;
	for (const FString& Key : Entry->Out)
	{
		const FDeckCard* Card = Cards.FindByPredicate([&Key](const FDeckCard& Each) { return Each.GetKey() == Key; });
		if (!Card || Out.Contains(Key) || In <= MinCards || (Card->IsLeveled() && Leveled <= MinLeveled)) { continue; }
		Out.Add(Key);
		--In;
		Leveled -= Card->IsLeveled() ? 1 : 0;
	}
	return Out;
}

bool FCardDeck::IsIn(FName Character, const FDeckCard& Card) const
{
	return !GetOut(Character).Contains(Card.GetKey());
}

int32 FCardDeck::GetNumIn(FName Character) const
{
	return GetCards(Character).Num() - GetOut(Character).Num();
}

bool FCardDeck::Toggle(FName Character, const FDeckCard& Card)
{
	const FString Id = Character.ToString();
	const FString Key = Card.GetKey();
	const bool bWasIn = IsIn(Character, Card);
	FEntry* Entry = Entries.FindByPredicate([&Id](const FEntry& Each) { return Each.Character == Id; });
	if (!Entry)
	{
		Entries.Add({ Id, {} });
		Entry = &Entries.Last();
	}
	Entry->Out.Remove(Key);
	if (!bWasIn) { return true; }
	Entry->Out.Add(Key);
	if (!IsIn(Character, Card)) { return true; }
	// Grensen er naadd.
	Entry->Out.Remove(Key);
	return false;
}

FString FCardDeck::Write() const
{
	FString Line;
	for (const FEntry& Entry : Entries)
	{
		if (Entry.Out.Num() == 0) { continue; }
		if (!Line.IsEmpty()) { Line += TEXT(";"); }
		Line += *Entry.Character;
		for (int32 Index = 0; Index < Entry.Out.Num(); ++Index)
		{
			Line += Index == 0 ? TEXT(":") : TEXT(",");
			Line += *Entry.Out[Index];
		}
	}
	return Line;
}

void FCardDeck::Read(const FString& Line)
{
	Entries.Reset();
	TArray<FString> Parts;
	Line.ParseIntoArray(Parts, TEXT(";"));
	for (const FString& Part : Parts)
	{
		TArray<FString> Sides;
		Part.ParseIntoArray(Sides, TEXT(":"));
		if (Sides.Num() != 2) { continue; }
		FEntry Entry;
		Entry.Character = Sides[0];
		Sides[1].ParseIntoArray(Entry.Out, TEXT(","));
		Entries.Add(Entry);
	}
}
