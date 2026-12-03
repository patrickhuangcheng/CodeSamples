#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"

namespace StationRifleTrace
{
	inline constexpr float FireInterval = .28f;

	struct FSight
	{
		FHitResult Hit;
		FVector Point;
		FVector FarPoint;
		bool bTargetAhead;
		bool IsBlocked() const
		{
			return Hit.bBlockingHit && !bTargetAhead;
		}
	};

	struct FShot
	{
		FHitResult Hit;
		FVector End;
		FVector TraceEnd;
	};

	FSight TraceSight(const AActor& Shooter, const FVector& Eye, const FVector& Forward, const FVector& AimOrigin,
	                  const AActor* IgnoreTarget = nullptr);
	bool IsBarrelBlocked(const AActor& Shooter, const FVector& Grip, const FVector& Tip, const FVector* Chest,
	                     bool bWasBlocked, const AActor* IgnoreTarget = nullptr);
	FShot TraceFromMuzzle(const AActor& Shooter, const FTransform& Muzzle, const FVector& SightPoint,
	                      const AActor* IgnoreTarget = nullptr);
	bool IntersectOrientedBox(const FVector& Start, const FVector& End, const FVector& Center, const FQuat& Rotation,
	                          const FVector& Extent, FHitResult& OutHit);
}
