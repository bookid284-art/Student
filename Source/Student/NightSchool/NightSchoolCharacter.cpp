#include "NightSchool/NightSchoolCharacter.h"

#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Math/RotationMatrix.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "NightSchool/NightSchoolArt.h"
#include "NightSchool/NightSchoolDirector.h"
#include "NightSchool/NightSchoolSlate.h"
#include "Student.h"
#include "StudentInteractionComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SViewport.h"

namespace
{
	constexpr float BaseFieldOfView = 74.f;
	constexpr float JumpBufferDuration = .11f;
	constexpr float ShortJumpSpeed = 150.f;

	class FNightSchoolInputDeviceTracker final : public IInputProcessor
	{
	public:
		FNightSchoolInputDeviceTracker(ANightSchoolCharacter* InPlayer, const TSharedPtr<SWidget>& InHud)
			: Player(InPlayer), Hud(InHud) {}

		void Tick(float, FSlateApplication&, TSharedRef<ICursor>) override {}

		bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Event) override
		{
			if (!Event.IsRepeat())
			{
				Observe(Event.GetUserIndex(), Event.GetKey().IsGamepadKey());
			}
			return false;
		}

		bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& Event) override
		{
			if (Event.GetKey().IsGamepadKey() && FMath::Abs(Event.GetAnalogValue()) >= .23f)
			{
				Observe(Event.GetUserIndex(), true);
			}
			return false;
		}

		bool HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent& Event) override
		{
			if (Event.GetCursorDelta().SizeSquared() >= 4.f)
			{
				Observe(Event.GetUserIndex(), false);
			}
			return false;
		}

		bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& Event) override
		{
			Observe(Event.GetUserIndex(), false);
			return false;
		}

	private:
		void Observe(int32 User, bool bGamepad) const
		{
			if (ANightSchoolCharacter* Current = Player.Get())
			{
				UGameViewportClient* Client = Current->GetWorld() ? Current->GetWorld()->GetGameViewport() : nullptr;
				const TSharedPtr<SViewport> Viewport = Client ? Client->GetGameViewportWidget() : nullptr;
				const TSharedPtr<SWidget> Widget = Hud.Pin();
				const auto HasFocus = [User](const TSharedPtr<SWidget>& Target)
				{
					return Target && (Target->HasUserFocus(User).IsSet() || Target->HasUserFocusedDescendants(User));
				};
				if (HasFocus(Widget) || HasFocus(Viewport))
				{
					Current->SetGamepadInputActive(bGamepad);
				}
			}
		}

		TWeakObjectPtr<ANightSchoolCharacter> Player;
		TWeakPtr<SWidget> Hud;
	};

	void MapAxisKey(UInputMappingContext* Context, UInputAction* Action, const FKey& Key, bool bNegate, bool bToY, UObject* Outer)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
		if (bToY)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Outer);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Mapping.Modifiers.Add(Swizzle);
		}
		if (bNegate)
		{
			UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Outer);
			Mapping.Modifiers.Add(Negate);
		}
	}
}

ANightSchoolCharacter::ANightSchoolCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.Add(TEXT("NightSchool"));

	GetCapsuleComponent()->InitCapsuleSize(36.f, 88.f);
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = false;
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->MaxWalkSpeedCrouched = CrouchSpeed;
	Movement->MaxAcceleration = 2280.f;
	Movement->GroundFriction = 10.f;
	Movement->bUseSeparateBrakingFriction = true;
	Movement->BrakingFriction = 5.5f;
	Movement->BrakingFrictionFactor = 1.f;
	Movement->BrakingDecelerationWalking = 2580.f;
	Movement->JumpZVelocity = 338.f;
	Movement->GravityScale = 1.22f;
	Movement->AirControl = .36f;
	Movement->AirControlBoostMultiplier = 1.35f;
	Movement->AirControlBoostVelocityThreshold = 95.f;
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
	Movement->SetCrouchedHalfHeight(60.f);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyAsset(TEXT("/Game/NightSchool/Characters/SM_XuZhixia_Night"));
	StudentBodyAsset = BodyAsset.Object;
	static ConstructorHelpers::FObjectFinderOptional<USkeletalMesh> Rig(TEXT("/Game/NightSchool/Characters/PortraitStyle/SK_XuZhixia/SkeletalMeshes/SK_XuZhixia"));
	static ConstructorHelpers::FObjectFinderOptional<UAnimSequence> Idle(TEXT("/Game/NightSchool/Characters/PortraitStyle/SK_XuZhixia/SkeletalMeshes/SK_XuZhixiaNS_Idle"));
	static ConstructorHelpers::FObjectFinderOptional<UAnimSequence> Walk(TEXT("/Game/NightSchool/Characters/PortraitStyle/SK_XuZhixia/SkeletalMeshes/SK_XuZhixiaNS_Walk"));
	static ConstructorHelpers::FObjectFinderOptional<UAnimSequence> Run(TEXT("/Game/NightSchool/Characters/PortraitStyle/SK_XuZhixia/SkeletalMeshes/SK_XuZhixiaNS_Run"));
	static ConstructorHelpers::FObjectFinderOptional<UAnimSequence> CrouchIdle(TEXT("/Game/NightSchool/Characters/PortraitStyle/SK_XuZhixia/SkeletalMeshes/SK_XuZhixiaNS_CrouchIdle"));
	static ConstructorHelpers::FObjectFinderOptional<UAnimSequence> CrouchWalk(TEXT("/Game/NightSchool/Characters/PortraitStyle/SK_XuZhixia/SkeletalMeshes/SK_XuZhixiaNS_CrouchWalk"));
	BodyIdle = Idle.Get();
	BodyWalk = Walk.Get();
	BodyRun = Run.Get();
	BodyCrouchIdle = CrouchIdle.Get();
	BodyCrouchWalk = CrouchWalk.Get();
	GetMesh()->SetSkeletalMeshAsset(Rig.Get());
	GetMesh()->SetHiddenInGame(!Rig.Get());
	GetMesh()->SetCastShadow(true);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	Camera->bUsePawnControlRotation = false;
	Camera->SetFieldOfView(BaseFieldOfView);

	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(Camera);
	Flashlight->SetRelativeLocation(FVector(18.f, 0.f, -6.f));
	Flashlight->SetRelativeRotation(FRotator(-6.f, 0.f, 0.f));
	Flashlight->SetMobility(EComponentMobility::Movable);
	Flashlight->bUseInverseSquaredFalloff = false;
	Flashlight->SetIntensity(13.f);
	Flashlight->SetAttenuationRadius(1900.f);
	Flashlight->SetInnerConeAngle(10.f);
	Flashlight->SetOuterConeAngle(32.f);
	Flashlight->SetLightColor(FLinearColor(0.91f, 0.96f, 0.90f));
	Flashlight->SetCastShadows(true);
	Flashlight->SetVisibility(false);

	Interaction = CreateDefaultSubobject<UStudentInteractionComponent>(TEXT("Interaction"));
}

void ANightSchoolCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (Interaction)
	{
		Interaction->SetInteractionDistance(280.f);
		Interaction->EnableNearbyFocus(160.f);
	}
	if (Flashlight)
	{
		Flashlight->SetVisibility(false);
		Flashlight->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
	BuildBody();
	UpdateBodyPose(true);
}

void ANightSchoolCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DetachHud();
	Super::EndPlay(EndPlayReason);
}

void ANightSchoolCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	AttachHud();
}

void ANightSchoolCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bMappingAdded)
	{
		AddMappingContext();
	}
	if (Interaction)
	{
		Interaction->RefreshFocus();
	}
	if (bEnded)
	{
		GetCharacterMovement()->StopMovementImmediately();
		UpdateLean(DeltaSeconds);
		return;
	}

	UpdateLocomotion(DeltaSeconds);
	UpdateLean(DeltaSeconds);

	if (bFlashlightOn)
	{
		Battery = FMath::Max(0.f, Battery - DeltaSeconds * 0.4f);
		if (Battery <= 0.f)
		{
			bFlashlightOn = false;
		}
	}
	if (Flashlight)
	{
		Flashlight->SetVisibility(bFlashlightOn && Battery > 0.f);
	}
}

bool ANightSchoolCharacter::IsMovementInputBlocked() const
{
	return bReading || bPreviewing || bEnded || bJournalOpen || bBackpackOpen || bSaveMenuOpen;
}

void ANightSchoolCharacter::ResetMovementInput()
{
	MoveStopped();
	bSprintHeld = false;
	bGamepadSprint = false;
	SprintAmount = 0.f;
	bJumpHeld = false;
	bCanShortenJump = false;
	JumpBufferRemaining = 0.f;
	StopJumping();
	ConsumeMovementInputVector();
}

void ANightSchoolCharacter::UpdateLocomotion(float DeltaSeconds)
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	const bool bGrounded = Movement->IsMovingOnGround();
	const bool bLean = FMath::Abs(LeanAlpha) >= .2f || bLeanLeft != bLeanRight;
	if (MoveAxis.Y <= .2f || bIsCrouched || bLean || bExhausted)
	{
		bGamepadSprint = false;
	}
	const bool bCanSprint = !IsMovementInputBlocked() && (bSprintHeld || bGamepadSprint) && !bIsCrouched && !bLean && MoveAxis.Y > .2f;
	const float ForwardSpeed = FVector::DotProduct(GetVelocity(), GetActorForwardVector());
	if (bGrounded && bCanSprint && !bExhausted && ForwardSpeed > WalkSpeed * .65f)
	{
		Stamina = FMath::Max(0.f, Stamina - DeltaSeconds);
		bExhausted = Stamina <= 0.f;
	}
	else if (bGrounded)
	{
		Stamina = FMath::Min(MaxStamina, Stamina + DeltaSeconds * .62f);
		if (Stamina >= MaxStamina * .4f)
		{
			bExhausted = false;
		}
	}

	if (bGrounded || IsMovementInputBlocked())
	{
		const bool bSprint = bGrounded && bCanSprint && !bExhausted;
		SprintAmount = FMath::FInterpConstantTo(SprintAmount, bSprint ? 1.f : 0.f, DeltaSeconds, bSprint ? 5.2f : 8.f);
	}
	const float LeanScale = bLean ? .62f : 1.f;
	Movement->MaxWalkSpeed = FMath::Lerp(WalkSpeed, SprintSpeed, SprintAmount) * LeanScale;
	Movement->MaxWalkSpeedCrouched = CrouchSpeed * LeanScale;

	if (JumpBufferRemaining > 0.f)
	{
		if (bGrounded && !bIsCrouched && !Movement->bWantsToCrouch && !IsMovementInputBlocked())
		{
			JumpBufferRemaining = 0.f;
			Jump();
		}
		else
		{
			JumpBufferRemaining = FMath::Max(0.f, JumpBufferRemaining - DeltaSeconds);
		}
	}
}

void ANightSchoolCharacter::GetActorEyesViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	if (Camera)
	{
		OutLocation = Camera->GetComponentLocation();
		OutRotation = Camera->GetComponentRotation();
		return;
	}
	Super::GetActorEyesViewPoint(OutLocation, OutRotation);
}

bool ANightSchoolCharacter::IsFlashlightHitting(const FVector& WorldPoint) const
{
	if (!bFlashlightOn || Battery <= 1.f || !Camera)
	{
		return false;
	}
	const FVector ToPoint = WorldPoint - Camera->GetComponentLocation();
	if (ToPoint.SizeSquared() > FMath::Square(760.f))
	{
		return false;
	}
	return FVector::DotProduct(Camera->GetForwardVector(), ToPoint.GetSafeNormal()) > 0.84f;
}

AActor* ANightSchoolCharacter::GetFocusedActor() const
{
	return Interaction ? Interaction->GetFocusedActor() : nullptr;
}

