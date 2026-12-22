#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "HordeRoster.h"
#include "IldriAnim.generated.h"

class UAnimSequence;

/** Blander staa, loepe og fall, og legger kastearm og litt stoerre hode oppaa. Uten Blueprint. */
UCLASS(Transient)
class HORDESPILL_API UIldriAnim : public UAnimInstance
{
	GENERATED_BODY()

public:
	UPROPERTY() TObjectPtr<UAnimSequence> Idle;
	UPROPERTY() TObjectPtr<UAnimSequence> Run;
	UPROPERTY() TObjectPtr<UAnimSequence> Fall;
	/** Valgfri. Spilles bare paa CastBones, saa beina kan loepe videre. */
	UPROPERTY() TObjectPtr<UAnimSequence> Cast;
	/** Naerkamp. Blandes som kastet. */
	UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Sweeps;
	/** Klippet som tones ut og det som tones inn. Begge er Cast naar hun kaster. */
	UPROPERTY() TObjectPtr<UAnimSequence> CastOld;
	UPROPERTY() TObjectPtr<UAnimSequence> CastNew;
	/** Grader overkroppen vris mot maalet mens beina loeper en annen vei. */
	float CastTwist = 0.f;
	/** Det foerste er roten til de andre. */
	TArray<FName> CastBones;
	/** Tid i Cast etter forrige skudd og foer neste, hvor mye av den siste, og styrken paa det hele. */
	float CastAfter = 0.f;
	float CastBefore = 0.f;
	float CastMix = 0.f;
	float CastWeight = 0.f;
	/** Hofta og beina i et spark. Det foerste er roten. LegWeight er aldri stoerre enn CastWeight. */
	TArray<FName> LegBones;
	float LegWeight = 0.f;

	/** 0 = staar, 1 = full fart. */
	float RunWeight = 0.f;
	/** 0 = holder flammen, 1 = haanden stoetes fram. */
	float CastPose = 0.f;
	/** Sekunder siden doeden, negativ naar hun lever. */
	float DeathTime = -1.f;
	double IdleTime = 0.0;
	/** Det hun gjoer naar hun staar stille, og det som tones ut. Idle, eller et av klippene i Acts. */
	UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Acts;
	UPROPERTY() TObjectPtr<UAnimSequence> Standing;
	/** Posituren naar figuren trekkes. Kan mangle. */
	UPROPERTY() TObjectPtr<UAnimSequence> Reveal;
	UPROPERTY() TObjectPtr<UAnimSequence> Leaving;
	double LeavingTime = 0.0;
	float LeavingWeight = 0.f;
	double RunTime = 0.0;

	/** Beina som rettes mot flammen, og hodet som forstoerres. Ukjente navn hoppes over. */
	FName UpperArmBone;
	FName LowerArmBone;
	FName HandBone;
	FName HeadBone;
	float HeadScale = 1.f;
	/** Vaapenarmen. Stillingene staar i Vaapengrep.h. */
	FName HoldUpperArm;
	FName HoldLowerArm;
	FName HoldHand;
	/** De felles vaapenaksene i haandbenets rom. */
	FQuat HandToWeapon = FQuat::Identity;
	EHordeHold Hold = EHordeHold::OneHand;
	bool bHolding = false;
	bool bPoseHold = true;
	/** Hvilken haand som holder flammen. */
	bool bRightHand = false;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};
