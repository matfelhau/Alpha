#pragma once

#include "CoreMinimal.h"

namespace RundeTegning { struct FPen; }

/** Knappene sidene forstaar. Tastatur og kontroller gir de samme. */
enum class ESidetast : uint8 { Up, Down, Left, Right, Previous, Next, Confirm, Back, One, Two, Boon };

/** Et sted paa siden som kan klikkes, i maalene til siden (1920 x 1080). Action er sidens egen. */
struct FSidefelt
{
	FVector2f Place = FVector2f(0.f, 0.f);
	FVector2f Size = FVector2f(0.f, 0.f);
	int32 Action = 0;
	int32 Index = 0;

	bool Contains(const FVector2f& Point) const
	{
		return Point.X >= Place.X && Point.Y >= Place.Y && Point.X <= Place.X + Size.X && Point.Y <= Place.Y + Size.Y;
	}
	bool Is(int32 OtherAction, int32 OtherIndex) const { return Action == OtherAction && Index == OtherIndex; }
};

/**
 * En side som tegnes for haand paa en flate paa 1920 x 1080, uten egne widgets.
 * Siden vet ikke hvem som viser den: SFigurside gir den mus og taster, og svarene gaar ut gjennom sidens egne funksjoner.
 */
class HORDESPILL_API FFigurside
{
public:
	virtual ~FFigurside() = default;

	/** Kalles hver gang siden aapnes. */
	virtual void Open() {}
	virtual void Tick(float DeltaSeconds) { Clock += DeltaSeconds; }
	/** Moerket mellom spillverdenen og siden. Dekker hele vinduet, ogsaa utenfor 1920 x 1080. */
	virtual void DrawBehind(const RundeTegning::FPen& Pen) const;
	virtual void Draw(const RundeTegning::FPen& Pen) const = 0;

	/** Det oeverste feltet staar sist. */
	virtual TArray<FSidefelt> GetFields() const { return {}; }
	virtual void Press(const FSidefelt& Field) {}
	/** false naar siden ikke bruker tasten. Da er Back fri til aa lukke siden. */
	virtual bool Key(ESidetast Pressed) { return false; }
	/** Musa dras med knappen nede, i sidens maal. */
	virtual void Drag(const FVector2f& Delta) {}
	virtual void Scroll(float Steps) {}
	virtual void DoublePress() {}

	/** Musa er over dette feltet. */
	void SetHover(const TOptional<FSidefelt>& Field) { Hover = Field; }
	bool IsHovered(int32 Action, int32 Index) const { return Hover.IsSet() && Hover->Is(Action, Index); }
	const FSidefelt* FindField(const TArray<FSidefelt>& Fields, const FVector2f& Point) const;

protected:
	/** Sekunder siden siden ble laget. */
	float Clock = 0.f;

private:
	TOptional<FSidefelt> Hover;
};

/** Det alle sidene trenger aa vite om en figur. */
struct FSidefigur
{
	FName Id;
	FString Name;
	/** Tegnet og fargen. Tomt naar elementet ikke er bestemt. */
	FString Element;
	FLinearColor Tint = FLinearColor::White;
	/** Kan spilles naa. */
	bool bOwned = false;

	/** Fornavnet, til trange steder. */
	FString GetShortName() const
	{
		TArray<FString> Words;
		Name.ParseIntoArray(Words, TEXT(" "));
		return Words.Num() > 0 ? Words[0] : Name;
	}
};