void ANightSchoolCharacter::SetReading(bool bInReading)
{
	if (bReading == bInReading)
	{
		return;
	}
	bReading = bInReading;
	if (bReading)
	{
		ResetMovementInput();
		bHudCursor = false;
	}
	SetDocumentInput(bReading || bJournalOpen || bBackpackOpen || bSaveMenuOpen);
}

void ANightSchoolCharacter::SetPreviewing(bool bInPreview)
{
	bPreviewing = bInPreview;
	if (bPreviewing)
	{
		ResetMovementInput();
		bLeanLeft = false;
		bLeanRight = false;
		GetCharacterMovement()->StopMovementImmediately();
	}
}

void ANightSchoolCharacter::ApplyResume(const FVector& Location, const FRotator& View, float InBattery, float InStamina, bool bWasCrouched, bool bLightOn)
{
	bViewReady = false;
	LandingDip = 0.f;
	ResetMovementInput();
	UCharacterMovementComponent* Move = GetCharacterMovement();
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float CrouchedHalf = Move ? Move->GetCrouchedHalfHeight() : 60.f;
	float StandingHalf = 88.f;
	if (const ANightSchoolCharacter* Defaults = GetDefault<ANightSchoolCharacter>())
	{
		if (const UCapsuleComponent* DefaultCapsule = Defaults->GetCapsuleComponent())
		{
			StandingHalf = DefaultCapsule->GetUnscaledCapsuleHalfHeight();
		}
	}

	if (Move)
	{
		Move->StopMovementImmediately();
		Move->bWantsToCrouch = false;
	}
	if (Capsule && Capsule->GetUnscaledCapsuleHalfHeight() != StandingHalf)
	{
		Capsule->SetCapsuleSize(Capsule->GetUnscaledCapsuleRadius(), StandingHalf, false);
	}
	bIsCrouched = false;

	FVector Target = Location;
	if (bWasCrouched)
	{
		// 印台记下的是蹲着时的胶囊中心。先抬回站立高度，再让移动组件蹲下去，退回时才不会嵌进地板。
		Target.Z += FMath::Max(0.f, StandingHalf - CrouchedHalf);
	}
	SetActorLocation(Target, false, nullptr, ETeleportType::TeleportPhysics);
	if (Move)
	{
		Move->SetMovementMode(MOVE_Walking);
	}
	if (Controller)
	{
		Controller->SetControlRotation(View);
	}
	Battery = FMath::Clamp(InBattery, 0.f, 100.f);
	Stamina = FMath::Clamp(InStamina, 0.f, MaxStamina);
	bExhausted = Stamina < MaxStamina * 0.4f;
	bFlashlightOn = bLightOn && Battery > 1.f;
	bLeanLeft = false;
	bLeanRight = false;
	LeanAlpha = 0.f;
	if (Camera)
	{
		Camera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
		Camera->SetWorldRotation(View);
		Camera->SetFieldOfView(BaseFieldOfView);
	}
	if (bWasCrouched)
	{
		Crouch();
	}
	UpdateLean(0.f);
}

void ANightSchoolCharacter::BuildBody()
{
	if (BodyRoot || GetMesh()->GetSkeletalMeshAsset())
	{
		return;
	}
	BodyRoot = NewObject<USceneComponent>(this, TEXT("BodyRoot"));
	BodyRoot->SetupAttachment(GetCapsuleComponent());
	BodyRoot->SetRelativeLocation(FVector(0.f, 0.f, -88.f));
	BodyRoot->RegisterComponent();

	if (StudentBodyAsset)
	{
		StudentBody = NewObject<UStaticMeshComponent>(this, TEXT("StudentBody"));
		StudentBody->SetupAttachment(BodyRoot);
		StudentBody->SetStaticMesh(StudentBodyAsset);
		StudentBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		StudentBody->SetCastShadow(false);
		StudentBody->RegisterComponent();
		return;
	}

	const FLinearColor Skin(0.62f, 0.45f, 0.36f);
	const FLinearColor Hair(0.06f, 0.05f, 0.045f);
	const FLinearColor Jacket(0.12f, 0.18f, 0.32f);
	const FLinearColor Shirt(0.82f, 0.82f, 0.78f);
	const FLinearColor Trousers(0.10f, 0.11f, 0.13f);
	const FLinearColor Shoes(0.05f, 0.05f, 0.05f);
	const FLinearColor Glass(0.02f, 0.02f, 0.02f);
	const FLinearColor Pack(0.16f, 0.17f, 0.18f);
	const FLinearColor Book(0.55f, 0.16f, 0.12f);

	auto AddPart = [this](UStaticMesh* PartMesh, const FVector& FromFeet, const FVector& Scale, const FLinearColor& Color, bool bHead)
	{
		if (!PartMesh || !BodyRoot)
		{
			return;
		}
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(PartMesh);
		Part->SetupAttachment(BodyRoot);
		Part->SetRelativeLocation(FromFeet);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		if (UMaterialInstanceDynamic* Mid = NightSchoolArt::MakeColor(this, Color))
		{
			Part->SetMaterial(0, Mid);
		}
		Part->RegisterComponent();
		if (bHead)
		{
			HeadParts.Add(Part);
		}
	};

	AddPart(NightSchoolArt::Cube(), FVector(2.f, 0.f, 3.f), FVector(0.30f, 0.22f, 0.06f), Shoes, false);
	AddPart(NightSchoolArt::Cube(), FVector(0.f, 0.f, 46.f), FVector(0.18f, 0.24f, 0.80f), Trousers, false);
	AddPart(NightSchoolArt::Cube(), FVector(0.f, 0.f, 108.f), FVector(0.20f, 0.38f, 0.52f), Jacket, false);
	AddPart(NightSchoolArt::Cube(), FVector(8.f, 0.f, 128.f), FVector(0.04f, 0.16f, 0.10f), Shirt, false);
	AddPart(NightSchoolArt::Cube(), FVector(0.f, -26.f, 108.f), FVector(0.10f, 0.10f, 0.46f), Jacket, false);
	AddPart(NightSchoolArt::Cube(), FVector(0.f, 26.f, 108.f), FVector(0.10f, 0.10f, 0.46f), Jacket, false);
	AddPart(NightSchoolArt::Cube(), FVector(2.f, -26.f, 82.f), FVector(0.08f, 0.08f, 0.08f), Skin, false);
	AddPart(NightSchoolArt::Cube(), FVector(8.f, 22.f, 84.f), FVector(0.08f, 0.08f, 0.08f), Skin, false);
	AddPart(NightSchoolArt::Cube(), FVector(14.f, 24.f, 86.f), FVector(0.14f, 0.10f, 0.02f), Book, false);
	AddPart(NightSchoolArt::Cube(), FVector(-16.f, 0.f, 112.f), FVector(0.12f, 0.28f, 0.36f), Pack, false);
	AddPart(NightSchoolArt::Cube(), FVector(0.f, 0.f, 137.f), FVector(0.10f, 0.10f, 0.10f), Skin, true);
	AddPart(NightSchoolArt::Sphere(), FVector(0.f, 0.f, 152.f), FVector(0.24f), Skin, true);
	AddPart(NightSchoolArt::Sphere(), FVector(-2.f, 0.f, 158.f), FVector(0.25f), Hair, true);
	AddPart(NightSchoolArt::Sphere(), FVector(8.f, 0.f, 150.f), FVector(0.20f), Hair, true);
	AddPart(NightSchoolArt::Cube(), FVector(-7.f, 0.f, 154.f), FVector(0.02f, 0.16f, 0.02f), Glass, true);
}

