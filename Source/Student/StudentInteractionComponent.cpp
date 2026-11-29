#include "StudentInteractionComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/OverlapResult.h"
#include "Math/NumericLimits.h"
#include "NightSchool/NightSchoolProp.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "StudentInteractableInterface.h"

UStudentInteractionComponent::UStudentInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	InteractionDistance = 300.0f;
	bDrawDebugTrace = false;
}

bool UStudentInteractionComponent::TraceForward(FHitResult& OutHit) const
{
	AActor* Owner = GetOwner();
	if (!Owner || !GetWorld())
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Owner->GetActorEyesViewPoint(ViewLocation, ViewRotation);

	const FVector TraceStart = ViewLocation;
	const FVector TraceEnd = TraceStart + (ViewRotation.Vector() * InteractionDistance);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(StudentInteractionTrace), false, Owner);
	const bool bHasHit = GetWorld()->LineTraceSingleByChannel(
		OutHit,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams);

	if (bDrawDebugTrace)
	{
		const FVector DebugEnd = bHasHit ? OutHit.ImpactPoint : TraceEnd;
		DrawDebugLine(GetWorld(), TraceStart, DebugEnd, bHasHit ? FColor::Green : FColor::Red, false, 0.05f, 0, 1.0f);
		if (bHasHit)
		{
			DrawDebugPoint(GetWorld(), OutHit.ImpactPoint, 8.0f, FColor::Yellow, false, 0.05f);
		}
	}

	return bHasHit;
}

void UStudentInteractionComponent::RefreshFocus()
{
	FocusedActor = ResolveFocus();
}

AActor* UStudentInteractionComponent::GetFocusedActor() const
{
	return FocusedActor.Get();
}

void UStudentInteractionComponent::SetInteractionDistance(float InDistance)
{
	InteractionDistance = FMath::Max(0.f, InDistance);
}

void UStudentInteractionComponent::TryInteract()
{
	RefreshFocus();
	if (AActor* Target = GetFocusedActor())
	{
		IStudentInteractableInterface::Execute_Interact(Target, GetOwner());
		RefreshFocus();
	}
}

AActor* UStudentInteractionComponent::ResolveFocus() const
{
	FHitResult DirectHit;
	AActor* Direct = TraceForward(DirectHit) ? DirectHit.GetActor() : nullptr;
	const AActor* Owner = GetOwner();
	if (!Owner || NearbyReach <= 0.f)
	{
		return Direct && Direct->GetClass()->ImplementsInterface(UStudentInteractableInterface::StaticClass()) ? Direct : nullptr;
	}

	const FVector ReachOrigin = Owner->GetActorLocation() + FVector(0.f, 0.f, 29.f);
	FVector Eye;
	FRotator View;
	Owner->GetActorEyesViewPoint(Eye, View);
	const FVector Forward = FRotator(0.f, View.Yaw, 0.f).Vector();
	const FVector Ray = View.Vector();
	constexpr float RetainReach = 12.f;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(StudentNearbyInteraction), false, Owner);

	auto Score = [&](const ANightSchoolProp* Prop, bool bDirect) -> double
	{
		const UBoxComponent* Volume = Prop ? Cast<UBoxComponent>(Prop->GetRootComponent()) : nullptr;
		if (!Volume || !Prop->GetActorEnableCollision() || Prop->GetPrompt().IsEmpty())
		{
			return TNumericLimits<double>::Max();
		}
		const FBox Bounds = Volume->Bounds.GetBox();
		const FVector Nearest = Bounds.GetClosestPointTo(ReachOrigin);
		const FVector Center = Bounds.GetCenter();
		const double Distance = FVector::Distance(ReachOrigin, Nearest);
		const double Facing = FVector::DotProduct(Forward, (Center - ReachOrigin).GetSafeNormal2D());
		const bool bFocused = FocusedActor.Get() == Prop;
		const float AllowedReach = NearbyReach + (bFocused ? RetainReach : 0.f);
		if (Distance > AllowedReach || (!bDirect && Facing < (Distance < 62.f ? .03f : .38f)))
		{
			return TNumericLimits<double>::Max();
		}
		const FVector Upper(Center.X, Center.Y, Bounds.Max.Z - .5);
		const FVector NearUpper(Nearest.X, Nearest.Y, Upper.Z);
		for (const FVector& Sample : {bDirect ? DirectHit.ImpactPoint : Center, NearUpper, Upper, Nearest})
		{
			FHitResult Blocker;
			if (!GetWorld()->LineTraceSingleByChannel(Blocker, ReachOrigin, Sample, ECC_Visibility, Params)
				|| Blocker.GetActor() == Prop)
			{
				const double LateralOffset = FMath::Abs(FVector::CrossProduct(Forward, Center - ReachOrigin).Z);
				const double AimError = FVector::CrossProduct(Ray, Sample - Eye).Size();
				const double Hold = bFocused ? 22.0 : 0.0;
				return bDirect ? -1000.0 : Distance * .95 + LateralOffset * .72 + AimError * .24 + (1.0 - Facing) * 43.0 - Hold;
			}
		}
		return TNumericLimits<double>::Max();
	};
	if (const ANightSchoolProp* Prop = Cast<ANightSchoolProp>(Direct);
		Prop && Score(Prop, true) < 0.0)
	{
		return Direct;
	}

	TArray<FOverlapResult> Overlaps;
	const FCollisionObjectQueryParams Objects(ECC_WorldDynamic);
	GetWorld()->OverlapMultiByObjectType(Overlaps, ReachOrigin, FQuat::Identity, Objects,
		FCollisionShape::MakeSphere(NearbyReach + RetainReach), Params);
	AActor* Best = nullptr;
	double BestScore = TNumericLimits<double>::Max();
	for (const FOverlapResult& Result : Overlaps)
	{
		AActor* Actor = Result.GetActor();
		const double Cost = Score(Cast<ANightSchoolProp>(Actor), false);
		if (Cost < BestScore)
		{
			Best = Actor;
			BestScore = Cost;
		}
	}
	return Best;
}
