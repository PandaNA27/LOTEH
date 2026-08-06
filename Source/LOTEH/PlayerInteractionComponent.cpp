// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerInteractionComponent.h"
#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Actor.h"
#include "InteractableInterface.h"
#include "Kismet/GameplayStatics.h"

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

	if (bUseScreenSpace)
		PerformScreenSpaceTrace();
	else
		PerformLineTrace();
}

void UPlayerInteractionComponent::SetUseScreenSpaceDetection(bool bUseScreenSpace_In)
{
	bUseScreenSpace = bUseScreenSpace_In;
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
	if (!PlayerCamera)
		return;

	AActor* PreviousInteractActor = CurrentInteractActor;

	FVector start = PlayerCamera->GetComponentLocation();
	FVector end = start + PlayerCamera->GetForwardVector() * interactionDistance;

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
			//UE_LOG(LogTemp, Warning, TEXT("Hit Actor: %s, Implements Interface: %d"),*HitActor->GetName(), HitActor->Implements<UInteractableInterface>());

			if (HitActor->Implements<UInteractableInterface>())
			{
				CurrentInteractActor = HitActor;

				// Later:
				// Show "Press E"
			}
		}
	}

	if (CurrentInteractActor != PreviousInteractActor)
	{
		OnHoverTargetChanged.Broadcast(CurrentInteractActor);
	}

	//DrawDebugLine(GetWorld(), start, end, hitObject ? FColor::Green : FColor::Red, false, 0.0f, 0, 1.0f);

}

void UPlayerInteractionComponent::PerformScreenSpaceTrace()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner()->GetInstigatorController());
	if (!PC) return;

	FVector WorldLocation, WorldDirection;
	if (!PC->DeprojectMousePositionToWorld(WorldLocation, WorldDirection))
		return;

	FVector end = WorldLocation + WorldDirection * 5000.f;

	FHitResult hit;
	FCollisionQueryParams params;
	params.AddIgnoredActor(GetOwner());
	bool hitObject = GetWorld()->LineTraceSingleByChannel(hit, WorldLocation, end, ECC_Visibility, params);

	CurrentInteractActor = nullptr;

	if (hitObject)
	{
		AActor* HitActor = hit.GetActor();
		if (HitActor && HitActor->Implements<UInteractableInterface>())
		{
			CurrentInteractActor = HitActor;
		}
	}
}

