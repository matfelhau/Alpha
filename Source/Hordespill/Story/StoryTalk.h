#pragma once

#include "CoreMinimal.h"

class AMenyActor;

/** Samtalene i historien, i ruten fra Meny/Samtale.h. */
namespace StoryTalk
{
	/** Starter runden som er valgt, med samtalen foerst naar det er en. Brukes i stedet for AMenyActor::StartRun. En runde som er klart, og den samme en gang til, starter rett. */
	HORDESPILL_API void Start(AMenyActor& Menu);
	/** Samtalen etter en klart runde, bare foerste gang den blir klart. false naar det ikke er noen, og da kalles ikke Done. */
	HORDESPILL_API bool Finish(AMenyActor& Menu, TFunction<void()> Done = nullptr);
}
