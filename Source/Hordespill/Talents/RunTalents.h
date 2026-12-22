#pragma once

#include "CoreMinimal.h"

/** Nivaaene spilleren har kjoept, slik runden bruker dem. */
namespace RunTalents
{
	/**
	 * Nivaaet til evnen hos figuren som spilles, ellers hos hjelperen som har den. 1 naar ingen har den, eller uten lagring.
	 * Leses naar runden starter, ikke i hvert bilde. -HordeTalents=3,5,5 bestemmer nivaaene til figuren som spilles, til bilder og proeving.
	 */
	int32 GetLevel(const UObject* WorldContext, FName Ability);
}