void ANightSchoolCharacter::UpdateLean(float DeltaSeconds)
{
	if (!Camera)
	{
		return;
	}
	float DesiredLean = 0.f;
	if (!bPreviewing && !bReading && !bEnded)
	{
		if (bLeanLeft && !bLeanRight)
		{
			DesiredLean = -1.f;
		}
		else if (bLeanRight && !bLeanLeft)
		{
			DesiredLean = 1.f;
		}
	}
	LeanAlpha = FMath::FInterpTo(LeanAlpha, DesiredLean, DeltaSeconds, 8.f);

	float Fear01 = 0.f;
	if (const ANightSchoolDirector* Director = ANightSchoolDirector::Find(GetWorld()))
	{
		Fear01 = FMath::Clamp(Director->GetFear() / 100.f, 0.f, 1.f);
	}
	FRotator Control = Controller ? Controller->GetControlRotation() : GetActorRotation();
	if (Controller)
	{
		const float ClampedPitch = FMath::ClampAngle(Control.Pitch, -48.f, 28.f);
		if (!FMath::IsNearlyEqual(FRotator::NormalizeAxis(Control.Pitch), ClampedPitch, 0.05f))
		{
			Control.Pitch = ClampedPitch;
			Controller->SetControlRotation(Control);
		}
	}
	const FRotator YawOnly(0.f, Control.Yaw, 0.f);
	const FVector Forward = YawOnly.Vector();
	const FVector Right = FRotationMatrix(YawOnly).GetUnitAxis(EAxis::Y);
	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const float Arm = FMath::Lerp(152.f, 112.f, Fear01);
	const float Height = bIsCrouched ? 40.f : 60.f;
	// 射线从胶囊内部发出。肩膀外侧贴墙时会穿进墙里，从那里再探就找不到墙。
	const FVector Safe = GetActorLocation() + FVector(0.f, 0.f, Height);
	SmoothedPivotZ = bViewReady ? FMath::FInterpTo(SmoothedPivotZ, Safe.Z, DeltaSeconds, 17.f) : Safe.Z;
	const double VerticalLag = FMath::Clamp(SmoothedPivotZ - Safe.Z, -12.0, 14.0);
	LandingDip = FMath::FInterpTo(LandingDip, 0.f, DeltaSeconds, 13.f);
	const FVector Aim = Safe + Right * (58.f + LeanAlpha * 42.f) + Forward * (FMath::Abs(LeanAlpha) * 14.f);
	auto PullCamera = [this](const FVector& From, const FVector& To)
	{
		if (!GetWorld())
		{
			return To;
		}
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(NightShoulder), false, this);
		if (GetWorld()->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Camera,
			FCollisionShape::MakeSphere(16.f), Params))
		{
			return Hit.bStartPenetrating ? From : Hit.Location - (To - From).GetSafeNormal() * FMath::Min(1.f, Hit.Distance);
		}
		return To;
	};
	FVector Desired = PullCamera(Safe, Aim - Forward * Arm
		+ FVector(0.f, 0.f, 8.f + VerticalLag + LandingDip + FMath::Sin(Time * 2.1f) * Fear01 * 3.2f));
	if (FVector::DistSquared(Desired, Safe) < FMath::Square(42.f))
	{
		Desired = PullCamera(Safe, Safe - Forward * 28.f + Right * 34.f);
	}
	// Smooth the shoulder offset, leaving the camera anchored to the player's position and yaw.
	const FVector DesiredOffset = YawOnly.UnrotateVector(Desired - Safe);
	const FVector Offset = bViewReady ? FMath::VInterpTo(SmoothedViewOffset, DesiredOffset, DeltaSeconds, 13.f) : DesiredOffset;
	const FVector CameraLocation = PullCamera(Safe, Safe + YawOnly.RotateVector(Offset));
	SmoothedViewOffset = YawOnly.UnrotateVector(CameraLocation - Safe);
	bViewReady = true;
	Camera->SetWorldLocation(CameraLocation);
	const float SpeedFraction = FMath::Clamp((GetVelocity().Size2D() - WalkSpeed) / (SprintSpeed - WalkSpeed), 0.0, 1.0);
	const float FieldOfView = BaseFieldOfView + 3.5f * SpeedFraction * SprintAmount;
	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, FieldOfView, DeltaSeconds, 9.f));
	FRotator View = Control;
	View.Roll = LeanAlpha * -8.f + FMath::Sin(Time * 1.4f) * Fear01 * 1.6f;
	Camera->SetWorldRotation(View);

	const bool bShowHead = FVector::DistSquared(CameraLocation, Safe) > FMath::Square(46.f);
	UpdateBodyPose(bShowHead);
	if (StudentBody)
	{
		StudentBody->SetVisibility(bShowHead);
		StudentBody->SetRelativeScale3D(FVector(1.f, 1.f, bIsCrouched ? 0.73f : 1.f));
	}
	for (UStaticMeshComponent* Part : HeadParts)
	{
		if (Part)
		{
			Part->SetVisibility(bShowHead);
		}
	}
	if (BodyRoot)
	{
		float Bob = 0.f;
		if (GetVelocity().SizeSquared() > 80.f)
		{
			Bob = FMath::Sin(Time * (bIsCrouched ? 6.f : 9.5f)) * (bIsCrouched ? 0.7f : 1.7f);
		}
		const float Half = GetCapsuleComponent() ? GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() : 88.f;
		BodyRoot->SetRelativeLocation(FVector(0.f, 0.f, -Half + Bob));
	}
	if (Flashlight)
	{
		const FVector Chest = GetActorLocation() + Forward * 34.f + Right * 14.f + FVector(0.f, 0.f, bIsCrouched ? 28.f : 46.f);
		Flashlight->SetWorldLocation(Chest);
		Flashlight->SetWorldRotation(View);
	}
}

