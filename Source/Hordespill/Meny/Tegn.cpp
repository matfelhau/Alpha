#include "Tegn.h"

#include "Framework/Application/SlateApplication.h"
#include "Rendering/RenderingCommon.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace TegnPriv
{
	using namespace Tegn;

#include "TegnData.inl"

	struct FMesh
	{
		TArray<FSlateVertex> Corners;
		TArray<SlateIndex> Faces;
	};

	/** Flaten, og en kant paa en piksel som toner ut, saa den ikke blir hakkete. */
	void Add(FMesh& Mesh, const FShape& Shape, const FSlateRenderTransform& Transform, const FVector2f& Image, const FVector2f& Center, float Scale, float Soft, const FLinearColor& Tint)
	{
		const int32 First = Mesh.Corners.Num();
		const int32 Num = Shape.Points.Num() / 2;
		const FColor Solid = Tint.ToFColor(true);
		const FColor Clear = Tint.CopyWithNewOpacity(0.f).ToFColor(true);
		auto At = [&](int32 Index) { return Center + FVector2f(Shape.Points[Index * 2], Shape.Points[Index * 2 + 1]) * Scale; };
		for (int32 Index = 0; Index < Num; ++Index) { Mesh.Corners.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, At(Index), Image, Solid)); }
		for (const uint16 Corner : Shape.Faces) { Mesh.Faces.Add(static_cast<SlateIndex>(First + Corner)); }

		int32 Start = 0;
		for (const uint16 Count : Shape.Rings)
		{
			const int32 Outer = Mesh.Corners.Num();
			for (int32 Step = 0; Step < Count; ++Step)
			{
				const FVector2f Here = At(Start + Step);
				const FVector2f In = (Here - At(Start + (Step + Count - 1) % Count)).GetSafeNormal();
				const FVector2f On = (At(Start + (Step + 1) % Count) - Here).GetSafeNormal();
				// Ut fra flaten. I spisse hjoerner maa den lenger ut, men ikke uten grense.
				const FVector2f Away = FVector2f(In.Y + On.Y, -In.X - On.X).GetSafeNormal();
				const float Turn = FMath::Max(0.4f, Away.X * On.Y - Away.Y * On.X);
				Mesh.Corners.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, Here + Away * (Soft / Turn), Image, Clear));
			}
			for (int32 Step = 0; Step < Count; ++Step)
			{
				const int32 Next = (Step + 1) % Count;
				for (const int32 Corner : { First + Start + Step, First + Start + Next, Outer + Next, First + Start + Step, Outer + Next, Outer + Step }) { Mesh.Faces.Add(static_cast<SlateIndex>(Corner)); }
			}
			Start += Count;
		}
	}
}

const Tegn::FSign* Tegn::Find(FName Name)
{
	static const TMap<FName, const FSign*> Known = []
	{
		TMap<FName, const FSign*> All;
		for (const FSign& Sign : TegnPriv::Signs) { All.Add(FName(Sign.Name), &Sign); }
		return All;
	}();
	const FSign* const* Sign = Known.Find(Name);
	return Sign ? *Sign : nullptr;
}

FLinearColor Tegn::GetShade(const FLinearColor& Tint)
{
	// Moerkere og litt mer mettet, som skyggen i valutaene.
	FLinearColor Parts = Tint.LinearRGBToHSV();
	Parts.G = FMath::Min(1.f, Parts.G * 1.22f);
	Parts.B *= 0.7f;
	return Parts.HSVToLinearRGB().CopyWithNewOpacity(Tint.A);
}

bool Tegn::Draw(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Scale, FName Name, const FLinearColor& Tint)
{
	const FSign* const Sign = Find(Name);
	if (!Sign) { return false; }
	const FSlateResourceHandle Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("GenericWhiteBox"));
	const FSlateShaderResourceProxy* const Proxy = Handle.GetResourceProxy();
	if (!Proxy) { return true; }
	// Det hvite bildet deler tekstur med andre.
	const FVector2f White = Proxy->StartUV + Proxy->SizeUV * 0.5f;
	const FSlateRenderTransform& Transform = Geometry.GetAccumulatedRenderTransform();
	const float Soft = 1.f / FMath::Max(0.1f, Geometry.Scale);
	TegnPriv::FMesh Mesh;
	TegnPriv::Add(Mesh, Sign->Light, Transform, White, Center, Scale, Soft, Tint);
	TegnPriv::Add(Mesh, Sign->Shade, Transform, White, Center, Scale, Soft, GetShade(Tint));
	FSlateDrawElement::MakeCustomVerts(Out, Layer, Handle, Mesh.Corners, Mesh.Faces, nullptr, 0, 0);
	return true;
}
