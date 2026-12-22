#include "Skadetall.h"

float FSkadetall::GetShown() const
{
	return FMath::Clamp((FSkadetallListe::Life - Age) / (0.4f * FSkadetallListe::Life), 0.f, 1.f);
}

void FSkadetallListe::Reset()
{
	Numbers.Reset();
	Usual = 0.f;
	Added = 0;
}

FSkadetall* FSkadetallListe::MakeRoom(ESkadetall Sort)
{
	if (Numbers.Num() < MaxShown) { return &Numbers.AddDefaulted_GetRef(); }
	if (Sort != ESkadetall::Big) { return nullptr; }
	FSkadetall* Oldest = nullptr;
	for (FSkadetall& Number : Numbers)
	{
		if (Number.Sort != ESkadetall::Big && (!Oldest || Number.Age > Oldest->Age)) { Oldest = &Number; }
	}
	if (Oldest) { *Oldest = FSkadetall(); }
	return Oldest;
}

void FSkadetallListe::Add(TConstArrayView<FHordeHitMark> Marks, EMenyskadetall Wanted)
{
	for (const FHordeHitMark& Mark : Marks)
	{
		if (!Mark.bBurn && Mark.Source == EHordeDamage::Basic)
		{
			// Ned med en gang og sakte opp, saa de tunge treffene ikke blir det vanlige.
			Usual = Usual <= 0.f || Mark.Amount < Usual ? Mark.Amount : FMath::Lerp(Usual, Mark.Amount, 0.002f);
		}
		const ESkadetall Sort = Mark.bBurn ? ESkadetall::Burn : Usual > 0.f && Mark.Amount >= BigShare * Usual ? ESkadetall::Big : ESkadetall::Small;
		if (Wanted == EMenyskadetall::Off || (Wanted == EMenyskadetall::Big && Sort != ESkadetall::Big)) { continue; }
		FSkadetall* Number = MakeRoom(Sort);
		if (!Number) { continue; }
		Number->Position = Mark.Position;
		Number->Height = 2.f * Mark.Radius;
		Number->Amount = FMath::Max(1, FMath::RoundToInt32(Mark.Amount));
		Number->Sort = Sort;
		Number->Side = static_cast<float>(Added++ % 3 - 1);
	}
}

void FSkadetallListe::Step(float DeltaSeconds)
{
	for (int32 Index = Numbers.Num() - 1; Index >= 0; --Index)
	{
		Numbers[Index].Age += FMath::Max(0.f, DeltaSeconds);
		if (Numbers[Index].Age >= Life) { Numbers.RemoveAtSwap(Index, 1, EAllowShrinking::No); }
	}
}