void ANightSchoolCharacter::UpdateBodyPose(bool bCameraClear)
{
	USkeletalMeshComponent* Body = GetMesh();
	if (!Body->GetSkeletalMeshAsset())
	{
		return;
	}
	Body->SetVisibility(bCameraClear);
	Body->SetRelativeLocation(FVector(0.f, 0.f, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	const float Speed = GetVelocity().Size2D();
	const bool bMovingOnFloor = Speed > 12.f && GetCharacterMovement()->IsMovingOnGround();
	UAnimationAsset* Desired = BodyIdle;
	float Rate = 1.f;
	if (bIsCrouched)
	{
		Desired = bMovingOnFloor ? BodyCrouchWalk.Get() : BodyCrouchIdle.Get();
		if (bMovingOnFloor)
		{
			Rate = FMath::Clamp(Speed / 112.f, 0.60f, 1.45f);
		}
	}
	else if (bMovingOnFloor)
	{
		const bool bRunning = Speed > WalkSpeed + (CurrentBodyAnimation == BodyRun.Get() ? 18.f : 42.f);
		Desired = bRunning ? BodyRun.Get() : BodyWalk.Get();
		Rate = FMath::Clamp(Speed / (bRunning ? 365.f : 180.f), 0.55f, 1.65f);
	}
	if (Desired && Desired != CurrentBodyAnimation)
	{
		Body->PlayAnimation(Desired, true);
		CurrentBodyAnimation = Desired;
	}
	Body->SetPlayRate(Rate);
}

void ANightSchoolCharacter::LeanLeftStarted()
{
	bLeanLeft = !bPreviewing && !bReading && !bEnded;
}

void ANightSchoolCharacter::LeanLeftStopped()
{
	bLeanLeft = false;
}

void ANightSchoolCharacter::LeanRightStarted()
{
	bLeanRight = !bPreviewing && !bReading && !bEnded;
}

void ANightSchoolCharacter::LeanRightStopped()
{
	bLeanRight = false;
}

void ANightSchoolCharacter::SetEnded(bool bInEnded)
{
	bEnded = bInEnded;
	SetReading(false);
	ResetMovementInput();
	if (bEnded)
	{
		GetCharacterMovement()->DisableMovement();
		SetDocumentInput(true);
	}
}

void ANightSchoolCharacter::RefillBattery(float Amount)
{
	Battery = FMath::Clamp(Battery + Amount, 0.f, 100.f);
}

void ANightSchoolCharacter::EnsureInputAssets()
{
	if (bInputReady)
	{
		return;
	}
	bInputReady = true;

	MoveAction = NewObject<UInputAction>(this);
	MoveAction->ValueType = EInputActionValueType::Axis2D;
	MoveAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
	LookAction = NewObject<UInputAction>(this);
	LookAction->ValueType = EInputActionValueType::Axis2D;
	StickLookAction = NewObject<UInputAction>(this);
	StickLookAction->ValueType = EInputActionValueType::Axis2D;
	SprintAction = NewObject<UInputAction>(this);
	GamepadSprintAction = NewObject<UInputAction>(this);
	CrouchAction = NewObject<UInputAction>(this);
	InteractAction = NewObject<UInputAction>(this);
	FlashlightAction = NewObject<UInputAction>(this);
	CloseAction = NewObject<UInputAction>(this);
	CloseAction->bTriggerWhenPaused = true;
	JournalAction = NewObject<UInputAction>(this);
	BackpackAction = NewObject<UInputAction>(this);
	HudCursorAction = NewObject<UInputAction>(this);
	ShowArchiveHintAction = NewObject<UInputAction>(this);
	DeclineArchiveHintAction = NewObject<UInputAction>(this);
	LoadCheckpointAction = NewObject<UInputAction>(this);
	RestartAction = NewObject<UInputAction>(this);
	JumpAction = NewObject<UInputAction>(this);
	GamepadJumpAction = NewObject<UInputAction>(this);
	LeanLeftAction = NewObject<UInputAction>(this);
	LeanRightAction = NewObject<UInputAction>(this);

	MappingContext = NewObject<UInputMappingContext>(this);
	MapAxisKey(MappingContext, MoveAction, EKeys::W, false, true, this);
	MapAxisKey(MappingContext, MoveAction, EKeys::S, true, true, this);
	MapAxisKey(MappingContext, MoveAction, EKeys::D, false, false, this);
	MapAxisKey(MappingContext, MoveAction, EKeys::A, true, false, this);
	FEnhancedActionKeyMapping& MoveStick = MappingContext->MapKey(MoveAction, EKeys::Gamepad_Left2D);
	UInputModifierDeadZone* DeadZone = NewObject<UInputModifierDeadZone>(this);
	DeadZone->Type = EDeadZoneType::Radial;
	DeadZone->LowerThreshold = .18f;
	DeadZone->UpperThreshold = 1.f;
	MoveStick.Modifiers.Add(DeadZone);

	FEnhancedActionKeyMapping& Mouse = MappingContext->MapKey(LookAction, EKeys::Mouse2D);
	UInputModifierScalar* Scale = NewObject<UInputModifierScalar>(this);
	Scale->Scalar = FVector(0.065f, 0.065f, 0.f);
	UInputModifierNegate* NegateY = NewObject<UInputModifierNegate>(this);
	NegateY->bX = false;
	NegateY->bY = true;
	NegateY->bZ = false;
	Mouse.Modifiers.Add(Scale);
	Mouse.Modifiers.Add(NegateY);

	FEnhancedActionKeyMapping& Stick = MappingContext->MapKey(StickLookAction, EKeys::Gamepad_Right2D);
	UInputModifierDeadZone* LookDeadZone = NewObject<UInputModifierDeadZone>(this);
	LookDeadZone->Type = EDeadZoneType::Radial;
	LookDeadZone->LowerThreshold = .16f;
	LookDeadZone->UpperThreshold = .98f;
	Stick.Modifiers.Add(LookDeadZone);

	MappingContext->MapKey(SprintAction, EKeys::LeftShift);
	MappingContext->MapKey(SprintAction, EKeys::RightShift);
	MappingContext->MapKey(GamepadSprintAction, EKeys::Gamepad_LeftThumbstick);
	MappingContext->MapKey(CrouchAction, EKeys::LeftControl);
	MappingContext->MapKey(CrouchAction, EKeys::RightControl);
	MappingContext->MapKey(CrouchAction, EKeys::Gamepad_RightShoulder);
	MappingContext->MapKey(InteractAction, EKeys::G);
	MappingContext->MapKey(InteractAction, EKeys::Gamepad_FaceButton_Left);
	MappingContext->MapKey(FlashlightAction, EKeys::F);
	MappingContext->MapKey(FlashlightAction, EKeys::Gamepad_FaceButton_Top);
	MappingContext->MapKey(CloseAction, EKeys::Tab);
	MappingContext->MapKey(CloseAction, EKeys::Escape);
	MappingContext->MapKey(CloseAction, EKeys::Gamepad_FaceButton_Right);
	MappingContext->MapKey(JournalAction, EKeys::J);
	MappingContext->MapKey(JournalAction, EKeys::Gamepad_Special_Left);
	MappingContext->MapKey(BackpackAction, EKeys::I);
	MappingContext->MapKey(BackpackAction, EKeys::Gamepad_RightThumbstick);
	MappingContext->MapKey(HudCursorAction, EKeys::LeftAlt);
	MappingContext->MapKey(ShowArchiveHintAction, EKeys::H);
	MappingContext->MapKey(ShowArchiveHintAction, EKeys::Gamepad_DPad_Up);
	MappingContext->MapKey(DeclineArchiveHintAction, EKeys::N);
	MappingContext->MapKey(DeclineArchiveHintAction, EKeys::Gamepad_DPad_Down);
	MappingContext->MapKey(LoadCheckpointAction, EKeys::L);
	MappingContext->MapKey(LoadCheckpointAction, EKeys::Gamepad_Special_Right);
	MappingContext->MapKey(LeanLeftAction, EKeys::Q);
	MappingContext->MapKey(LeanLeftAction, EKeys::Gamepad_LeftTrigger);
	MappingContext->MapKey(LeanRightAction, EKeys::E);
	MappingContext->MapKey(LeanRightAction, EKeys::Gamepad_RightTrigger);
	MappingContext->MapKey(RestartAction, EKeys::R);
	MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	MappingContext->MapKey(GamepadJumpAction, EKeys::Gamepad_FaceButton_Bottom);
}

void ANightSchoolCharacter::AddMappingContext()
{
	if (bMappingAdded || !MappingContext)
	{
		return;
	}
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController || !PlayerController->GetLocalPlayer())
	{
		return;
	}
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
	{
		Subsystem->ClearAllMappings();
		Subsystem->AddMappingContext(MappingContext, 0);
		bMappingAdded = true;
	}
}

void ANightSchoolCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureInputAssets();
	AddMappingContext();

	if (UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		Enhanced->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANightSchoolCharacter::Move);
		Enhanced->BindAction(MoveAction, ETriggerEvent::Completed, this, &ANightSchoolCharacter::MoveStopped);
		Enhanced->BindAction(MoveAction, ETriggerEvent::Canceled, this, &ANightSchoolCharacter::MoveStopped);
		Enhanced->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANightSchoolCharacter::Look);
		Enhanced->BindAction(StickLookAction, ETriggerEvent::Triggered, this, &ANightSchoolCharacter::LookWithStick);
		Enhanced->BindAction(SprintAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::SprintStarted);
		Enhanced->BindAction(SprintAction, ETriggerEvent::Completed, this, &ANightSchoolCharacter::SprintStopped);
		Enhanced->BindAction(SprintAction, ETriggerEvent::Canceled, this, &ANightSchoolCharacter::SprintStopped);
		Enhanced->BindAction(GamepadSprintAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::ToggleGamepadSprint);
		Enhanced->BindAction(CrouchAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::CrouchStarted);
		Enhanced->BindAction(CrouchAction, ETriggerEvent::Completed, this, &ANightSchoolCharacter::CrouchStopped);
		Enhanced->BindAction(CrouchAction, ETriggerEvent::Canceled, this, &ANightSchoolCharacter::CrouchStopped);
		Enhanced->BindAction(InteractAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::Interact);
		Enhanced->BindAction(FlashlightAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::ToggleFlashlight);
		Enhanced->BindAction(CloseAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::CloseReading);
		Enhanced->BindAction(JournalAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::OpenJournal);
		Enhanced->BindAction(BackpackAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::OpenBackpack);
		Enhanced->BindAction(HudCursorAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::ToggleHudCursor);
		Enhanced->BindAction(ShowArchiveHintAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::AnswerArchiveHint, true);
		Enhanced->BindAction(DeclineArchiveHintAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::AnswerArchiveHint, false);
		Enhanced->BindAction(LoadCheckpointAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::LoadCheckpoint);
		Enhanced->BindAction(RestartAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::RequestRestart);
		Enhanced->BindAction(JumpAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::TryJump);
		Enhanced->BindAction(JumpAction, ETriggerEvent::Completed, this, &ANightSchoolCharacter::JumpReleased);
		Enhanced->BindAction(JumpAction, ETriggerEvent::Canceled, this, &ANightSchoolCharacter::JumpReleased);
		Enhanced->BindAction(GamepadJumpAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::GamepadJumpOrRestart);
		Enhanced->BindAction(GamepadJumpAction, ETriggerEvent::Completed, this, &ANightSchoolCharacter::JumpReleased);
		Enhanced->BindAction(GamepadJumpAction, ETriggerEvent::Canceled, this, &ANightSchoolCharacter::JumpReleased);
		Enhanced->BindAction(LeanLeftAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::LeanLeftStarted);
		Enhanced->BindAction(LeanLeftAction, ETriggerEvent::Completed, this, &ANightSchoolCharacter::LeanLeftStopped);
		Enhanced->BindAction(LeanLeftAction, ETriggerEvent::Canceled, this, &ANightSchoolCharacter::LeanLeftStopped);
		Enhanced->BindAction(LeanRightAction, ETriggerEvent::Started, this, &ANightSchoolCharacter::LeanRightStarted);
		Enhanced->BindAction(LeanRightAction, ETriggerEvent::Completed, this, &ANightSchoolCharacter::LeanRightStopped);
		Enhanced->BindAction(LeanRightAction, ETriggerEvent::Canceled, this, &ANightSchoolCharacter::LeanRightStopped);
	}
	else
	{
		UE_LOG(LogStudent, Error, TEXT("里屋：没有 Enhanced Input，移动不会生效。"));
	}
	AttachHud();
}

