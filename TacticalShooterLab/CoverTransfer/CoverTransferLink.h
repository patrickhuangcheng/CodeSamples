#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoverTransferLink.generated.h"

class UBoxComponent;
class UArrowComponent;
class ULineBatchComponent;
class UCanvas;
class ACoverTestPawn;

/** Both endpoint boxes surround a tucked pawn. Local +X points into that endpoint's wall. */
UCLASS()
class TACTICALSHOOTERLAB_API ACoverTransferLink : public AActor
{
	GENERATED_BODY()

public:
	ACoverTransferLink();

	UPROPERTY(VisibleAnywhere, Category="Transfer")
	TObjectPtr<UBoxComponent> FromVolume;

	UPROPERTY(VisibleAnywhere, Category="Transfer")
	TObjectPtr<UBoxComponent> ToVolume;

	UPROPERTY(EditInstanceOnly, Category="Transfer")
	TObjectPtr<AActor> FromWall;

	UPROPERTY(EditInstanceOnly, Category="Transfer")
	TObjectPtr<AActor> ToWall;

	UPROPERTY(EditAnywhere, Category="Transfer")
	bool bBidirectional = true;

	/** Horizontal camera angle either side of the line from the player to the destination. */
	UPROPERTY(EditAnywhere, Category="Transfer", meta=(ClampMin="1", ClampMax="89", Units="deg"))
	float ViewHalfAngle = 30.f;

	/** Half-angle when looking back from To. Zero uses ViewHalfAngle in both directions. */
	UPROPERTY(EditAnywhere, Category="Transfer", meta=(EditCondition="bBidirectional", ClampMin="0", ClampMax="89", Units="deg"))
	float ReturnViewHalfAngle = 0.f;

	float SelectionHalfAngle(bool bReverse) const
	{
		return bReverse && ReturnViewHalfAngle > 0.f ? ReturnViewHalfAngle : ViewHalfAngle;
	}

	UPROPERTY(EditAnywhere, Category="Transfer", meta=(ClampMin="1", Units="cm"))
	float MaxTravelDistance = 650.f;

	UPROPERTY(EditAnywhere, Category="Transfer", meta=(ClampMin="1", Units="cm/s"))
	float TravelSpeed = 800.f;

	UPROPERTY(EditAnywhere, Category="Transfer")
	bool bUseBend = false;

	UPROPERTY(EditAnywhere, Category="Transfer", meta=(EditCondition="bUseBend", MakeEditWidget))
	FVector BendOffset = FVector(100, 100, 0);

	FVector BendLocation() const
	{
		return GetActorTransform().TransformPosition(BendOffset);
	}

	UBoxComponent* Source(bool bReverse) const;
	UBoxComponent* Destination(bool bReverse) const;
	AActor* DestinationWall(bool bReverse) const;

#if WITH_EDITORONLY_DATA
	/** Optional when the level contains exactly one CoverTestPawn. */
	UPROPERTY(EditInstanceOnly, Category="Route Check")
	TObjectPtr<ACoverTestPawn> TestPawn;

	UPROPERTY(EditInstanceOnly, Category="Route Check", meta=(DisplayName="检查回程"))
	bool bCheckReturn = false;

	UPROPERTY(EditInstanceOnly, Category="Route Check", meta=(DisplayName="蹲姿胶囊"))
	bool bCheckCrouched = false;

	/** Centimetres along the source box local X/Y axes, relative to its centre. */
	UPROPERTY(EditInstanceOnly, Category="Route Check")
	FVector2D OutboundStartOffset = FVector2D::ZeroVector;

	UPROPERTY(EditInstanceOnly, Category="Route Check")
	FVector2D ReturnStartOffset = FVector2D::ZeroVector;

	UPROPERTY(VisibleInstanceOnly, Transient, Category="Route Check", meta=(DisplayName="上次检查结果"))
	FString CheckResult;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> CheckHitActor;

	UPROPERTY()
	TObjectPtr<ULineBatchComponent> CheckDrawing;
#endif

#if WITH_EDITOR
	UFUNCTION(BlueprintCallable, CallInEditor, Category="Route Check", meta=(DisplayName="检查路线"))
	void CheckRoute();

	UFUNCTION(BlueprintCallable, CallInEditor, Category="Route Check", meta=(DisplayName="选中命中物体"))
	void SelectCheckHit();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostRegisterAllComponents() override;

private:
	virtual void BeginDestroy() override;
	void DrawCheckLabel(UCanvas* Canvas, APlayerController* Controller);
	FDelegateHandle CheckLabelHandle;
	bool bCheckPassed = false;
	void RefreshGuides();
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UArrowComponent> Guides[8];
#endif
};
