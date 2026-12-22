#include "NaerBom.h"

int32 FNaerBom::Update(float DeltaSeconds, const FVector2f& Player, bool bHurt, TConstArrayView<FNaerFiende> Near)
{
	if (DeltaSeconds <= 0.f) { return 0; }
	Age += DeltaSeconds;
	if (bHurt || Age > ChainSeconds) { Chain = 0; }

	const FVector2f Move = Player - LastPlayer;
	const float Moved = Move.Size();
	LastPlayer = Player;
	if (!bPlaced || Moved > MaxMove) { Seen.Reset(); }
	bPlaced = true;
	const bool bRunning = Moved >= MinSpeed * DeltaSeconds && Moved <= MaxMove;
	const FVector2f Way = bRunning ? Move / Moved : FVector2f(0.f, 0.f);

	int32 New = 0;
	float Closest = Margin;
	TArray<FSett, TInlineAllocator<MaxNear>> Now;
	for (const FNaerFiende& Enemy : Near)
	{
		if (Now.Num() >= MaxNear) { break; }
		FSett& Next = Now.AddDefaulted_GetRef();
		Next.Id = Enemy.Id;
		Next.Offset = Enemy.Position - Player;
		Next.bDone = bHurt || Enemy.Gap <= 0.f;
		const FSett* Before = Seen.FindByPredicate([&Enemy](const FSett& Old) { return Old.Id == Enemy.Id; });
		if (!Before) { continue; }
		Next.bDone |= Before->bDone;
		// Begge maales langs veien hun loeper naa. Da teller det ikke aa snu.
		const bool bPassed = bRunning && FVector2f::DotProduct(Before->Offset, Way) > 0.f && FVector2f::DotProduct(Next.Offset, Way) <= 0.f;
		if (!bPassed || Next.bDone || Enemy.Gap > Margin) { continue; }
		Next.bDone = true;
		++New;
		if (Enemy.Gap <= Closest)
		{
			Closest = Enemy.Gap;
			Side = Next.Offset.GetSafeNormal();
			Heading = Way;
		}
	}
	Seen = MoveTemp(Now);
	if (New > 0)
	{
		Chain += New;
		Age = 0.f;
	}
	return New;
}
