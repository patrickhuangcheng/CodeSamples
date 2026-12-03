#pragma once

#include "CoreMinimal.h"

class ACoverTransferLink;
class UCoverTuning;

struct FCoverContact
{
	FVector Forward;
	FVector Right;
	FVector Destination;
	AActor* SeparateWall;
	float WallHeight;
	float Along;
	float Min;
	float Max;
};

enum class ETransferIssue : uint8
{
	None,
	CapsuleBlocked,
	FloorMissing,
	FloorSteep,
	ContactDirection,
	ContactHeight,
	ContactMiss,
	ContactAngle,
	ContactReach,
	ContactWall,
	ContactSurface,
	ContactRail
};

struct FTransferCheck
{
	ETransferIssue Issue = ETransferIssue::None;
	int32 Leg = 0;
	FVector Position = FVector::ZeroVector;
	FVector ProbeEnd = FVector::ZeroVector;
	FVector Impact = FVector::ZeroVector;
	TWeakObjectPtr<AActor> HitActor;
};

struct FCoverTransferQuery
{
	const AActor* Pawn;
	const UCoverTuning* Tuning;
	AActor* CoverWall;
	AActor* LowCoverWall;
	float Radius;
	float HalfHeight;
	float FloorZ;
	float CoverX;
	FVector2D PrimaryRail;
	FName Profile;

	bool CheckLeg(const FVector& From, const FVector& To, FTransferCheck* Result = nullptr) const;
	bool FindContact(const FVector& Here, const FVector& Intent, AActor* ExpectedWall, FCoverContact& Contact,
	                 FTransferCheck* Result = nullptr) const;
	bool CheckRoute(const ACoverTransferLink& Link, bool Reverse, const FVector& Here,
	                FTransferCheck* Result = nullptr) const;
};
