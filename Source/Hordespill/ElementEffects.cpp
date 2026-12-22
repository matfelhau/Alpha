#include "ElementEffects.h"

#include "HordeRoster.h"

EHordeEffect EffectFor(EHordeElement Element)
{
	switch (Element)
	{
	case EHordeElement::Fire: return EHordeEffect::Burning;
	case EHordeElement::Sound: return EHordeEffect::Resonance;
	case EHordeElement::Bloom: return EHordeEffect::Rooted;
	case EHordeElement::Water: return EHordeEffect::Soaked;
	}
	return EHordeEffect::None;
}
