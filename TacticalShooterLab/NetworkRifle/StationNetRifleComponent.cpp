#include "StationNetRifleComponent.h"
#include "AbilitySystemComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "StationCombatHealth.h"
#include "StationNetPulsePawn.h"
#include "StationPulseNetGameMode.h"
#include "StationRiflePresentationComponent.h"
#include "StationRifleTrace.h"
#include "StationRevolverComponent.h"

UStationNetRifleComponent::UStationNetRifleComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UStationNetRifleComponent::PressTrigger()
{
	auto* Pawn = CastChecked<AStationNetPulsePawn>(GetOwner());
	if (!Pawn->IsLocallyControlled() || bTriggerHeld || Pawn->IsWeaponSwitching())
	{
		return;
	}
	bTriggerHeld = true;
	++InputCount;
	TryLocalShot(true);
	SetComponentTickEnabled(!Pawn->IsUsingTwins());
}

void UStationNetRifleComponent::ResetFiringHand()
{
	ReleaseTrigger();
	FirstTwinShotId = (GetOwner()->HasAuthority() ? LastProcessedShotId : LastSentShotId) + 1;
}

void UStationNetRifleComponent::ReleaseTrigger()
{
	bTriggerHeld = false;
	SetComponentTickEnabled(false);
}

void UStationNetRifleComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                              FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!CastChecked<APawn>(GetOwner())->IsLocallyControlled())
	{
		ReleaseTrigger();
		return;
	}
	if (bTriggerHeld && GetWorld()->GetTimeSeconds() >= NextLocalFireTime)
	{
		TryLocalShot(false);
	}
}

void UStationNetRifleComponent::TryLocalShot(bool bNewPress)
{
	auto* Pawn = CastChecked<AStationNetPulsePawn>(GetOwner());
	auto* Target = GetRoomTarget();
	FShotPose Pose;
	EStationRifleResult Block =
	    CheckShotPose(*Pawn, Target, NextLocalFireTime, bLocalBarrelBlocked, Pose, LastSentShotId + 1);
	if (Block == EStationRifleResult::None && (!Target || !Target->GetDisplayedFrameId()))
	{
		Block = EStationRifleResult::NoHistory;
	}
	if (Block != EStationRifleResult::None)
	{
		if (bNewPress || LastLocalBlockReason != Block)
		{
			++LocalBlockCount;
		}
		LastLocalBlockReason = Block;
		return;
	}
	LastLocalBlockReason = EStationRifleResult::None;
	NextLocalFireTime = GetWorld()->GetTimeSeconds() + StationRifleTrace::FireInterval;
	const uint32 ShotId = ++LastSentShotId;
	LastSentFrameId = Target->GetDisplayedFrameId();
	if (Pawn->IsUsingTwins())
	{
		Pawn->GetRevolver(IsLeftShot(ShotId))->PlayShot(ShotId);
	}
	else
	{
		Pawn->GetRiflePresentation()->PlayShot(ShotId, Pawn->IsRifleSuppressed());
	}
	ServerRequestShot(ShotId, LastSentFrameId);
}

AStationPulseNetDrone* UStationNetRifleComponent::GetRoomTarget()
{
	if (GetOwner()->HasAuthority())
	{
		const auto* Mode = GetWorld()->GetAuthGameMode<AStationPulseNetGameMode>();
		return Mode ? Mode->GetPulseTarget() : nullptr;
	}
	if (!RoomTarget.IsValid())
	{
		TActorIterator<AStationPulseNetDrone> It(GetWorld());
		if (It)
		{
			RoomTarget = *It;
		}
	}
	return RoomTarget.Get();
}

