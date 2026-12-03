#if WITH_DEV_AUTOMATION_TESTS

#include "StationCombatTestRoom.h"
#include "StationShieldPulseAbility.h"
#include "AbilitySystemComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/AutomationTest.h"

namespace
{
	struct FPulseTestRoom : FStationCombatTestRoom
	{
		void CheckShield(FAutomationTestBase& Test, const TCHAR* Phase, bool bSuppressed, bool bShielded) const
		{
			Test.TestEqual(FString::Printf(TEXT("%s / suppression GE tag"), Phase),
			               Target->GetAbilitySystemComponent()->HasMatchingGameplayTag(TAG_Station_ShieldSuppressed),
			               bSuppressed);
			Test.TestEqual(FString::Printf(TEXT("%s / damage gate"), Phase), Target->IsShielded(), bShielded);
			Test.TestEqual(FString::Printf(TEXT("%s / visible ring"), Phase), Target->ShieldRing->IsVisible(),
			               bShielded);
			Test.AddInfo(FString::Printf(
			    TEXT("t=%.3f %s: suppressed=%d shield=%d ring=%d hp=%d"), Target->GetElapsed(), Phase,
			    Target->GetAbilitySystemComponent()->HasMatchingGameplayTag(TAG_Station_ShieldSuppressed),
			    Target->IsShielded(), Target->ShieldRing->IsVisible(), Target->GetHP()));
		}
	};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FStationShieldPulseTest, "TacticalShooterLab.GAS.ShieldPulse",
                                  EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FStationShieldPulseTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	Names = {TEXT("SwitchTargetCooldown"), TEXT("PulseEndsDuringNaturalOpening"), TEXT("NaturalOpeningEndsDuringPulse"),
	         TEXT("SameFrameHandoff"), TEXT("VariantA")};
	Commands = Names;
}

