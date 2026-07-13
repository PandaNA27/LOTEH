// Fill out your copyright notice in the Description page of Project Settings.


#include "DrawerActor.h"
#include "Components/StaticMeshComponent.h"
#include "StorageComponent.h"
#include "ItemData.h"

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
	
}

void ADrawerActor::Interact_Implementation()
{
	if (IsOpen)
	{
		CloseDrawer();
	}
	else
	{
		OpenDrawer();
		UE_LOG(LogTemp, Warning, TEXT("Drawer Open"));
	}
}

void ADrawerActor::OpenDrawer()
{
	if (IsOpen)
		return;

	IsOpen = true;

	//PlayOpenAnimation ======
	//Notify UI
	OnDrawerOpened.Broadcast(this);
}

void ADrawerActor::CloseDrawer()
{
	if (!IsOpen)
		return;

	IsOpen = false;

	//PlayCloseAnimation =====
}

bool ADrawerActor::isDrawerOpen() const
{
	return IsOpen;
}

FText ADrawerActor::GetInteractionText_Implementation() const
{
	if(!IsOpen)
		return FText::FromString("Press E to Open Drawer");
	else
		return FText::FromString("Press Esc to Close Drawer");
}