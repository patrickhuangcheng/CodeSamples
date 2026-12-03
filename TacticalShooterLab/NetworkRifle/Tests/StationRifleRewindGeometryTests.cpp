#if WITH_DEV_AUTOMATION_TESTS

#include "StationRifleTrace.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStationRifleRewindGeometryTest, "TacticalShooterLab.GAS.RifleRewind.RotatedHitbox",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStationRifleRewindGeometryTest::RunTest(const FString& Parameters)
{
	const FVector Center(100., 200., 30.);
	const FVector Extent(20., 3., 6.);
	const FQuat Rotation(FVector::UpVector, UE_HALF_PI);
	const FVector Start = Center + FVector(-10., 15., 0.);
	const FVector End = Center + FVector(10., 15., 0.);
	FHitResult Hit;
	if (!TestTrue(TEXT("Ray crosses the long side of the rotated historical box"),
	              StationRifleTrace::IntersectOrientedBox(Start, End, Center, Rotation, Extent, Hit)))
	{
		return false;
	}

	TestTrue(TEXT("Historical contact position"), Hit.ImpactPoint.Equals(Center + FVector(-3., 15., 0.), .001));
	TestTrue(TEXT("Contact normal faces the ray"), Hit.ImpactNormal.Equals(-FVector::ForwardVector, .001));
	TestTrue(TEXT("Fraction measured on the original finite segment"), FMath::IsNearlyEqual(Hit.Time, .35f, .001f));
	TestTrue(TEXT("World distance to contact"), FMath::IsNearlyEqual(Hit.Distance, 7.f, .001f));
	TestFalse(
	    TEXT("Contact beyond the end of the ray cannot hit"),
	    StationRifleTrace::IntersectOrientedBox(Start, Center + FVector(-4., 15., 0.), Center, Rotation, Extent, Hit));
	TestFalse(TEXT("Parallel ray just outside the long side misses"),
	          StationRifleTrace::IntersectOrientedBox(Start + FVector(0., 5.01, 0.), End + FVector(0., 5.01, 0.),
	                                                  Center, Rotation, Extent, Hit));
	TestTrue(TEXT("Muzzle inside the historical box starts in contact"),
	         StationRifleTrace::IntersectOrientedBox(Center, End, Center, Rotation, Extent, Hit) &&
	             Hit.bStartPenetrating && Hit.Time == 0.f);
	return !HasAnyErrors();
}
#endif
