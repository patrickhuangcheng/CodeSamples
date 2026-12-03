#include "StationShieldPulseAbility.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "ShieldDrone.h"
#include "StationNetPulsePawn.h"

UE_DEFINE_GAMEPLAY_TAG(TAG_Station_ShieldPulseInput, "Event.Input.ShieldPulse");
UE_DEFINE_GAMEPLAY_TAG(TAG_Station_PulseCooldown, "Cooldown.ShieldPulse");
UE_DEFINE_GAMEPLAY_TAG(TAG_Station_ShieldSuppressed, "State.Shield.Suppressed");

namespace
{
	void SetGrantedTag(UTargetTagsGameplayEffectComponent& Component, FGameplayTag Tag)
	{
		FInheritedTagContainer Changes;
		Changes.AddTag(Tag);
		Component.SetAndApplyTargetTagChanges(Changes);
	}
}

UStationPulseCooldownEffect::UStationPulseCooldownEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FScalableFloat(5.f);
	auto* Tags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("CooldownTag"));
	GEComponents.Add(Tags);
	SetGrantedTag(*Tags, TAG_Station_PulseCooldown);
}

UStationShieldSuppressionEffect::UStationShieldSuppressionEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FScalableFloat(1.2f);
	auto* Tags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("SuppressionTag"));
	GEComponents.Add(Tags);
	SetGrantedTag(*Tags, TAG_Station_ShieldSuppressed);
}

UStationShieldPulseAbility::UStationShieldPulseAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	CooldownGameplayEffectClass = UStationPulseCooldownEffect::StaticClass();

	FAbilityTriggerData& Trigger = AbilityTriggers.AddDefaulted_GetRef();
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	Trigger.TriggerTag = TAG_Station_ShieldPulseInput;
}

void UStationShieldPulseAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                 const FGameplayAbilityActorInfo* ActorInfo,
                                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                                 const FGameplayEventData* TriggerEventData)
{
	const auto* Target = TriggerEventData ? Cast<AShieldDrone>(TriggerEventData->Target.Get()) : nullptr;
	if (!IsValid(Target) || !Target->CanReceiveShieldPulse() || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilitySystemComponent* SourceASC = ActorInfo->AbilitySystemComponent.Get();
	UAbilitySystemComponent* TargetASC = Target->GetAbilitySystemComponent();
	const FGameplayEffectSpecHandle Spec =
	    MakeOutgoingGameplayEffectSpec(UStationShieldSuppressionEffect::StaticClass());
	const FActiveGameplayEffectHandle Suppression =
	    SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
	if (!Suppression.IsValid())
	{
		SourceASC->RemoveActiveGameplayEffectBySourceEffect(UStationPulseCooldownEffect::StaticClass(), SourceASC);
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	const float ReadyWait = FMath::Max(0., Now - PreviousCooldownEndForTelemetry);
	PreviousCooldownEndForTelemetry = Now + GetCooldownTimeRemaining(ActorInfo);
	CastChecked<AShieldDrone>(TargetASC->GetOwner())->RecordPulseCast(ReadyWait);
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

uint32 FStationPulseRequestData::GetRequestId(const FGameplayEventData* Event)
{
	const FGameplayAbilityTargetData* Data = Event ? Event->TargetData.Get(0) : nullptr;
	if (!Data || Data->GetScriptStruct() != StaticStruct())
	{
		return 0;
	}
	return static_cast<const FStationPulseRequestData*>(Data)->RequestId;
}

UStationPredictedShieldPulseAbility::UStationPredictedShieldPulseAbility()
{
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

bool UStationPredictedShieldPulseAbility::ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo,
                                                                      const FGameplayEventData* Payload) const
{
	const auto* Pawn = Cast<AStationNetPulsePawn>(ActorInfo->AvatarActor.Get());
	if (!Pawn || !Payload || Payload->Instigator != Pawn || Payload->EventTag != TAG_Station_ShieldPulseInput ||
	    FStationPulseRequestData::GetRequestId(Payload) == 0)
	{
		return false;
	}
	return Pawn->CheckPulseEligibility(Cast<AShieldDrone>(Payload->Target.Get())) == EStationPulseResult::Accepted;
}

void UStationPredictedShieldPulseAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                          const FGameplayAbilityActorInfo* ActorInfo,
                                                          const FGameplayAbilityActivationInfo ActivationInfo,
                                                          const FGameplayEventData* TriggerEventData)
{
	if (ActorInfo->IsNetAuthority())
	{
		// The shared combat path applies the target effect once, exclusively on authority.
		Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
		return;
	}
	const bool bCommitted = CommitAbility(Handle, ActorInfo, ActivationInfo);
	if (bCommitted)
	{
		auto* Pawn = CastChecked<AStationNetPulsePawn>(ActorInfo->AvatarActor.Get());
		Pawn->StartLocalPrediction(FStationPulseRequestData::GetRequestId(TriggerEventData),
		                           ActivationInfo.GetActivationPredictionKey());
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, false, !bCommitted);
}

void UStationPulsePredictionASC::InternalServerTryActivateAbility(FGameplayAbilitySpecHandle Handle, bool bInputPressed,
                                                                  const FPredictionKey& PredictionKey,
                                                                  const FGameplayEventData* Event)
{
	const auto* Spec = FindAbilitySpecFromHandle(Handle);
	auto* Pawn = Cast<AStationNetPulsePawn>(GetAvatarActor());
	if (!Pawn || !Spec || !Spec->Ability || !Spec->Ability->IsA<UStationPredictedShieldPulseAbility>())
	{
		Super::InternalServerTryActivateAbility(Handle, bInputPressed, PredictionKey, Event);
		return;
	}
	const uint32 RequestId = FStationPulseRequestData::GetRequestId(Event);
	if (!RequestId || Event->Instigator != Pawn || Event->EventTag != TAG_Station_ShieldPulseInput)
	{
		// An activation without an event would bypass ShouldAbilityRespondToEvent.
		ClientActivateAbilityFailed(Handle, PredictionKey.Current);
		if (RequestId)
		{
			Pawn->ReportServerResult(RequestId, PredictionKey.Current, EStationPulseResult::AbilityUnavailable);
		}
		return;
	}
	const auto* Target = Cast<AShieldDrone>(Event->Target.Get());
	EStationPulseResult Result = Pawn->CheckPulseEligibility(Target);
	// GAS calls ShouldAbilityRespondToEvent before sending activation success, and broadcasts rejection on failure.
	Super::InternalServerTryActivateAbility(Handle, bInputPressed, PredictionKey, Event);
	if (Result == EStationPulseResult::Accepted &&
	    (!HasMatchingGameplayTag(TAG_Station_PulseCooldown) ||
	     !Target->GetAbilitySystemComponent()->HasMatchingGameplayTag(TAG_Station_ShieldSuppressed)))
	{
		Result = EStationPulseResult::AbilityUnavailable;
	}
	Pawn->ReportServerResult(RequestId, PredictionKey.Current, Result);
}
