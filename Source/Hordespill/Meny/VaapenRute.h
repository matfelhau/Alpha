#pragma once

#include "Figursider/ElementRom.h"

/** Den moerke ruten med gullkant bak vaapenet paa Weapon-fanen, som ren logikk. Kameraet ser langs +X. */
namespace VaapenRute
{
	/** Cm fra midten til spissen oeverst, og hvor bred den er i forhold. */
	inline constexpr double Tall = 114.0;
	inline constexpr double Slim = 0.86;
	/** Saa langt bak vaapenet at det kan snu seg uten aa gaa gjennom ruten. */
	inline constexpr double Behind = 90.0;

	/** Midten av vaapenet: midt i aapningen mellom listen og fanene, og litt over midten av skjermen. */
	inline const FVector WeaponPlace(0.0, -18.7, 145.0);
	/** Midten av ruten. Flyttet litt ut fra midten av skjermen, for den staar lenger unna og skal vaere rett bak vaapenet. */
	inline const FVector PlatePlace(Behind, -19.7, 148.5);

	/** Fylt rute, to svake ruter inni, gullkanten med en tynn linje paa hver side, og en liten rute i hvert hjoerne. Midten er i origo. */
	HORDESPILL_API void Build(ElementRom::FFlate& Out, const FLinearColor& Tint);
}
