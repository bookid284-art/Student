#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StudentInteractableInterface.h"
#include "NightSchoolTypes.h"
#include "NightSchoolProp.generated.h"

class UBoxComponent;
class UMaterialInterface;
class UStaticMeshComponent;

UCLASS()
class STUDENT_API ANightSchoolProp : public AActor, public IStudentInteractableInterface
{
	GENERATED_BODY()

public:
	ANightSchoolProp();

	virtual void Tick(float DeltaSeconds) override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	void Configure(ENightPropId InId, const FVector& InExtent, const FLinearColor& InColor, const FText& InPrompt, const FVector& InSlide);
	ENightPropId GetPropId() const { return PropId; }
	const FText& GetPrompt() const;
	void SetPrompt(const FText& InPrompt);
	void SetAvailable(bool bInAvailable);
	bool IsAvailable() const { return bAvailable; }
	void OpenDoor();
	void CloseDoor();
	bool IsDoorOpen() const { return bDoorOpen; }
	bool IsDoor() const { return bDoor; }
	void Consume();
	void Revive();
	bool IsConsumed() const { return bConsumed; }
	void SetMarker(FName InMarker);
	FName GetMarker() const { return Marker; }

private:
	void BuildDoorHardware(const FVector& Extent);
	bool IsSwingDoor() const;
	void SetSwingDoorPose(float Progress);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> CollisionBox;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DoorTimber;

	ENightPropId PropId = ENightPropId::Phone;
	FName Marker;
	FText Prompt;
	FVector ClosedLocation = FVector::ZeroVector;
	FVector OpenLocation = FVector::ZeroVector;
	float DoorProgress = 0.f;
	bool bAvailable = true;
	bool bDoor = false;
	bool bDoorOpen = false;
	bool bSlideDone = false;
	bool bConsumed = false;
};
