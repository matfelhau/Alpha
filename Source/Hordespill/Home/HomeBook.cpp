#include "HomeBook.h"

#include "News.h"
#include "Profile.h"

void FHomeBook::Limit()
{
	News::Trim(*this);
	Steps = FMath::Max(0, Steps);
	if (!Name.IsEmpty()) { Name = Profile::CleanName(Name); }
}
