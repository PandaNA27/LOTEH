// Fill out your copyright notice in the Description page of Project Settings.


#include "CabinetActor.h"
#include "Components/StaticMeshComponent.h"
#include "DrawerActor.h"

ACabinetActor::ACabinetActor()
{
	PrimaryActorTick.bCanEverTick = false;

	CabinetMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cabinet Mesh"));
	SetRootComponent(CabinetMesh);
}

void ACabinetActor::BeginPlay()
{
	Super::BeginPlay();
	for (ADrawerActor* Drawer : Drawers)
	{
		if (!Drawer)
			continue;

		Drawer->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
	}
}

TArray<ADrawerActor*> ACabinetActor::GetDrawers() const
{
	return Drawers;
}

void ACabinetActor::Interact_Implementation()
{
	ToggleCabinet();
}

void ACabinetActor::ToggleCabinet()
{
	IsCabinetOpen = !IsCabinetOpen;

	for (ADrawerActor* Drawer : Drawers)
	{
		if (!Drawer)
			continue;

		if (IsCabinetOpen)
			Drawer->OpenDrawer();
		else
			Drawer->CloseDrawer();
	}

	UE_LOG(LogTemp, Warning, TEXT("Cabinet Interact: bIsCabinetOpen=%d, Drawer Count=%d"), IsCabinetOpen, Drawers.Num());
}

bool ACabinetActor::IsOpen() const
{
	return IsCabinetOpen;
}
