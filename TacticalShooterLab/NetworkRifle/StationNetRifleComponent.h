#pragma once

#include "Components/ActorComponent.h"
#include "StationNetRifleComponent.generated.h"

class AStationNetPulsePawn;
class AStationPulseNetDrone;

UENUM(BlueprintType)
enum class EStationRifleResult : uint8
{
	None,
	Shield,
	Hull,
	Miss,
	Obstructed,
	RateLimited,
	PlayerUnavailable,
	Duplicate,
	InvalidSequence,
	NoHistory,
	InvalidFrame,
	FrameTooOld,
	FutureFrame
};

struct FStationRifleRewindAudit
{
	uint32 CurrentFrameId = 0;
	FVector CurrentCenter = FVector::ZeroVector;
	uint32 SampleFrameId = 0;
	float AgeSeconds = 0.f;
	bool bHistoricalHit = false;
	bool bCurrentHit = false;
	bool bHistoricalShielded = false;
	bool bCurrentShielded = false;
	bool bWorldOccluded = false;
};

UCLASS()
class TACTICALSHOOTERLAB_API UStationNetRifleComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStationNetRifleComponent();
	void PressTrigger();
	void ReleaseTrigger();
	void ResetFiringHand();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	// Only the input sequence and the displayed server snapshot are sent; authority owns geometry, time and shield.
	UFUNCTION(Server, Reliable)
	void ServerRequestShot(uint32 ShotId, uint32 DisplayedFrameId = 0);

	EStationRifleResult GetLastShotResult() const
	{
		return LastShotResult;
	}

	uint32 GetLastResultShotId() const
	{
		return LastResultShotId;
	}

	uint32 GetResultCount() const
	{
		return ResultCount;
	}

	uint32 GetLastSentShotId() const
	{
		return LastSentShotId;
	}

	uint32 GetLastSentFrameId() const
	{
		return LastSentFrameId;
	}

	uint32 GetLastResultFrameId() const
	{
		return LastResultFrameId;
	}

	bool WasLastHistoricalShielded() const
	{
		return LastShotResult == EStationRifleResult::Shield;
	}

	const FStationRifleRewindAudit& GetLastRewindAudit() const
	{
		return LastRewindAudit;
	}

	uint32 GetAuthorityShotCount() const
	{
		return AuthorityShotCount;
	}

	uint32 GetInputCount() const
	{
		return InputCount;
	}

	uint32 GetLocalBlockCount() const
	{
		return LocalBlockCount;
	}

	EStationRifleResult GetLastLocalBlockReason() const
	{
		return LastLocalBlockReason;
	}

private:
	struct FShotPose
	{
		FTransform Muzzle;
		FVector SightPoint;
		FVector FarSightPoint;
	};
	void TryLocalShot(bool bNewPress);
	AStationPulseNetDrone* GetRoomTarget();
	EStationRifleResult CheckShotPose(const AStationNetPulsePawn& Pawn, const AStationPulseNetDrone* Target,
	                                  double ReadyTime, bool& bWasBlocked, FShotPose& Pose, uint32 ShotId) const;
	void RecordShotResult(uint32 ShotId, uint32 FrameId, EStationRifleResult Result);
	EStationRifleResult ProcessShot(AStationNetPulsePawn& Pawn, uint32 FrameId);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayShot(uint32 ShotId, bool bSuppressed, bool bTwins, bool bLeft);

	UFUNCTION(Client, Reliable)
	void ClientReceiveShotResult(uint32 ShotId, uint32 FrameId, uint32 ReceiptCount, EStationRifleResult Result);

	uint32 LastSentShotId = 0;
	uint32 FirstTwinShotId = 1;
	bool IsLeftShot(uint32 ShotId) const
	{
		return ((ShotId - FirstTwinShotId) & 1u) != 0;
	}

	uint32 LastSentFrameId = 0;
	uint32 LastResultFrameId = 0;
	uint32 LastValidatedFrameId = 0;
	TWeakObjectPtr<AStationPulseNetDrone> RoomTarget;
	FStationRifleRewindAudit LastRewindAudit;
	uint32 LastProcessedShotId = 0;
	uint32 AuthorityShotCount = 0;
	uint32 ResultCount = 0;
	uint32 LastResultShotId = 0;
	EStationRifleResult LastShotResult = EStationRifleResult::None;
	double NextFireTime = 0.;
	bool bBarrelBlocked = false;
	uint32 InputCount = 0;
	uint32 LocalBlockCount = 0;
	EStationRifleResult LastLocalBlockReason = EStationRifleResult::None;
	double NextLocalFireTime = 0.;
	bool bLocalBarrelBlocked = false;
	bool bTriggerHeld = false;
};
