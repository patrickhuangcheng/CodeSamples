#pragma once

#include "Engine/DataAsset.h"
#include "CoverTuning.generated.h"

USTRUCT(BlueprintType)
struct FCoverMovementTuning
{
	GENERATED_BODY()

	/** Base speed along the wall. */
	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="0", Units="cm/s"))
	float SlideSpeed = 125.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="0", Units="cm/s"))
	float CoverAimStrafeSpeed = 85.f;

	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="1", Units="cm/s"))
	float FreeWalkSpeed = 225.f;

	UPROPERTY(EditAnywhere, Category="Crouch", meta=(ClampMin="1", Units="cm/s"))
	float CrouchWalkSpeed = 125.f;

	UPROPERTY(EditAnywhere, Category="Crouch", meta=(ClampMin="1", Units="cm"))
	float CrouchHalfHeight = 60.f;

	UPROPERTY(EditAnywhere, Category="Cover", meta=(ClampMin="0", Units="cm"))
	float CoverContactDistance = 10.f;

	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="1", Units="cm/s"))
	float JumpSpeed = 430.f;

	/** Last authored pose before blending into locomotion, in clip seconds. */
	UPROPERTY(EditAnywhere, Category="Roll", meta=(ClampMin="0.01", Units="s"))
	float FrontRollExitTime = .40f;

	UPROPERTY(EditAnywhere, Category="Roll", meta=(ClampMin="0.01", Units="s"))
	float BackRollExitTime = .60f;

	UPROPERTY(EditAnywhere, Category="Roll", meta=(ClampMin="0.01", Units="s"))
	float SideRollExitTime = .40f;

	UPROPERTY(EditAnywhere, Category="Roll", meta=(ClampMin="0.01", Units="s"))
	float RollExitBlendTime = .20f;

	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="1", Units="cm/s^2"))
	float FreeAcceleration = 780.f;

	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="1", Units="cm/s^2"))
	float FreeBraking = 1650.f;

	/** Acceleration and braking along the wall in cm/s squared. */
	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="0.001"))
	float SlideAcceleration = 780.0f;

	/** Shift scales slide speed, gait and action progress together. */
	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="1"))
	float SprintMultiplier = 1.35f;

	/** Change in action speed multiplier per second when Shift is pressed or released. */
	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="0.001"))
	float TempoChangeRate = 3.5f;

	/** Distance inside each wall end at which the pawn stops. */
	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="0.0", Units="cm"))
	float RailEndInset = 32.0f;

	/** Distance from a rail end that allows a side peek. */
	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="0.0", Units="cm"))
	float EdgeTolerance = 1.0f;

	/** Sideways displacement at full peek. */
	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="0.0", Units="cm"))
	float PeekDistance = 52.0f;
};

USTRUCT(BlueprintType)
struct FCoverTurnTiming
{
	GENERATED_BODY()

	/** Turn time is the destination clip length times this scale, limited by Min and Max. */
	UPROPERTY(EditAnywhere, Category="Timing", meta=(ClampMin="0.001"))
	float ClipTimeScale = 0.82f;

	UPROPERTY(EditAnywhere, Category="Timing", meta=(ClampMin="0.001", Units="s"))
	float MinTurnTime = 0.70f;

	UPROPERTY(EditAnywhere, Category="Timing", meta=(ClampMin="0.001", Units="s"))
	float MaxTurnTime = 1.05f;

	/** Lowering to change shoulders while aim is held. */
	UPROPERTY(EditAnywhere, Category="Timing", meta=(ClampMin="0.001", Units="s"))
	float RetractTime = 0.36f;

	/** Returning to aim after a shoulder change. */
	UPROPERTY(EditAnywhere, Category="Timing", meta=(ClampMin="0.001", Units="s"))
	float ReAimTime = 0.43f;
};