void ANightSchoolCharacter::Move(const FInputActionValue& Value)
{
	if (IsMovementInputBlocked() || !Controller)
	{
		return;
	}
	MoveAxis = Value.Get<FVector2D>().GetClampedToMaxSize(1.f);
	AddMovementInput(GetActorForwardVector(), MoveAxis.Y);
	AddMovementInput(GetActorRightVector(), MoveAxis.X);
}

void ANightSchoolCharacter::MoveStopped()
{
	MoveAxis = FVector2D::ZeroVector;
}

void ANightSchoolCharacter::Look(const FInputActionValue& Value)
{
	if (!Controller || IsMovementInputBlocked() || bHudCursor)
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
	FRotator Rot = Controller->GetControlRotation();
	Rot.Pitch = FMath::ClampAngle(Rot.Pitch, -48.f, 28.f);
	Controller->SetControlRotation(Rot);
}

void ANightSchoolCharacter::LookWithStick(const FInputActionValue& Value)
{
	if (!Controller || IsMovementInputBlocked() || bHudCursor)
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>().GetClampedToMaxSize(1.f);
	const float Magnitude = Axis.Size();
	if (Magnitude <= UE_SMALL_NUMBER)
	{
		return;
	}
	SetGamepadInputActive(true);
	const FVector2D Rate = Axis * FMath::Pow(Magnitude, .60f);
	const float Delta = GetWorld()->GetDeltaSeconds();
	FRotator Rotation = Controller->GetControlRotation();
	Rotation.Yaw += 155.f * Delta * Rate.X;
	// FSceneViewport flips the incoming right stick Y before passing it to Enhanced Input.
	Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch) - 105.f * Delta * Rate.Y, -48.f, 28.f);
	Controller->SetControlRotation(Rotation);
}