EStationRifleResult UStationNetRifleComponent::CheckShotPose(const AStationNetPulsePawn& Pawn,
                                                             const AStationPulseNetDrone* Target, double ReadyTime,
                                                             bool& bWasBlocked, FShotPose& Pose, uint32 ShotId) const
{
	const auto* Health = Pawn.GetAbilitySystemComponent()->GetSet<UStationHealthSet>();
	if (!Pawn.GetController<APlayerController>() || !Health || Health->GetHealth() <= 0.f)
	{
		return EStationRifleResult::PlayerUnavailable;
	}

	if (Pawn.IsWeaponSwitching() || GetWorld()->GetTimeSeconds() < ReadyTime)
	{
		return EStationRifleResult::RateLimited;
	}

	USceneComponent* Rifle = Pawn.GetRifleMesh();
	FName Socket(TEXT("Muzzle"));
	if (Pawn.IsUsingTwins())
	{
		Rifle = Pawn.GetRevolver(IsLeftShot(ShotId));
		Socket = UStationRevolverComponent::Muzzle;
	}
	if (!Rifle->DoesSocketExist(Socket))
	{
		return EStationRifleResult::PlayerUnavailable;
	}
	Pose.Muzzle = Rifle->GetSocketTransform(Socket);
	FVector Eye;
	FRotator ViewRotation;
	Pawn.GetActorEyesViewPoint(Eye, ViewRotation);
	const auto Sight =
	    StationRifleTrace::TraceSight(Pawn, Eye, ViewRotation.Vector(), Pose.Muzzle.GetLocation(), Target);
	Pose.SightPoint = Sight.Point;
	Pose.FarSightPoint = Sight.FarPoint;
	const FVector Chest = Pawn.GetActorTransform().TransformPosition(FVector(0.f, 0.f, 30.f));
	bWasBlocked = StationRifleTrace::IsBarrelBlocked(Pawn, Rifle->GetComponentLocation(), Pose.Muzzle.GetLocation(),
	                                                 &Chest, bWasBlocked, Target);
	return bWasBlocked || Sight.IsBlocked() ? EStationRifleResult::Obstructed : EStationRifleResult::None;
}