USTRUCT(BlueprintType)
struct FCoverCameraTuning
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Framing", meta=(ClampMin="0.0", Units="cm"))
	float RestArmLength = 240.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(ClampMin="0.0", Units="cm"))
	float AimArmLength = 190.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(ClampMin="0", Units="cm"))
	float RollArmExtension = 70.f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(ClampMin="5", ClampMax="170", Units="deg"))
	float RestFOV = 75.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(ClampMin="5", ClampMax="170", Units="deg"))
	float AimFOV = 62.0f;

	/** Initial socket offset before the first gameplay tick. */
	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float StartShoulderOffset = 38.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float HighShoulderWidth = 25.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float FreeShoulderWidth = 52.f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float LowShoulderWidth = 64.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float AimShoulderWidth = 62.0f;

	/** Extra width halfway through the peek. */
	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float PeekArcWidth = 28.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float SocketHeight = 6.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float HighPivotHeight = 60.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float LowPivotHeight = -6.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float LowSideAimHeight = 25.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float LowOverAimHeight = 54.0f;

	UPROPERTY(EditAnywhere, Category="Shoulder crossing", meta=(Units="cm"))
	float HighTurnArmExtension = 18.0f;

	UPROPERTY(EditAnywhere, Category="Shoulder crossing", meta=(Units="cm"))
	float LowTurnArmExtension = 54.0f;

	UPROPERTY(EditAnywhere, Category="Shoulder crossing", meta=(Units="cm"))
	float HighTurnLift = 20.0f;

	UPROPERTY(EditAnywhere, Category="Shoulder crossing", meta=(Units="cm"))
	float LowTurnLift = -5.0f;

	UPROPERTY(EditAnywhere, Category="Shoulder crossing", meta=(Units="deg"))
	float HighTurnPitch = -1.5f;

	UPROPERTY(EditAnywhere, Category="Shoulder crossing", meta=(Units="deg"))
	float LowTurnPitch = -3.0f;

	/** Speed at which the camera settles into aim. */
	UPROPERTY(EditAnywhere, Category="Framing", meta=(ClampMin="0.001"))
	float AimFollowSpeed = 12.0f;

	/** Time for the remaining camera framing error to halve. */
	UPROPERTY(EditAnywhere, Category="Framing", meta=(ClampMin=".001", Units="s"))
	float FramingHalfLife = .085f;

	UPROPERTY(EditAnywhere, Category="Look", meta=(ClampMin=".001", Units="s"))
	float LookHalfLife = .045f;

	/** Time to ease the free-look yaw target back to the movement heading after releasing Alt. */
	UPROPERTY(EditAnywhere, Category="Look", meta=(ClampMin="0.0", Units="s"))
	float FreeLookReturnEaseTime = .24f;

	UPROPERTY(EditAnywhere, Category="Aim assist", meta=(ClampMin="1", ClampMax="80", Units="deg"))
	float AcquireAngle = 28.f;

	/** Lateral framing compensation when changing shoulders during aim. */
	UPROPERTY(EditAnywhere, Category="Framing", meta=(Units="cm"))
	float ReAimOffset = 40.0f;

	UPROPERTY(EditAnywhere, Category="Collision", meta=(ClampMin="0.001", Units="cm"))
	float ProbeRadius = 10.0f;

	UPROPERTY(EditAnywhere, Category="Framing", meta=(ClampMin="0", ClampMax="1"))
	float MotionBlurAmount = 0.12f;

	UPROPERTY(EditAnywhere, Category="Look", meta=(ClampMin="0.0"))
	float MouseSensitivity = 0.16f;

	/** Keyboard yaw in degrees per second. */
	UPROPERTY(EditAnywhere, Category="Look", meta=(ClampMin="0.0"))
	float KeyYawRate = 75.0f;

	/** Keyboard pitch in degrees per second. */
	UPROPERTY(EditAnywhere, Category="Look", meta=(ClampMin="0.0"))
	float KeyPitchRate = 55.0f;

	UPROPERTY(EditAnywhere, Category="Look", meta=(ClampMin="0", ClampMax="180", Units="deg"))
	float YawLimit = 80.0f;

	UPROPERTY(EditAnywhere, Category="Look", meta=(ClampMin="0", ClampMax="89", Units="deg"))
	float PitchLimit = 35.0f;
};

