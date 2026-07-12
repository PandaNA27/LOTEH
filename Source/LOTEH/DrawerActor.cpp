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

void ADrawerActor::Interact()
{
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