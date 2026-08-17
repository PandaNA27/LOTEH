// Fill out your copyright notice in the Description page of Project Settings.


#include "DrawerActor.h"
#include "Components/StaticMeshComponent.h"
#include "StorageComponent.h"
#include "ItemData.h"
#include "TutorialManagerSubsystem.h"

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
	if (!IsSecretMechanism)
		return;

	OnSecretMechanismTriggered.Broadcast(this);

	if (IsOpen)
		CloseDrawer();
	else
		OpenDrawer();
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

FText ADrawerActor::GetInteractionText_Implementation()
{
	if (IsSecretMechanism)
	{
		return FText::FromString(TEXT("Press E to Enter Furnace Room"));
	}

	return FText::GetEmpty();
}