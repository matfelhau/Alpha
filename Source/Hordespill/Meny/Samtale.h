#pragma once

#include "CoreMinimal.h"
#include "Figursider/Samtaleside.h"

class AMenyActor;

/**
 * Aapner samtaleruten fra hvor som helst: i menyen, rett foer en runde, midt i den eller etterpaa.
 *
 *	Samtale::Open(Menu, { { Samtale::ReadFigure(Menu, TEXT("juniper")), TEXT("That sheep is wearing our bell.") } },
 *		{ .OnDone = [Owner = TWeakObjectPtr<AMenyActor>(&Menu)](bool bSkipped) { if (Owner.IsValid()) { Owner->StartRun(); } } });
 */
namespace Samtale
{
	inline const FName Page(TEXT("talk"));

	struct FAnswers
	{
		/** Plassen til replikken, og svaret spilleren valgte. */
		TFunction<void(int32 Line, int32 Choice)> OnReply;
		/** Siden er lukket, og menyen staar der den var. */
		TFunction<void(bool bSkipped)> OnDone;
		/** Samtalen er hjemme i Haven, og de andre som er der staar bak. */
		bool bHaven = false;
	};

	/** false naar det ikke er noe aa si, eller menyen ikke kan aapne en side akkurat naa. Da kalles ingenting. */
	HORDESPILL_API bool Open(AMenyActor& Menu, const TArray<FReplikk>& Lines, const FAnswers& Answers);
	/** Navnet, elementet og fargen. Tom for en figur som ikke finnes. */
	HORDESPILL_API FSidefigur ReadFigure(AMenyActor& Menu, FName Id);

	/** Den som snakker, None naar ingen samtale er oppe. */
	FName GetSpeaker();
	bool IsInHaven();
}