void ANightSchoolCharacter::SprintStarted()
{
	bSprintHeld = !IsMovementInputBlocked();
}

void ANightSchoolCharacter::SprintStopped()
{
	bSprintHeld = false;
}

void ANightSchoolCharacter::ToggleGamepadSprint()
{
	SetGamepadInputActive(true);
	bGamepadSprint = !bGamepadSprint && !IsMovementInputBlocked() && !bIsCrouched && !bExhausted;
}

void ANightSchoolCharacter::CrouchStarted()
{
	if (!bReading && !bPreviewing && !bEnded)
	{
		Crouch();
	}
}

void ANightSchoolCharacter::CrouchStopped()
{
	UnCrouch();
}

void ANightSchoolCharacter::Interact()
{
	if (bReading || bPreviewing || bEnded)
	{
		return;
	}
	if (Interaction)
	{
		Interaction->TryInteract();
	}
}

void ANightSchoolCharacter::ToggleFlashlight()
{
	if (bEnded || Battery <= 1.f)
	{
		bFlashlightOn = false;
		return;
	}
	bFlashlightOn = !bFlashlightOn;
}

void ANightSchoolCharacter::CloseReading()
{
	if (bSaveMenuOpen)
	{
		SetSaveMenuOpen(false);
		return;
	}
	if (bBackpackOpen)
	{
		SetBackpackOpen(false);
		return;
	}
	if (bJournalOpen)
	{
		SetJournalOpen(false);
		return;
	}
	if (bEnded)
	{
		return;
	}
	if (ANightSchoolDirector* Director = ANightSchoolDirector::Find(GetWorld()))
	{
		if (Director->IsPreviewing())
		{
			Director->SkipPreview();
			return;
		}
		Director->CloseNote();
	}
	bReading = false;
}

