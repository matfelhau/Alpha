#include "MainPlaces.h"

namespace
{
	constexpr float Left = 118.f;
	constexpr float PlayTop = 290.f;
	constexpr float PlayHeight = 112.f;
	constexpr float RestTop = 418.f;
	constexpr float ColumnStep = 400.f;
	constexpr int32 MostInOne = 7;

	/** Hvor mange rader det er i hver kolonne under Play. */
	int32 GetNumRows(int32 Count)
	{
		const int32 Rest = FMath::Max(Count - 1, 1);
		return MainPlaces::HasColumns(Count) ? (Rest + 1) / 2 : Rest;
	}
}

bool MainPlaces::HasColumns(int32 Count) { return Count - 1 > MostInOne; }

MainPlaces::FRow MainPlaces::GetRow(int32 Index, int32 Count)
{
	FRow Row;
	if (Index <= 0)
	{
		Row.Place = FVector2f(Left, PlayTop);
		Row.Size = FVector2f(780.f, PlayHeight);
		Row.Text = 51.f;
		return Row;
	}
	const int32 NumRows = GetNumRows(Count);
	const float Step = FMath::Min(94.f, (ListBottom - RestTop) / NumRows);
	const int32 Place = Index - 1;
	Row.Place = FVector2f(Left + ColumnStep * (Place / NumRows), RestTop + Step * (Place % NumRows));
	Row.Size = FVector2f(HasColumns(Count) ? ColumnStep - 10.f : 780.f, Step - 6.f);
	// Fra 30 og opp foelger ikke skriften Text size, saa den faar alltid plass.
	Row.Text = FMath::Clamp(Step * 0.42f, 30.f, 38.f);
	return Row;
}

int32 MainPlaces::GetBeside(int32 Index, int32 Count, int32 Step)
{
	if (Index <= 0 || Index >= Count || Step == 0 || !HasColumns(Count)) { return Index; }
	const int32 NumRows = GetNumRows(Count);
	const bool bRight = Index - 1 >= NumRows;
	if (bRight == (Step > 0)) { return Index; }
	// Den hoeyre kolonnen kan vaere en rad kortere.
	return bRight ? Index - NumRows : FMath::Min(Index + NumRows, Count - 1);
}

float MainPlaces::GetScreenX(const FVector2f& Ground)
{
	const float Tangent = FMath::Tan(FMath::DegreesToRadians(Fov * 0.5f));
	const float Distance = static_cast<float>(Shot.X);
	return (Ground.Y + static_cast<float>(Shot.Y) * Distance * Tangent) / ((Distance + Ground.X) * Tangent);
}

TArray<FString> MainPlaces::SplitTitle(const FString& Title)
{
	FString First, Last;
	if (Title.Split(TEXT(" "), &First, &Last, ESearchCase::CaseSensitive, ESearchDir::FromEnd)) { return { First, Last }; }
	return { Title };
}