/** Shared normal and Shift cover settings for the playable TestPawn. */
UCLASS(BlueprintType)
class TACTICALSHOOTERLAB_API UCoverTuning : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Maximum secondary offset on each of Elara's chest bones. Zero disables it. */
	UPROPERTY(EditAnywhere, Category="Secondary Motion", meta=(ClampMin="0", ClampMax="5", Units="cm"))
	float ChestMotion = 4.5f;

	/** Maximum secondary offset on the weighted pelvis and attached clothing. */
	UPROPERTY(EditAnywhere, Category="Secondary Motion", meta=(ClampMin="0", ClampMax="4", Units="cm"))
	float HipMotion = 3.6f;

	/** Coordinate pelvic turn with the stride and carry part of the motion through the lumbar spine. */
	UPROPERTY(EditAnywhere, Category="Secondary Motion", meta=(ClampMin="0", ClampMax="1"))
	float BackFollowThrough = .8f;

	UPROPERTY(EditAnywhere, Category="Movement")
	FCoverMovementTuning Movement;

	UPROPERTY(EditAnywhere, Category="Shoulder")
	FCoverTurnTiming HighCover;

	UPROPERTY(EditAnywhere, Category="Shoulder")
	FCoverTurnTiming LowCover;

	/** Turn phase acceleration, including reversal towards the original shoulder. */
	UPROPERTY(EditAnywhere, Category="Shoulder", meta=(ClampMin="0.001"))
	float TurnAcceleration = 12.f;

	UPROPERTY(EditAnywhere, Category="Shoulder", meta=(ClampMin="0.001", Units="s"))
	float PoseBlendTime = 0.14f;

	/** Extra upper-body reach past the left edge for the right-handed grip. */
	UPROPERTY(EditAnywhere, Category="Aiming", meta=(ClampMin="0", ClampMax="12", Units="cm"))
	float LeftPeekClearance = 4.f;

	/** Clearance around Elara's head pivot, including the hair swept by a side peek. */
	UPROPERTY(EditAnywhere, Category="Cover|Head Clearance", meta=(ClampMin="0", Units="cm"))
	float PeekHeadRadius = 35.f;

	UPROPERTY(EditAnywhere, Category="Aiming|Obstruction", meta=(ClampMin="1", ClampMax="85", Units="deg"))
	float BarrelRaiseAngle = 74.f;

	UPROPERTY(EditAnywhere, Category="Aiming|Obstruction", meta=(ClampMin="0.01", Units="s"))
	float BarrelRaiseTime = .18f;

	UPROPERTY(EditAnywhere, Category="Aiming|Obstruction", meta=(ClampMin="0.01", Units="s"))
	float BarrelLowerTime = .22f;

	UPROPERTY(EditAnywhere, Category="Camera")
	FCoverCameraTuning Camera;

	UPROPERTY(EditAnywhere, Category="Weapon Feedback", meta=(ClampMin="0", ClampMax="3", Units="deg"))
	float ShotKickPitch = .65f;

	UPROPERTY(EditAnywhere, Category="Weapon Feedback", meta=(ClampMin="0.05", ClampMax="0.25", Units="s"))
	float ShotRecoveryTime = .18f;

	UPROPERTY(EditAnywhere, Category="Player Feedback")
	TObjectPtr<UTexture2D> DamageVignette;

	UPROPERTY(EditAnywhere, Category="Player Feedback", meta=(ClampMin="0", ClampMax="1"))
	float DamageVignetteOpacity = .62f;

	UPROPERTY(EditAnywhere, Category="Player Feedback", meta=(ClampMin="0.01", Units="s"))
	float DamageVignetteDuration = .55f;
};
