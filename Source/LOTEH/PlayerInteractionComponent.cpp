// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerInteractionComponent.h"
#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Actor.h"
#include "InteractableInterface.h"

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

	PerformLineTrace();
}

void UPlayerInteractionComponent::Interact()
{
	if (!CurrentInteractActor)
		return;

	if (CurrentInteractActor->Implements<UInteractableInterface>())
	{

		IInteractableInterface* Interface =	Cast<IInteractableInterface>(CurrentInteractActor);

		if (Interface)
		{
			Interface->Interact();
		}
	}
}

void UPlayerInteractionComponent::LeftMousePressed()
{
	if (!CurrentInteractActor)
		return;

	if (CurrentInteractActor->Implements<UInteractableInterface>())
	{
		IInteractableInterface* Interface =	Cast<IInteractableInterface>(CurrentInteractActor);

		if (Interface)
		{
			Interface->StartInteraction();
		}
	}
}

void UPlayerInteractionComponent::LeftMouseReleased()
{
	if (!CurrentInteractActor)
		return;

	IInteractableInterface* Interface = Cast<IInteractableInterface>(CurrentInteractActor);

	if (Interface)
	{
		Interface->StopInteraction();
	}
}

void UPlayerInteractionComponent::MouseMove(float Delta)
{
	if (!CurrentInteractActor)
		return;

	IInteractableInterface* Interface =	Cast<IInteractableInterface>(CurrentInteractActor);

	if (Interface)
	{
		Interface->UpdateInteraction(Delta);
	}
}

void UPlayerInteractionComponent::PerformLineTrace()
{
	if (!PlayerCamera)
		return;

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
			if (HitActor->Implements<UInteractableInterface>())
			{
				CurrentInteractActor = HitActor;

				// Later:
				// Show "Press E"
			}
		}
	}

	DrawDebugLine(GetWorld(), start, end, hitObject ? FColor::Green : FColor::Red, false, 0.0f, 0, 1.0f);

}

