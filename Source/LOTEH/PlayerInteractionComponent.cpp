// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerInteractionComponent.h"
#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "InteractableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"

UPlayerInteractionComponent::UPlayerInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}


void UPlayerInteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	//Find camera from owner
	if (AActor* Owner = GetOwner())
	{
		PlayerCamera = Owner->FindComponentByClass<UCameraComponent>();
	}
	
}

void UPlayerInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// While inside a crafting session, nothing world-space needs to be hovered — 
	// Input is routed directly to UCraftingComponent by APlayerCharacter instead. See SetInteractionPaused.
	if (bInteractionPaused)
	{
		return;
	}
	
	PerformLineTrace();
}

void UPlayerInteractionComponent::SetInteractionPaused(bool bPaused)
{
	if (bInteractionPaused == bPaused)
		return;

	bInteractionPaused = bPaused;

	if (bInteractionPaused && CurrentInteractActor)
	{
		// Clear any stale hover target/highlight so nothing stays "highlighted" while paused.
		CurrentInteractActor = nullptr;
		OnHoverTargetChanged.Broadcast(nullptr);
	}
}

bool UPlayerInteractionComponent::GetActiveCameraView(FVector& OutLocation, FRotator& OutRotation) const
{
	APlayerController* PC = GetOwner() ? Cast<APlayerController>(GetOwner()->GetInstigatorController()) : nullptr;
	if (!PC || !PC->PlayerCameraManager)
	{
		return false;
	}

	// PlayerCameraManager always reflects whatever is actually being rendered right now, regardless of which actor is the current ViewTarget (player camera, a crafting-focus camera, etc). 
	// Using this instead of a cached UCameraComponent* keeps trace/deprojection correct across camera transitions.
	OutLocation = PC->PlayerCameraManager->GetCameraLocation();
	OutRotation = PC->PlayerCameraManager->GetCameraRotation();
	return true;
}

void UPlayerInteractionComponent::Interact()
{
	UE_LOG(LogTemp, Warning, TEXT("Interact() called, CurrentInteractActor=%s"), 
		CurrentInteractActor ? *CurrentInteractActor->GetName() : TEXT("NULL"));

	if (!CurrentInteractActor)
		return;
	if (CurrentInteractActor->Implements<UInteractableInterface>())
	{
		IInteractableInterface::Execute_Interact(CurrentInteractActor);
	}
}
void UPlayerInteractionComponent::LeftMousePressed()
{
	if (!CurrentInteractActor)
		return;
	if (CurrentInteractActor->Implements<UInteractableInterface>())
	{
		IInteractableInterface::Execute_StartInteraction(CurrentInteractActor);
	}
}
void UPlayerInteractionComponent::LeftMouseReleased()
{
	if (!CurrentInteractActor)
		return;
	if (CurrentInteractActor->Implements<UInteractableInterface>())
	{
		IInteractableInterface::Execute_StopInteraction(CurrentInteractActor);
	}
}

void UPlayerInteractionComponent::MouseMove(FVector2D Delta)
{
	if (!CurrentInteractActor) return;
	if (CurrentInteractActor->Implements<UInteractableInterface>())
	{
		IInteractableInterface::Execute_UpdateInteraction(CurrentInteractActor, Delta);
	}
}

void UPlayerInteractionComponent::PerformLineTrace()
{
	FVector start;
	FRotator rotation;

	if (!GetActiveCameraView(start, rotation))
		return;

	AActor* PreviousInteractActor = CurrentInteractActor;

	FVector end = start + rotation.Vector() * interactionDistance;

	FHitResult hit;
	FCollisionQueryParams params;
	params.AddIgnoredActor(GetOwner());
	bool hitObject = GetWorld()->LineTraceSingleByChannel(hit, start, end, ECC_Visibility, params);

	//Reset first
	CurrentInteractActor = nullptr;

	if (hitObject)
	{
		AActor* HitActor = hit.GetActor();

		if (HitActor)
		{
			/*if (HitActor->Implements<UInteractableInterface>())
			{
				CurrentInteractActor = HitActor;
			}*/
			AActor* Candidate = HitActor;
			while (Candidate && !Candidate->Implements<UInteractableInterface>())
			{
				Candidate = Candidate->GetAttachParentActor();
			}
			CurrentInteractActor = Candidate;
		}
	}

	if (CurrentInteractActor != PreviousInteractActor)
	{
		OnHoverTargetChanged.Broadcast(CurrentInteractActor);
	}

	//DrawDebugLine(GetWorld(), start, end, hitObject ? FColor::Green : FColor::Red, false, 0.0f, 0, 1.0f);
	if (hitObject)
	{
		DrawDebugSphere(GetWorld(), hit.ImpactPoint, 2.f, 8, FColor::Yellow, false, 0.f);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(1, 0.f, FColor::Cyan,
				FString::Printf(TEXT("Hit: %s | Comp: %s | Dist: %.1f"),
					*GetNameSafe(hit.GetActor()), *GetNameSafe(hit.GetComponent()), hit.Distance));
		}
	}
	else if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(1, 0.f, FColor::Red, TEXT("No hit"));
	}
}