EStationRifleResult UStationNetRifleComponent::ProcessShot(AStationNetPulsePawn& Pawn, uint32 FrameId)
{
	if (Pawn.IsInBoomerangCover())
	{
		return EStationRifleResult::Obstructed;
	}
	auto* Drone = GetRoomTarget();
	LastRewindAudit = {};
	LastRewindAudit.SampleFrameId = FrameId;
	LastRewindAudit.CurrentFrameId = Drone ? Drone->GetDisplayedFrameId() : 0;
	LastRewindAudit.CurrentCenter = Drone ? Drone->GetActorLocation() : FVector::ZeroVector;
	LastRewindAudit.bCurrentShielded = Drone && Drone->IsShielded();
	FShotPose Pose;
	const EStationRifleResult Block =
	    CheckShotPose(Pawn, Drone, NextFireTime, bBarrelBlocked, Pose, LastProcessedShotId);
	if (Block != EStationRifleResult::None)
	{
		return Block;
	}
	if (!Drone || !Drone->GetOldestHistoricalFrameId())
	{
		return EStationRifleResult::NoHistory;
	}
	if (!FrameId)
	{
		return EStationRifleResult::InvalidFrame;
	}
	if (int32(FrameId - LastRewindAudit.CurrentFrameId) > 0)
	{
		return EStationRifleResult::FutureFrame;
	}
	if (int32(FrameId - Drone->GetOldestHistoricalFrameId()) < 0)
	{
		return EStationRifleResult::FrameTooOld;
	}
	FStationDroneFrame Frame;
	if (!Drone->FindHistoricalFrame(FrameId, Frame))
	{
		return EStationRifleResult::InvalidFrame;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const double Age = Now - Frame.ServerTime;
	LastRewindAudit.AgeSeconds = static_cast<float>(Age);
	if (Age > AStationPulseNetDrone::MaxRewindSeconds)
	{
		return EStationRifleResult::FrameTooOld;
	}
	if (Age < 0.)
	{
		return EStationRifleResult::FutureFrame;
	}
	if (LastValidatedFrameId && int32(FrameId - LastValidatedFrameId) < 0)
	{
		return EStationRifleResult::InvalidFrame;
	}

	LastValidatedFrameId = FrameId;
	NextFireTime = Now + StationRifleTrace::FireInterval;
	++AuthorityShotCount;
	// Neither the camera nor the physical world trace may shorten the segment at the target's live position.
	const auto WorldShot = StationRifleTrace::TraceFromMuzzle(Pawn, Pose.Muzzle, Pose.FarSightPoint, Drone);
	const FVector Start = Pose.Muzzle.GetLocation();
	LastRewindAudit.bHistoricalShielded = Frame.bShielded;
	FHitResult HistoricalHit;
	LastRewindAudit.bHistoricalHit =
	    Frame.bAlive && StationRifleTrace::IntersectOrientedBox(Start, WorldShot.TraceEnd, Frame.BoxCenter,
	                                                            Frame.BoxRotation, Frame.BoxExtent, HistoricalHit);
	const bool bWorldHitFirst = WorldShot.Hit.bBlockingHit && WorldShot.Hit.Time <= HistoricalHit.Time;
	// Keep the original camera-selected reach, including when a nearer wall only blocks the camera's line.
	const double SightReach = FVector::Distance(Pose.SightPoint, Start) + 2.;
	LastRewindAudit.bWorldOccluded =
	    LastRewindAudit.bHistoricalHit && (bWorldHitFirst || HistoricalHit.Distance > SightReach);
#if !UE_BUILD_SHIPPING
	// Captured only for comparing receipt-time collision with the authoritative rewind decision.
	const auto LiveShot = StationRifleTrace::TraceFromMuzzle(Pawn, Pose.Muzzle, Pose.SightPoint);
	LastRewindAudit.bCurrentHit = LiveShot.Hit.GetActor() == Drone;
#endif
	if (!LastRewindAudit.bHistoricalHit || LastRewindAudit.bWorldOccluded || Drone->IsCleared())
	{
		AShieldDrone::ReportRifleShot(Pawn, Start, nullptr);
		return EStationRifleResult::Miss;
	}

	HistoricalHit.HitObjectHandle = FActorInstanceHandle(Drone);
	HistoricalHit.Component = Cast<UPrimitiveComponent>(Drone->GetRootComponent());
	Drone->ResolveRifleHit(Pawn, 0, Frame.bShielded, &HistoricalHit);
	AShieldDrone::ReportRifleShot(Pawn, Start, Drone);
	return Frame.bShielded ? EStationRifleResult::Shield : EStationRifleResult::Hull;
}

void UStationNetRifleComponent::ServerRequestShot_Implementation(uint32 ShotId, uint32 DisplayedFrameId)
{
	auto* Pawn = CastChecked<AStationNetPulsePawn>(GetOwner());
	EStationRifleResult Result;
	if (ShotId != LastProcessedShotId + 1)
	{
		Result = int32(ShotId - LastProcessedShotId) <= 0 ? EStationRifleResult::Duplicate
		                                                  : EStationRifleResult::InvalidSequence;
	}
	else
	{
		LastProcessedShotId = ShotId;
		const uint32 PreviousShotCount = AuthorityShotCount;
		Result = ProcessShot(*Pawn, DisplayedFrameId);
		if (AuthorityShotCount != PreviousShotCount)
		{
			MulticastPlayShot(ShotId, Pawn->IsRifleSuppressed(), Pawn->IsUsingTwins(), IsLeftShot(ShotId));
		}
	}
	RecordShotResult(ShotId, DisplayedFrameId, Result);
	++ResultCount;
	ClientReceiveShotResult(ShotId, DisplayedFrameId, ResultCount, Result);
}

void UStationNetRifleComponent::MulticastPlayShot_Implementation(uint32 ShotId, bool bSuppressed, bool bTwins,
                                                                 bool bLeft)
{
	const auto* Pawn = CastChecked<AStationNetPulsePawn>(GetOwner());
	if (GetNetMode() == NM_DedicatedServer || Pawn->IsLocallyControlled())
	{
		return;
	}
	if (bTwins)
	{
		Pawn->GetRevolver(bLeft)->PlayShot(ShotId);
	}
	else
	{
		Pawn->GetRiflePresentation()->PlayShot(ShotId, bSuppressed);
	}
}

void UStationNetRifleComponent::ClientReceiveShotResult_Implementation(uint32 ShotId, uint32 FrameId,
                                                                       uint32 ReceiptCount, EStationRifleResult Result)
{
	RecordShotResult(ShotId, FrameId, Result);
	ResultCount = ReceiptCount;
}

void UStationNetRifleComponent::RecordShotResult(uint32 ShotId, uint32 FrameId, EStationRifleResult Result)
{
	// An invalid future id or a delayed older acknowledgement cannot replace the current HUD result.
	if (Result == EStationRifleResult::InvalidSequence || int32(ShotId - LastResultShotId) < 0)
	{
		return;
	}
	LastResultShotId = ShotId;
	LastResultFrameId = FrameId;
	LastShotResult = Result;
}
