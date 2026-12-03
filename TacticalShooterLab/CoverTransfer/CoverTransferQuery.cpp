#include "CoverTransferQuery.h"
#include "CoverTestPawn.h"
#include "CoverTransferLink.h"
#include "CoverTuning.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

FCoverTransferQuery ACoverTestPawn::TransferQuery() const
{
	const auto* Capsule = CastChecked<UCapsuleComponent>(GetRootComponent());
	return {this,
	        CoverTuning ? CoverTuning.Get() : GetDefault<UCoverTuning>(),
	        CoverWall,
	        LowCoverWall,
	        Capsule->GetScaledCapsuleRadius(),
	        Capsule->GetScaledCapsuleHalfHeight(),
	        CoverFloorZ,
	        CoverX,
	        PrimaryRail,
	        Capsule->GetCollisionProfileName()};
}

#if WITH_EDITOR
FCoverTransferQuery ACoverTestPawn::PreviewTransferQuery(bool bCrouch) const
{
	auto Query = TransferQuery();
	Query.FloorZ = GetActorLocation().Z - Query.HalfHeight;
	Query.CoverX = GetActorLocation().X;
	if (bCrouch)
	{
		const auto* Capsule = CastChecked<UCapsuleComponent>(GetRootComponent());
		Query.HalfHeight = FMath::Clamp(Query.Tuning->Movement.CrouchHalfHeight * Capsule->GetShapeScale(),
		                                Query.Radius, Query.HalfHeight);
	}
	if (CoverWall)
	{
		auto Bounds = [](const AActor* Wall)
		{
			FVector Center, Extent;
			Wall->GetActorBounds(true, Center, Extent);
			return FBox::BuildAABB(Center, Extent);
		};
		FBox Rail = Bounds(CoverWall);
		if (LowCoverWall)
		{
			Rail += Bounds(LowCoverWall);
		}
		const double Inset = FMath::Min<double>(Query.Tuning->Movement.RailEndInset, Rail.GetExtent().Y);
		Query.PrimaryRail = FVector2D(Rail.Min.Y + Inset, Rail.Max.Y - Inset);
	}
	return Query;
}
#endif

bool FCoverTransferQuery::FindContact(const FVector& Here, const FVector& Intent, AActor* ExpectedWall,
                                      FCoverContact& Contact, FTransferCheck* Result) const
{
	const float Feet = Here.Z - HalfHeight;
	const FVector Start(Here.X, Here.Y, Feet + 35.f);
	const float Reach = Radius + Tuning->Movement.CoverContactDistance;
	const FVector End = Start + Intent * (Reach / .45f);
	FHitResult Hit;
	auto Fail = [&](ETransferIssue Reason)
	{
		if (Result)
		{
			Result->Issue = Reason;
			Result->Position = Start;
			Result->ProbeEnd = End;
			Result->HitActor = Hit.GetActor();
			Result->Impact = Hit.bBlockingHit ? Hit.ImpactPoint : End;
		}
		return false;
	};
	if (Intent.IsNearlyZero())
	{
		return Fail(ETransferIssue::ContactDirection);
	}
	if (FMath::Abs(Feet - FloorZ) > 15.f)
	{
		return Fail(ETransferIssue::ContactHeight);
	}
	if (!Pawn->GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility,
	                                                FCollisionQueryParams(SCENE_QUERY_STAT(AutoCover), false, Pawn)))
	{
		return Fail(ETransferIssue::ContactMiss);
	}
	const FVector Forward = -Hit.ImpactNormal.GetSafeNormal2D();
	if (FMath::Abs(Hit.ImpactNormal.Z) > .1f || Intent.Dot(Forward) < .45f)
	{
		return Fail(ETransferIssue::ContactAngle);
	}
	if ((Hit.ImpactPoint - Start).Dot(Forward) > Reach)
	{
		return Fail(ETransferIssue::ContactReach);
	}
	if (!IsValid(Hit.GetActor()) || (ExpectedWall && Hit.GetActor() != ExpectedWall))
	{
		return Fail(ETransferIssue::ContactWall);
	}
	const bool bPrimary = (Hit.GetActor() == CoverWall || Hit.GetActor() == LowCoverWall) && Forward.X > .99f;
	if (!bPrimary && Hit.GetActor() != LowCoverWall && !Hit.GetActor()->ActorHasTag(TEXT("LowCover")) &&
	    !Hit.GetComponent()->ComponentHasTag(TEXT("LowCover")))
	{
		return Fail(ETransferIssue::ContactSurface);
	}
	const FVector Right = FVector::UpVector.Cross(Forward);
	double Min = PrimaryRail.X, Max = PrimaryRail.Y;
	double FaceAnchor = CoverX;
	if (!bPrimary)
	{
		// Project the wall component's local box onto the contacted face's tangent.
		const UPrimitiveComponent* Surface = Hit.GetComponent();
		const FBoxSphereBounds Local = Surface->CalcBounds(FTransform::Identity);
		const FTransform& World = Surface->GetComponentTransform();
		const double Center = Right.Dot(World.TransformPosition(Local.Origin));
		const FVector Extent = Local.BoxExtent * World.GetScale3D().GetAbs();
		const double Half = Extent.Dot(World.InverseTransformVectorNoScale(Right).GetAbs());
		const double Inset = FMath::Min<double>(Tuning->Movement.RailEndInset, Half);
		Min = Center - Half + Inset;
		Max = Center + Half - Inset;
		FaceAnchor = Forward.Dot(Hit.ImpactPoint) - Radius - 18.f;
	}
	const double Along = Here.Dot(Right);
	if (bPrimary && (Along < Min - 5. || Along > Max + 5.))
	{
		return Fail(ETransferIssue::ContactRail);
	}
	const double Anchor = FMath::Clamp(Along, Min, Max);
	const FVector Destination = Here + Forward * (FaceAnchor - Here.Dot(Forward)) + Right * (Anchor - Along);
	Contact = {Forward,
	           Right,
	           Destination,
	           bPrimary ? nullptr : Hit.GetActor(),
	           float(Hit.GetComponent()->Bounds.GetBox().Max.Z - Feet),
	           float(Anchor),
	           float(Min),
	           float(Max)};
	return true;
}

