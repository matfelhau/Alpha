#include "EffektMesh.h"

void FEffektMesh::Begin(const FVector& InCamera)
{
	Camera = InCamera;
	Places.Reset();
	Colors.Reset();
	Places.Reserve(MaxRows * 2);
	Colors.Reserve(MaxRows * 2);
	UsedRows = 0;
}

void FEffektMesh::End()
{
	UsedRows = Places.Num() / 2;
	const FVector Last = UsedRows > 0 ? FVector(Places[Places.Num() - 1]) : FVector::ZeroVector;
	while (Places.Num() < MaxRows * 2) { Row(Last, Last, FColor(0, 0, 0)); }
}

void FEffektMesh::Row(const FVector& Left, const FVector& Right, const FColor& Color)
{
	Places.Add(Left);
	Places.Add(Right);
	Colors.Add(Color);
	Colors.Add(Color);
}

void FEffektMesh::Sheet(const FVector* Left, const FVector* Right, int32 Count, const FColor& Color, double Lift, double Grow)
{
	if (Count < 2 || !HasRoom(Count)) { return; }
	const FVector Off = Toward((Left[0] + Right[0]) * 0.5, Lift);
	FVector A = Left[0] + Off;
	FVector B = Right[0] + Off;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Side = (Left[Index] - Right[Index]).GetSafeNormal() * Grow;
		// Endene vokser ogsaa, langs formen.
		FVector Along = FVector::ZeroVector;
		if (Grow > 0.0 && Index == 0) { Along = (Left[0] + Right[0] - Left[1] - Right[1]).GetSafeNormal() * Grow; }
		else if (Grow > 0.0 && Index == Count - 1) { Along = (Left[Index] + Right[Index] - Left[Index - 1] - Right[Index - 1]).GetSafeNormal() * Grow; }
		A = Left[Index] + Off + Side + Along;
		B = Right[Index] + Off - Side + Along;
		if (Index == 0) { Pinch(A, B, Color); }
		Row(A, B, Color);
	}
	Pinch(A, B, Color);
}

void FEffektMesh::Ribbon(const FVector* Path, const double* Widths, int32 Count, const FColor& Color, double Lift, double Grow)
{
	if (Count < 2 || !HasRoom(Count)) { return; }
	FVector A = Path[0];
	FVector B = Path[0];
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Out = (Camera - Path[Index]).GetSafeNormal();
		const FVector Along = Path[FMath::Min(Index + 1, Count - 1)] - Path[FMath::Max(Index - 1, 0)];
		const FVector Side = FVector::CrossProduct(Along, Out).GetSafeNormal() * (Widths[Index] + Grow);
		A = Path[Index] + Out * Lift + Side;
		B = Path[Index] + Out * Lift - Side;
		if (Index == 0) { Pinch(A, B, Color); }
		Row(A, B, Color);
	}
	Pinch(A, B, Color);
}

void FEffektMesh::Pill(const FVector& Foot, const FVector& Top, double HalfWide, const FColor& Low, const FColor& High, double Lift, double Grow)
{
	constexpr int32 Count = 8;
	if (!HasRoom(Count)) { return; }
	const FVector Out = (Camera - Foot).GetSafeNormal();
	const FVector Axis = (Top - Foot).GetSafeNormal();
	const FVector Side = FVector::CrossProduct(Axis, Out).GetSafeNormal();
	const double Round = HalfWide + Grow;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// Fire rader i hver ende, fra spissen og til full bredde.
		const bool bTop = Index >= Count / 2;
		const double Angle = UE_DOUBLE_HALF_PI * (bTop ? Count - 1 - Index : Index) / (Count / 2 - 1);
		const double Inset = Round * (1.0 - FMath::Cos(Angle)) - Grow;
		const FVector Middle = (bTop ? Top - Axis * Inset : Foot + Axis * Inset) + Out * Lift;
		const FVector Wide = Side * (Round * FMath::Sin(Angle));
		Row(Middle + Wide, Middle - Wide, bTop ? High : Low);
	}
}

void FEffektMesh::Disc(const FVector& Center, double Radius, const FColor& Color, double Lift, int32 Count)
{
	if (Count < 3 || !HasRoom(Count)) { return; }
	const FVector Out = (Camera - Center).GetSafeNormal();
	const FVector Up = FVector::CrossProduct(Out, FVector(0.0, 1.0, 0.0)).GetSafeNormal();
	const FVector Side = FVector::CrossProduct(Up, Out);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const double Angle = UE_DOUBLE_PI * Index / (Count - 1);
		const FVector Middle = Center + Out * Lift - Up * (Radius * FMath::Cos(Angle));
		const FVector Wide = Side * (Radius * FMath::Sin(Angle));
		Row(Middle + Wide, Middle - Wide, Color);
	}
}

FColor FEffektMesh::Paint(const FColor& Color)
{
	const FLinearColor Linear(Color);
	auto Channel = [](float Value) { return static_cast<uint8>(FMath::RoundToInt(FMath::Sqrt(Value) * 255.f)); };
	// Alfa er selvlysningen delt paa 4. Saa mye som dette gir rene farger uten strek fra PP_Toon.
	return FColor(Channel(Linear.R), Channel(Linear.G), Channel(Linear.B), 32);
}

void FEffektMesh::FillTriangles(int32 Rows, TArray<int32>& Out)
{
	Out.Reset();
	Out.Reserve((Rows - 1) * 6);
	for (int32 Index = 0; Index + 1 < Rows; ++Index)
	{
		const int32 At = Index * 2;
		Out.Add(At);
		Out.Add(At + 1);
		Out.Add(At + 2);
		Out.Add(At + 2);
		Out.Add(At + 1);
		Out.Add(At + 3);
	}
}

void FEffektMesh::FillShown(TArray<int32>& Out) const
{
	TArray<int32> All;
	FillTriangles(FMath::Max(1, UsedRows), All);
	Out.Reset();
	for (int32 Index = 0; Index < All.Num(); Index += 3)
	{
		const FVector& A = Places[All[Index]];
		const FVector& B = Places[All[Index + 1]];
		const FVector& C = Places[All[Index + 2]];
		if (FVector::CrossProduct(B - A, C - A).Size() < 1e-3) { continue; }
		for (int32 Corner = 0; Corner < 3; ++Corner) { Out.Add(All[Index + Corner]); }
	}
}
