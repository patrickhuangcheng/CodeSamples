#pragma once

#include "Abilities/GameplayAbility.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "NativeGameplayTags.h"
#include "StationShieldPulseAbility.generated.h"

TACTICALSHOOTERLAB_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Station_ShieldPulseInput);
TACTICALSHOOTERLAB_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Station_PulseCooldown);
TACTICALSHOOTERLAB_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Station_ShieldSuppressed);

UCLASS()
class TACTICALSHOOTERLAB_API UStationPulseCooldownEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UStationPulseCooldownEffect();
};

UCLASS()
class TACTICALSHOOTERLAB_API UStationShieldSuppressionEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UStationShieldSuppressionEffect();
};

UCLASS()
class TACTICALSHOOTERLAB_API UStationShieldPulseAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UStationShieldPulseAbility();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;

private:
	// CSV ready_wait_s starts at world time zero, then at the previous cast's cooldown expiry.
	double PreviousCooldownEndForTelemetry = 0.;
};

// Travels in the same GAS activation event as the selected target and prediction key.
USTRUCT()
struct FStationPulseRequestData : public FGameplayAbilityTargetData
{
	GENERATED_BODY()

	UPROPERTY()
	uint32 RequestId = 0;

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return StaticStruct();
	}

	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bSuccess)
	{
		Ar << RequestId;
		bSuccess = !Ar.IsError();
		return bSuccess;
	}

	static uint32 GetRequestId(const FGameplayEventData* Event);
};

template <>
struct TStructOpsTypeTraits<FStationPulseRequestData> : TStructOpsTypeTraitsBase2<FStationPulseRequestData>
{
	enum
	{
		WithNetSerializer = true
	};
};

UCLASS()
class TACTICALSHOOTERLAB_API UStationPredictedShieldPulseAbility : public UStationShieldPulseAbility
{
	GENERATED_BODY()

public:
	UStationPredictedShieldPulseAbility();
	virtual bool ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo,
	                                         const FGameplayEventData* Payload) const override;

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;
};

UCLASS()
class TACTICALSHOOTERLAB_API UStationPulsePredictionASC : public UAbilitySystemComponent
{
	GENERATED_BODY()

protected:
	virtual void InternalServerTryActivateAbility(FGameplayAbilitySpecHandle Handle, bool bInputPressed,
	                                              const FPredictionKey& PredictionKey,
	                                              const FGameplayEventData* Event) override;
};
