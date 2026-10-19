// Fill out your copyright notice in the Description page of Project Settings.


#include "DrawerActor.h"
#include "Components/StaticMeshComponent.h"
#include "StorageComponent.h"
#include "ItemData.h"
#include "TutorialManagerSubsystem.h"
#include "CraftingComponent.h"
#include "Kismet/GameplayStatics.h"

ADrawerActor::ADrawerActor()
{
	PrimaryActorTick.bCanEverTick = false;

	DrawerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Drawer Mesh"));
	SetRootComponent(DrawerMesh);

	Storage = CreateDefaultSubobject<UStorageComponent>(TEXT("Storage"));
}

void ADrawerActor::BeginPlay()
{
	Super::BeginPlay();

	if (DrawerItem && Storage)
	{
		Storage->AddItem(DrawerItem->ItemID, InitialStock);
	}
}

void ADrawerActor::Interact_Implementation()
{
	/*if (!IsSecretMechanism)
		return;

	OnSecretMechanismTriggered.Broadcast(this);

	if (IsOpen)
		CloseDrawer();
	else
		OpenDrawer();*/
	if (IsSecretMechanism)
	{
		// Locked until molding is done (closing an already-open door is still allowed)
		if (!IsFurnaceReady() && !IsOpen)
		{
			return;
		}
		OnSecretMechanismTriggered.Broadcast(this);

		if (IsOpen)
		{
			CloseDrawer();
		}
		else
		{
			OpenDrawer();
		}

		return;
	}

	// Normal drawer: forward the interaction to its root (the cabinet).
	if (AActor* Root = ResolveInteractionRoot())
	{
		if (Root->Implements<UInteractableInterface>())
		{
			IInteractableInterface::Execute_Interact(Root);
		}
	}
}

AActor* ADrawerActor::ResolveInteractionRoot() const
{
	if (InteractionRoot)
		return InteractionRoot;

	// Fallback: if this drawer is attached to the cabinet actor, use that.
	return GetAttachParentActor();
}

void ADrawerActor::OpenDrawer()
{
	if (IsOpen)
		return;

	IsOpen = true;
	OnDrawerOpened.Broadcast(this);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
		{
			Tutorial->NotifyAction(FName("IngredientTaken"));
		}
	}
}

void ADrawerActor::CloseDrawer()
{
	if (!IsOpen)
		return;

	IsOpen = false;
	OnDrawerClosed.Broadcast(this);
}

bool ADrawerActor::IsDrawerOpen() const
{
	return IsOpen;
}

FName ADrawerActor::GetIngredientID() const
{
	return DrawerItem ? DrawerItem->ItemID : NAME_None;
}

UStorageComponent* ADrawerActor::GetStorageComponent() const
{
	return Storage;
}

bool ADrawerActor::IsFurnaceReady() const
{
	if (APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (UCraftingComponent* Crafting = Player->FindComponentByClass<UCraftingComponent>())
		{
			return Crafting->IsReadyForFurnace();
		}
	}
	return false;
}

FText ADrawerActor::GetInteractionText_Implementation()
{
	if (IsSecretMechanism)
	{
		return IsFurnaceReady()
			? FText::FromString(TEXT("Press E to Enter Furnace Room"))
			: FText::FromString(TEXT("[LOCKED] Finish your pill at the table first"));
	}
	// Normal drawer: show the cabinet's prompt instead.
	if (AActor* Root = ResolveInteractionRoot())
	{
		if (Root->Implements<UInteractableInterface>())
		{
			return IInteractableInterface::Execute_GetInteractionText(Root);
		}
	}
	return FText::GetEmpty();
}