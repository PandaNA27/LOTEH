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
	UE_LOG(LogTemp, Warning, TEXT("Drawer Interact Called, IsOpen=%d"), IsOpen);

	if (!IsSecretMechanism)
		return;

	OnSecretMechanismTriggered.Broadcast(this);
	UE_LOG(LogTemp, Warning, TEXT("Secret Mechanism Triggered"));

	if (IsOpen)
	{
		CloseDrawer();
		UE_LOG(LogTemp, Warning, TEXT("Drawer Closed"));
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
	OnDrawerClosed.Broadcast(this);
}

bool ADrawerActor::IsDrawerOpen() const
{
	return IsOpen;
}

UStorageComponent* ADrawerActor::GetStorageComponent() const
{
	return Storage;
}