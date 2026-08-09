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
		Crafting->NotifyInteractionStarted();
	}
}

void ACraftingFixtureActor::StopInteraction_Implementation()
{
	if (Crafting && Crafting->GetCurrentStage() == AssociatedStage)
	{
		Crafting->NotifyInteractionStopped();
	}
}

void ACraftingFixtureActor::UpdateInteraction_Implementation(FVector2D DragDelta)
{
	if (!Crafting || Crafting->GetCurrentStage() != AssociatedStage) 
		return;

	Crafting->NotifyInteractionUpdated(DragDelta);
	OnDragUpdated(DragDelta);
}

