#include "StationRifleTrace.h"
#include "CollisionShape.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

StationRifleTrace::FSight StationRifleTrace::TraceSight(const AActor& Shooter, const FVector& Eye,
                                                        const FVector& Forward, const FVector& AimOrigin,
                                                        const AActor* IgnoreTarget)
{
	FSight Sight;
	Sight.FarPoint = Eye + Forward * 5000.f;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(StationRifleSight), false, &Shooter);
	Params.AddIgnoredActor(IgnoreTarget);
	const bool bHit =
	    Shooter.GetWorld()->LineTraceSingleByChannel(Sight.Hit, Eye, Sight.FarPoint, ECC_Visibility, Params);
	Sight.Point = bHit ? Sight.Hit.ImpactPoint : Sight.FarPoint;
	Sight.bTargetAhead = FVector::DotProduct(Sight.Point - AimOrigin, Forward) > 0.f;
	return Sight;
}

bool StationRifleTrace::IsBarrelBlocked(const AActor& Shooter, const FVector& Grip, const FVector& Tip,
                                        const FVector* Chest, bool bWasBlocked, const AActor* IgnoreTarget)
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(StationRifleClearance), false, &Shooter);
	Params.AddIgnoredActor(IgnoreTarget);
	const UWorld* World = Shooter.GetWorld();
	const bool bBlocked = bWasBlocked ? World->SweepTestByChannel(Grip, Tip, FQuat::Identity, ECC_Visibility,
	                                                              FCollisionShape::MakeSphere(1.2f), Params)
	                                  : World->LineTraceTestByChannel(Grip, Tip, ECC_Visibility, Params);
	return bBlocked || (Chest && World->LineTraceTestByChannel(*Chest, Grip, ECC_Visibility, Params));
}

StationRifleTrace::FShot StationRifleTrace::TraceFromMuzzle(const AActor& Shooter, const FTransform& Muzzle,
                                                            const FVector& SightPoint, const AActor* IgnoreTarget)
{
	const FVector Start = Muzzle.GetLocation();
	const FVector MaxEnd = Start + Muzzle.GetUnitAxis(EAxis::X) * (FVector::Distance(SightPoint, Start) + 2.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(StationRifleShot), false, &Shooter);
	Params.AddIgnoredActor(IgnoreTarget);
	FShot Shot;
	Shot.TraceEnd = MaxEnd;
	Shooter.GetWorld()->LineTraceSingleByChannel(Shot.Hit, Start, MaxEnd, ECC_Visibility, Params);
	Shot.End = Shot.Hit.bBlockingHit ? Shot.Hit.ImpactPoint : MaxEnd;
	return Shot;
}

bool StationRifleTrace::IntersectOrientedBox(const FVector& Start, const FVector& End, const FVector& Center,
                                             const FQuat& Rotation, const FVector& Extent, FHitResult& OutHit)
{
	OutHit = FHitResult(Start, End);
	const FVector Segment = End - Start;
	if (Start.ContainsNaN() || End.ContainsNaN() || Center.ContainsNaN() || Extent.ContainsNaN() ||
	    Segment.IsNearlyZero() || Extent.GetMin() <= 0. || !Rotation.IsNormalized())
	{
		return false;
	}
	const FVector Origin = Rotation.UnrotateVector(Start - Center);
	const FVector Delta = Rotation.UnrotateVector(Segment);
	double Entry = 0., Exit = 1.;
	FVector EntryNormal = FVector::ZeroVector;
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		if (FMath::Abs(Delta[Axis]) <= UE_DOUBLE_SMALL_NUMBER)
		{
			if (FMath::Abs(Origin[Axis]) > Extent[Axis])
			{
				return false;
			}
			continue;
		}
		const double A = (-Extent[Axis] - Origin[Axis]) / Delta[Axis];
		const double B = (Extent[Axis] - Origin[Axis]) / Delta[Axis];
		const double Near = FMath::Min(A, B);
		if (Near >= Entry)
		{
			Entry = Near;
			EntryNormal = FVector::ZeroVector;
			EntryNormal[Axis] = Delta[Axis] > 0. ? -1. : 1.;
		}
		Exit = FMath::Min(Exit, FMath::Max(A, B));
		if (Entry > Exit)
		{
			return false;
		}
	}
	OutHit.bBlockingHit = true;
	OutHit.bStartPenetrating =
	    FMath::Abs(Origin.X) < Extent.X && FMath::Abs(Origin.Y) < Extent.Y && FMath::Abs(Origin.Z) < Extent.Z;
	OutHit.Time = static_cast<float>(Entry);
	OutHit.Distance = static_cast<float>(Segment.Size() * Entry);
	OutHit.ImpactPoint = OutHit.Location = Start + Segment * Entry;
	OutHit.ImpactNormal = OutHit.Normal =
	    EntryNormal.IsZero() ? -Segment.GetSafeNormal() : Rotation.RotateVector(EntryNormal);
	return true;
}
