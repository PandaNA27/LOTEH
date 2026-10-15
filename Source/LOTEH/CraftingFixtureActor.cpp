// Fill out your copyright notice in the Description page of Project Settings.


#include "CraftingFixtureActor.h"
#include "Components/StaticMeshComponent.h"
#include "CraftingComponent.h"

ACraftingFixtureActor::ACraftingFixtureActor()
{
	PrimaryActorTick.bCanEverTick = false;
	FixtureMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FixtureMesh"));
	SetRootComponent(FixtureMesh);

	CameraFocusPoint = CreateDefaultSubobject<USceneComponent>(TEXT("CameraFocusPoint"));
	CameraFocusPoint->SetupAttachment(FixtureMesh);
}

void ACraftingFixtureActor::BeginPlay()
{
	Super::BeginPlay();
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (AActor* Player = PC->GetPawn())
		{
			Crafting = Player->FindComponentByClass<UCraftingComponent>();
		}
	}
}

void ACraftingFixtureActor::StartInteraction_Implementation()
{
	if (Crafting && Crafting->GetCurrentStage() == AssociatedStage)
	{
		OnDragStarted();

		if (bInteractionEngaged)
		{
			Crafting->NotifyInteractionStarted();
		}
	}
}

void ACraftingFixtureActor::StopInteraction_Implementation()
{
	if (Crafting && Crafting->GetCurrentStage() == AssociatedStage)
	{
		Crafting->NotifyInteractionStopped();
		OnDragStopped();
	}
}

void ACraftingFixtureActor::UpdateInteraction_Implementation(FVector2D DragDelta)
{
	if (!Crafting || Crafting->GetCurrentStage() != AssociatedStage) 
		return;

	if (bInteractionEngaged)
	{
		Crafting->NotifyInteractionUpdated(DragDelta);
	}

	OnDragUpdated(DragDelta);
}

void ACraftingFixtureActor::Interact_Implementation()
{
	AActor* Root = InteractionRoot ? InteractionRoot : GetAttachParentActor();
	if (Root && Root->Implements<UInteractableInterface>())
	{
		IInteractableInterface::Execute_Interact(Root);
	}
}