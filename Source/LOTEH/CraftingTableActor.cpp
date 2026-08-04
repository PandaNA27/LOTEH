// Fill out your copyright notice in the Description page of Project Settings.


#include "CraftingTableActor.h"
#include "Components/StaticMeshComponent.h"
#include "CraftingComponent.h"
#include "IngredientSelectionComponent.h"

ACraftingTableActor::ACraftingTableActor()
{
	PrimaryActorTick.bCanEverTick = false;
	TableMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TableMesh"));
	SetRootComponent(TableMesh);
}

void ACraftingTableActor::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (AActor* Player = PC->GetPawn())
		{
			Crafting = Player->FindComponentByClass<UCraftingComponent>();
			Selection = Player->FindComponentByClass<UIngredientSelectionComponent>();
		}
	}

	if (Crafting)
	{
		Crafting->OnTablePhaseCompleted.AddDynamic(this, &ACraftingTableActor::HandleTablePhaseCompleted);
	}
}

void ACraftingTableActor::Interact_Implementation()
{
	UE_LOG(LogTemp, Warning, TEXT("[Table] Interact called. Crafting=%d bSessionActive=%d Stage=%d"), Crafting != nullptr, bSessionActive, Crafting ? (int32)Crafting->GetCurrentStage() : -1);
		if (!Crafting || bSessionActive)
			return;

	if (Crafting->GetCurrentStage() != ECraftingStage::None)
		return;

	TArray<FName> Ingredients = Selection ? Selection->GetConfirmedIngredients() : TArray<FName>();
	/*if (Ingredients.Num() == 0)
		return;*/

	Crafting->StartCrafting(Ingredients);
	bSessionActive = true;

	UE_LOG(LogTemp, Warning, TEXT("[Table] StartCrafting called, broadcasting OnTableSessionStarted"));
	OnTableSessionStarted.Broadcast();
}

void ACraftingTableActor::HandleTablePhaseCompleted()
{
	//After molding stage end, return to WASD movement
	bSessionActive = false;
	OnTableSessionEnded.Broadcast();
}