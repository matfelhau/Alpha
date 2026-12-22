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
	case EHordeElement::Time: return EHordeEffect::Echo;
	case EHordeElement::Gravity: return EHordeEffect::Crushed;
	case EHordeElement::Magnetism: return EHordeEffect::Magnetized;
	case EHordeElement::Ink: return EHordeEffect::Inked;
	}
	return EHordeEffect::None;
}
