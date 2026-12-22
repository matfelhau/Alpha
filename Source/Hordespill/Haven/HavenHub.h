#pragma once

#include "../Meny/Figursider/Figurside.h"
#include "HavenSim.h"

/** En rad i listen over dem som er hjemme. */
struct FHavenPerson
{
	FSidefigur Figure;
	FString Doing;
	/** Hun har noe nytt aa si. */
	bool bTalk = false;
};

/** Forsiden i Haven: stedene til venstre, hvem som er hjemme til hoeyre, og nivaaet nederst. Midten er aapen, for der staar de. */
class HORDESPILL_API FHavenHub : public FFigurside
{
public:
	struct FView
	{
		int32 Runs = 0;
		FHavenBook Book;
		TArray<FHavenPerson> Home;
		/** Oensker paa tavlen som er klare til aa hentes. */
		int32 Rewards = 0;
		/** Huset bak siden. Uten bildet synes hagen. */
		const FSlateBrush* Picture = nullptr;
	};

	FHavenHub(const FView& InView, TFunction<void(EHavenPlace)> InPlace, TFunction<void(FName)> InPerson) : View(InView), OnPlace(MoveTemp(InPlace)), OnPerson(MoveTemp(InPerson)) {}

	virtual void Tick(float DeltaSeconds) override;
	virtual void DrawBehind(const RundeTegning::FPen& Pen) const override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;

	bool IsAtPeople() const { return bPeople; }
	int32 GetMarked() const { return Marked; }

private:
	enum class EState : uint8 { Locked, Choose, Open };
	EState GetState(EHavenPlace Place) const;
	void DrawPlaces(const RundeTegning::FPen& Pen) const;
	void DrawPeople(const RundeTegning::FPen& Pen) const;
	void DrawLevel(const RundeTegning::FPen& Pen) const;

	FView View;
	TFunction<void(EHavenPlace)> OnPlace;
	TFunction<void(FName)> OnPerson;
	bool bPeople = false;
	int32 Marked = 0;
	/** Det musa sist var over, saa den ikke tar over for tastaturet mens den ligger stille. */
	int32 LastHover = INDEX_NONE;
};

namespace HavenTegning
{
	/** Tegnet for et sted. Radius er halve hoeyden. */
	void DrawPlace(const RundeTegning::FPen& Pen, EHavenPlace Place, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness);
	/** Tegnet i en ruter. */
	void DrawPlaceSign(const RundeTegning::FPen& Pen, EHavenPlace Place, const FVector2f& Center, float Radius, const FLinearColor& Tint, bool bFilled);
	/** Bildet av figuren i en ruter, eller tegnet for elementet. */
	void DrawFace(const RundeTegning::FPen& Pen, const FSidefigur& Figure, const FVector2f& Center, float Radius, bool bMarked);
}
