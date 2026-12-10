// Fill out your copyright notice in the Description page of Project Settings.


#include "CraftingTableActor.h"
#include "Components/StaticMeshComponent.h"
#include "CraftingComponent.h"
#include "IngredientSelectionComponent.h"
#include "CraftingFixtureActor.h"
#include "TutorialManagerSubsystem.h"
#include "PlayerInventoryComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"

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
		Crafting->OnCraftStageChanged.AddDynamic(this, &ACraftingTableActor::HandleCraftStageChanged);
	}
}

ACraftingFixtureActor* ACraftingTableActor::GetFixtureForStage(ECraftingStage Stage) const
{
	for (ACraftingFixtureActor* Fixture : OrderedFixtures)
	{
		if (Fixture && Fixture->GetAssociatedStage() == Stage)
		{
			return Fixture;
		}
	}
	return nullptr;
}

void ACraftingTableActor::Interact_Implementation()
{
	UE_LOG(LogTemp, Warning, TEXT("[Table] Interact called. Crafting=%d bSessionActive=%d Stage=%d"), Crafting != nullptr, bSessionActive, Crafting ? (int32)Crafting->GetCurrentStage() : -1);
	
	if (!Crafting || bSessionActive)
			return;

	if (Crafting->GetCurrentStage() != ECraftingStage::None)
		return;

	if (Crafting->IsCraftInProgress())
		return;

	//TMap<FName, int32> Ingredients = Selection ? Selection->GetConfirmedIngredients() : TMap<FName, int32>();
	/*if (Ingredients.Num() == 0)
		return;*/

	/*if (!Selection || !Selection->ConfirmForCrafting())
		return;

	Crafting->StartCrafting(Selection->GetConfirmedCraftingIngredients());*/

	AActor* Player = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
	if (!Player)
		return;

	UPlayerInventoryComponent* Inventory = Player->FindComponentByClass<UPlayerInventoryComponent>();
	if (!Inventory)
		return;

	const TMap<FName, int32> Ingredients = Inventory->GetInventoryAsMap();

	if (Ingredients.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Table] No ingredients in inventory"));
		return;
	}

	Crafting->StartCrafting(Ingredients);
	Inventory->ClearInventory();

	bSessionActive = true;

	UE_LOG(LogTemp, Warning, TEXT("[Table] StartCrafting called, broadcasting OnTableSessionStarted"));
	OnTableSessionStarted.Broadcast();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
		{
			Tutorial->NotifyAction(FName("TableOpened"));
		}
	}
}

void ACraftingTableActor::HandleTablePhaseCompleted()
{
	//After molding stage end, return to WASD movement
	bSessionActive = false;
	CurrentFixture = nullptr;
	OnTableSessionEnded.Broadcast();
}

void ACraftingTableActor::HandleCraftStageChanged(ECraftingStage NewStage)
{
	GetWorldTimerManager().ClearTimer(CameraDelayHandle);

	if (NewStage != ECraftingStage::Grinding && NewStage != ECraftingStage::Mixing && NewStage != ECraftingStage::Molding)
		return;

	ACraftingFixtureActor* PreviousFixture = CurrentFixture;
	ACraftingFixtureActor* NewFixture = GetFixtureForStage(NewStage);

	if (PreviousFixture)
	{
		PreviousFixture->OnStageCompleted();
	}

	CurrentFixture = NewFixture;
	if (NewStage == ECraftingStage::Molding && MoldingCameraDelay > 0.f)
	{
		PendingPreviousFixture = PreviousFixture;
		PendingNewFixture = NewFixture;
		GetWorldTimerManager().SetTimer(CameraDelayHandle, this, &ACraftingTableActor::FireCameraTransition, MoldingCameraDelay, false);
	}
	else
	{
		OnCameraTransitionRequested.Broadcast(PreviousFixture, NewFixture);
	}
}

FText ACraftingTableActor::GetInteractionText_Implementation()
{
	if (Crafting && Crafting->IsCraftInProgress())
	{
		return FText::FromString(TEXT("Finish your current pill first"));
	}

	return FText::FromString(TEXT("Press E to Interact"));
}

void ACraftingTableActor::FireCameraTransition()
{
	OnCameraTransitionRequested.Broadcast(PendingPreviousFixture, PendingNewFixture);
	PendingPreviousFixture = nullptr;
	PendingNewFixture = nullptr;
}