#pragma once

#include "CoreMinimal.h"

struct FMenyKort;
class FKortOeyeblikk;
namespace RundeTegning { struct FPen; }

/** Det som tegnes rundt kortene. Alle maal er ved 1920 x 1080. */
namespace KortTegning
{
	/** Hele skjermen naar en powerup har naadd toppen. */
	void DrawMaxed(const RundeTegning::FPen& Pen, const FMenyKort& Card, const FKortOeyeblikk& Moment);
	/** Straalene bak kortet med 5 stjerner. Flaten er like stor som kortet. */
	void DrawRevealRays(const RundeTegning::FPen& Pen, const FKortOeyeblikk& Moment);
	/** De fem stjernene under kortet, en etter en. */
	void DrawRevealStars(const RundeTegning::FPen& Pen, const FKortOeyeblikk& Moment);
}
