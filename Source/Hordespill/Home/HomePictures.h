#pragma once

#include "CoreMinimal.h"

struct FSlateBrush;

/** Store bilder til menyene. De ligger utenfor git, og null betyr at bildet mangler. Hvert bilde leses en gang. */
namespace HomePictures
{
	/** Content/Meny/Portrett/<id>_large.png, ellers den lille. Kvadratisk. */
	const FSlateBrush* FindPortrait(FName Character);
	/** Content/Meny/Nytt/<versjon>.jpg, klippet til flaten oeverst paa What's New. */
	const FSlateBrush* FindVersion(const FString& Version);
	/** Content/Meny/Story/<navn>.jpg. Klippet til flaten bildet staar i. */
	const FSlateBrush* FindStory(const TCHAR* Name);
}