bool FCoverTransferQuery::CheckRoute(const ACoverTransferLink& Link, bool Reverse, const FVector& Here,
                                     FTransferCheck* Result) const
{
	const UBoxComponent* Target = Link.Destination(Reverse);
	FVector End = Target->GetComponentLocation();
	End.Z = Here.Z;
	FVector Bend = Link.bUseBend ? Link.BendLocation() : Here;
	Bend.Z = Here.Z;
	if (Result)
	{
		Result->Leg = 1;
	}
	if (Link.bUseBend && !CheckLeg(Here, Bend, Result))
	{
		return false;
	}
	if (Result)
	{
		Result->Leg = Link.bUseBend ? 2 : 1;
	}
	if (!CheckLeg(Bend, End, Result))
	{
		return false;
	}
	if (Result)
	{
		Result->Leg = 0;
	}
	FCoverContact Contact;
	if (!FindContact(End, Target->GetForwardVector().GetSafeNormal2D(), Link.DestinationWall(Reverse), Contact, Result))
	{
		return false;
	}
	if (Result)
	{
		Result->Leg = Link.bUseBend ? 3 : 2;
	}
	return CheckLeg(End, Contact.Destination, Result);
}

bool FCoverTransferQuery::CheckLeg(const FVector& From, const FVector& To, FTransferCheck* Result) const
{
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(CoverTransfer), false, Pawn);
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Radius, HalfHeight);
	UWorld* World = Pawn->GetWorld();
	FHitResult Wall;
	if (Result)
	{
		World->SweepSingleByProfile(Wall, From, To, FQuat::Identity, Profile, Shape, Params);
	}
	else if (World->SweepTestByProfile(From, To, FQuat::Identity, Profile, Shape, Params))
	{
		return false;
	}

	const int32 Samples = FMath::Max(1, FMath::CeilToInt(FVector::Dist2D(From, To) / Radius));
	for (int32 Index = 1; Index <= Samples; ++Index)
	{
		const double Alpha = double(Index) / Samples;
		if (Wall.bBlockingHit && Alpha >= Wall.Time)
		{
			break;
		}
		FVector Probe = FMath::Lerp(From, To, Alpha);
		Probe.Z = From.Z - HalfHeight + 12.f;
		const FVector End = Probe - FVector(0, 0, 26);
		FHitResult Floor;
		if (!World->LineTraceSingleByChannel(Floor, Probe, End, ECC_WorldStatic, Params) || Floor.ImpactNormal.Z < .7f)
		{
			if (Result)
			{
				Result->Issue = Floor.bBlockingHit ? ETransferIssue::FloorSteep : ETransferIssue::FloorMissing;
				Result->Position = Probe;
				Result->ProbeEnd = End;
				Result->Impact = Floor.bBlockingHit ? Floor.ImpactPoint : End;
				Result->HitActor = Floor.GetActor();
			}
			return false;
		}
	}
	if (Wall.bBlockingHit)
	{
		Result->Issue = ETransferIssue::CapsuleBlocked;
		Result->Position = Wall.Location;
		Result->Impact = Wall.ImpactPoint;
		Result->HitActor = Wall.GetActor();
		return false;
	}
	return true;
}
