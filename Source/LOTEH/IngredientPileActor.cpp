// Fill out your copyright notice in the Description page of Project Settings.


#include "IngredientPileActor.h"
#include "Components/StaticMeshComponent.h"
#include "CraftingComponent.h"

AIngredientPileActor::AIngredientPileActor()
{
	PrimaryActorTick.bCanEverTick = false;
	PileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PileMesh"));
	PileMesh->SetupAttachment(RootComponent);
}

void AIngredientPileActor::SetupIngredient(FName NewIngredientID, UStaticMesh* NewMesh, int32 NewQuantity)
{
	IngredientID = NewIngredientID;
	Quantity = NewQuantity;
	if (PileMesh && NewMesh)
	{
		PileMesh->SetStaticMesh(NewMesh);
	}
}

void AIngredientPileActor::StartInteraction_Implementation()
{
	OnDragStarted();
}

void AIngredientPileActor::StopInteraction_Implementation()
{
	OnDragStopped();
}

void AIngredientPileActor::UpdateInteraction_Implementation(FVector2D DragDelta)
{
	OnDragUpdated(DragDelta);
}