void ANightSchoolCharacter::OpenJournal()
{
	SetJournalOpen(true);
}

void ANightSchoolCharacter::SetJournalOpen(bool bOpen)
{
	SetPanelOpen(bJournalOpen, bOpen);
}

void ANightSchoolCharacter::OpenBackpack()
{
	SetBackpackOpen(true);
}

void ANightSchoolCharacter::SetBackpackOpen(bool bOpen)
{
	SetPanelOpen(bBackpackOpen, bOpen);
}

void ANightSchoolCharacter::ToggleHudCursor()
{
	if (!bReading && !bPreviewing && !bEnded && !bJournalOpen && !bBackpackOpen)
	{
		bHudCursor = !bHudCursor;
		bGamepadHints = false;
		SetDocumentInput(bHudCursor);
	}
}

void ANightSchoolCharacter::AnswerArchiveHint(bool bShowHint)
{
	if (ANightSchoolDirector* Director = ANightSchoolDirector::Find(GetWorld()))
	{
		Director->AnswerArchiveHint(bShowHint);
	}
}

void ANightSchoolCharacter::LoadCheckpoint()
{
	SetSaveMenuOpen(!bSaveMenuOpen);
}

void ANightSchoolCharacter::SetSaveMenuOpen(bool bOpen)
{
	SetPanelOpen(bSaveMenuOpen, bOpen);
}

void ANightSchoolCharacter::SetPanelOpen(bool& Panel, bool bOpen)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || !HudWidget || Panel == bOpen)
	{
		return;
	}
	if (bOpen)
	{
		const ANightSchoolDirector* Director = ANightSchoolDirector::Find(GetWorld());
		if (!Director || bEnded || bReading || bPreviewing || bJournalOpen || bBackpackOpen || bSaveMenuOpen
			|| Director->IsNoteOpen() || Director->IsPreviewing()
			|| UGameplayStatics::IsGamePaused(this) || !UGameplayStatics::SetGamePaused(this, true))
		{
			return;
		}
		Panel = true;
		ResetMovementInput();
		bLeanLeft = false;
		bLeanRight = false;
		GetCharacterMovement()->StopMovementImmediately();

	}
	else
	{
		Panel = false;
		UGameplayStatics::SetGamePaused(this, false);
	}
	bHudCursor = false;
	SetDocumentInput(bOpen);
}

void ANightSchoolCharacter::SetDocumentInput(bool bOpen)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || !HudWidget)
	{
		return;
	}
	PC->bShowMouseCursor = bOpen && !bGamepadHints;
	if (bOpen)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mode.SetWidgetToFocus(HudWidget);
		PC->SetInputMode(Mode);
	}
	else
	{
		FInputModeGameOnly Mode;
		PC->SetInputMode(Mode);
	}
}

void ANightSchoolCharacter::SetGamepadInputActive(bool bActive)
{
	if (bGamepadHints == bActive)
	{
		return;
	}
	bGamepadHints = bActive;
	if (!bActive)
	{
		bGamepadSprint = false;
	}
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->bShowMouseCursor = !bActive && (bReading || bJournalOpen || bBackpackOpen || bSaveMenuOpen || bEnded || bHudCursor);
	}
}

void ANightSchoolCharacter::GamepadJumpOrRestart()
{
	SetGamepadInputActive(true);
	if (bEnded)
	{
		RequestRestart();
	}
	else
	{
		TryJump();
	}
}

void ANightSchoolCharacter::TryJump()
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (IsMovementInputBlocked() || bIsCrouched || Movement->bWantsToCrouch)
	{
		return;
	}
	bJumpHeld = true;
	if (Movement->IsMovingOnGround())
	{
		JumpBufferRemaining = 0.f;
		Jump();
	}
	else if (Movement->IsFalling())
	{
		JumpBufferRemaining = JumpBufferDuration;
	}
}

void ANightSchoolCharacter::JumpReleased()
{
	bJumpHeld = false;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (bCanShortenJump && Movement->IsFalling())
	{
		Movement->Velocity.Z = FMath::Min(Movement->Velocity.Z, static_cast<double>(ShortJumpSpeed));
		bCanShortenJump = false;
	}
}

void ANightSchoolCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	bCanShortenJump = true;
	if (!bJumpHeld)
	{
		JumpReleased();
	}
}

void ANightSchoolCharacter::Landed(const FHitResult& Hit)
{
	const float ImpactSpeed = -GetVelocity().Z;
	Super::Landed(Hit);
	bCanShortenJump = false;
	LandingDip = -FMath::GetMappedRangeValueClamped(FVector2f(175.f, 600.f), FVector2f(0.f, 5.f), ImpactSpeed);
}

void ANightSchoolCharacter::RequestRestart()
{
	if (!bEnded || !GetWorld())
	{
		return;
	}
	DetachHud();
	const FString MapName = UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName());
	UGameplayStatics::OpenLevel(this, FName(*MapName));
}

void ANightSchoolCharacter::AttachHud()
{
	if (bHudAttached || !IsLocallyControlled())
	{
		return;
	}
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	HudWidget = MakeNightSchoolHud(this);
	GEngine->GameViewport->AddViewportWidgetContent(HudWidget.ToSharedRef(), 12);
	if (FSlateApplication::IsInitialized())
	{
		InputDeviceTracker = MakeShared<FNightSchoolInputDeviceTracker>(this, HudWidget);
		FSlateApplication::Get().RegisterInputPreProcessor(InputDeviceTracker);
	}
	bHudAttached = true;
	FInputModeGameOnly Mode;
	PlayerController->SetInputMode(Mode);
	PlayerController->bShowMouseCursor = false;
}

void ANightSchoolCharacter::DetachHud()
{
	if (InputDeviceTracker && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(InputDeviceTracker);
	}
	InputDeviceTracker.Reset();
	if (HudWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
	}
	HudWidget.Reset();
	bHudAttached = false;
}