bool FStationShieldPulseTest::RunTest(const FString& Case)
{
	FPulseTestRoom Room;
	const bool bVariantB = Case != TEXT("VariantA");
	if (!Room.Start(*this, bVariantB))
	{
		Room.Simulation.ForwardErrorMessages(this);
		AddError(TEXT("Unable to initialize station pulse test room"));
		return false;
	}
	UAbilitySystemComponent* PlayerASC = Room.Player->GetAbilitySystemComponent();
	TestEqual(TEXT("Pulse grant follows variant"),
	          PlayerASC->FindAbilitySpecFromClass(UStationShieldPulseAbility::StaticClass()) != nullptr, bVariantB);
	if (!bVariantB)
	{
		TestFalse(TEXT("A cannot cast"), Room.Player->TryActivateShieldPulse(Room.Target));
		Room.TickTo(.1f);
		Room.CheckShield(*this, TEXT("A with E pressed"), false, true);
		TestEqual(TEXT("A has no cooldown"), Room.Player->SkillWait(), 0.f);
	}
	else if (Case == TEXT("SwitchTargetCooldown"))
	{
		Room.TickTo(.1f);
		TestFalse(TEXT("No target is rejected"), Room.Player->TryActivateShieldPulse(nullptr));
		TestEqual(TEXT("No target spends no cooldown"), Room.Player->SkillWait(), 0.f);
		TestTrue(TEXT("Cast on first drone"), Room.Player->TryActivateShieldPulse(Room.Target));
		TestTrue(TEXT("5s cooldown starts on player"), FMath::IsNearlyEqual(Room.Player->SkillWait(), 5.f, .04f));
		TestTrue(TEXT("Player owns cooldown tag"), PlayerASC->HasMatchingGameplayTag(TAG_Station_PulseCooldown));
		Room.TickTo(.7f);
		Room.CheckShield(*this, TEXT("First target"), true, false);
		const float BeforeRetry = Room.Player->SkillWait();
		TestFalse(TEXT("Switching targets keeps cooldown"), Room.Player->TryActivateShieldPulse(Room.Other));
		TestEqual(TEXT("Rejected attempt preserves remaining duration"), Room.Player->SkillWait(), BeforeRetry);
		TestFalse(TEXT("Second drone has no suppression"),
		          Room.Other->GetAbilitySystemComponent()->HasMatchingGameplayTag(TAG_Station_ShieldSuppressed));
		AddInfo(FString::Printf(TEXT("t=%.3f second target rejected with %.3fs left on player"),
		                        Room.Target->GetElapsed(), BeforeRetry));
		Room.TickTo(5.f);
		TestFalse(TEXT("Cannot cast just before cooldown expires"), Room.Player->TryActivateShieldPulse(Room.Other));
		Room.TickTo(5.2f);
		TestEqual(TEXT("HUD cooldown reaches zero"), Room.Player->SkillWait(), 0.f);
		TestTrue(TEXT("Second drone can now be targeted"), Room.Player->TryActivateShieldPulse(Room.Other));
		TestTrue(TEXT("Only second drone receives new pulse"),
		         Room.Other->GetAbilitySystemComponent()->HasMatchingGameplayTag(TAG_Station_ShieldSuppressed));
		Room.CheckShield(*this, TEXT("First drone after second cast"), false, true);
	}
	else if (Case == TEXT("PulseEndsDuringNaturalOpening"))
	{
		Room.TickTo(2.5f);
		Room.Target->ReceiveRifleHit(*Room.Player, 0);
		TestEqual(TEXT("Closed shield blocks rifle"), Room.Target->GetHP(), AShieldDrone::MaxHits);
		TestTrue(TEXT("Cast before natural opening"), Room.Player->TryActivateShieldPulse(Room.Target));
		Room.TickTo(2.6f);
		Room.CheckShield(*this, TEXT("Pulse only"), true, false);
		TestEqual(TEXT("Pulse itself does no damage"), Room.Target->GetHP(), AShieldDrone::MaxHits);
		Room.TickTo(3.2f);
		TestFalse(TEXT("Control drone confirms natural opening"), Room.Other->IsShielded());
		Room.CheckShield(*this, TEXT("Pulse and natural opening"), true, false);
		Room.TickTo(3.8f);
		Room.CheckShield(*this, TEXT("Pulse ended while natural opening persists"), false, false);
		Room.Target->ReceiveRifleHit(*Room.Player, 0);
		TestEqual(TEXT("Natural opening still admits damage"), Room.Target->GetHP(), AShieldDrone::MaxHits - 1);
		Room.TickTo(4.7f);
		Room.CheckShield(*this, TEXT("Both windows closed"), false, true);
	}
	else if (Case == TEXT("SameFrameHandoff"))
	{
		Room.TickTo(1.8f);
		TestTrue(TEXT("Cast 1.2s before natural opening"), Room.Player->TryActivateShieldPulse(Room.Target));
		Room.TickTo(2.9f);
		TestEqual(TEXT("Time before long frame"), Room.Target->GetElapsed(), 2.9f, .001f);
		TestTrue(TEXT("Control shield still closed"), Room.Other->IsShielded());
		Room.CheckShield(*this, TEXT("Before handoff frame"), true, false);

		Room.Simulation.TickTestWorld(.2f);
		TestEqual(TEXT("Both boundaries crossed in one frame"), Room.Target->GetElapsed(), 3.1f, .001f);
		TestFalse(TEXT("Natural opening reached in control"), Room.Other->IsShielded());
		Room.CheckShield(*this, TEXT("After handoff frame"), false, false);
		Room.Target->ReceiveRifleHit(*Room.Player, 0);
		TestEqual(TEXT("Rifle hits hull after handoff"), Room.Target->GetHP(), AShieldDrone::MaxHits - 1);
	}
	else
	{
		Room.TickTo(4.f);
		TestFalse(TEXT("Natural opening before cast"), Room.Target->IsShielded());
		TestTrue(TEXT("Cast during natural opening"), Room.Player->TryActivateShieldPulse(Room.Target));
		Room.TickTo(4.1f);
		Room.CheckShield(*this, TEXT("Both windows open"), true, false);
		Room.TickTo(4.8f);
		TestTrue(TEXT("Control drone confirms natural closing"), Room.Other->IsShielded());
		Room.CheckShield(*this, TEXT("Natural opening ended while pulse persists"), true, false);
		Room.Target->ReceiveRifleHit(*Room.Player, 0);
		TestEqual(TEXT("Pulse still admits damage"), Room.Target->GetHP(), AShieldDrone::MaxHits - 1);
		Room.TickTo(5.3f);
		Room.CheckShield(*this, TEXT("Pulse ended after natural closing"), false, true);
		Room.Target->ReceiveRifleHit(*Room.Player, 0);
		TestEqual(TEXT("Restored shield blocks damage"), Room.Target->GetHP(), AShieldDrone::MaxHits - 1);
	}
	return !HasAnyErrors();
}

#endif
