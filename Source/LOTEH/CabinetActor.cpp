// Fill out your copyright notice in the Description page of Project Settings.


#include "CabinetActor.h"
#include "Components/StaticMeshComponent.h"
#include "DrawerActor.h"
#include "ShopIngredientRegistrySubsystem.h"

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

		Drawer->OnSecretMechanismTriggered.AddDynamic(this, &ACabinetActor::HandleSecretDrawerTriggered);

		if (Drawer->GetIngredientID() != NAME_None)
		{
			if (UShopIngredientRegistrySubsystem* Registry = GetGameInstance()->GetSubsystem<UShopIngredientRegistrySubsystem>())
			{
				Registry->RegisterDrawer(Drawer->GetIngredientID(), Drawer);
			}
		}
	}
}

TArray<ADrawerActor*> ACabinetActor::GetDrawers() const
{
	return Drawers;
}

void ACabinetActor::Interact_Implementation()
{
	OnCabinetInteracted.Broadcast(this);
}

void ACabinetActor::ShowDrawerForIngredient(FName IngredientID)
{
	ADrawerActor* TargetDrawer = nullptr;
	ToggleCabinet(IngredientID);
}

void ACabinetActor::ToggleCabinet(FName IngredientID)
{
	IsCabinetOpen = !IsCabinetOpen;
	ADrawerActor* TargetDrawer = nullptr;
	for (ADrawerActor* Drawer : Drawers)
	{
		if (Drawer && Drawer->GetIngredientID() == IngredientID)
		{
			TargetDrawer = Drawer;
			break;
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("ToggleCabinet called with %s, TargetDrawer=%s, CurrentlyOpen=%s"),
		*IngredientID.ToString(),
		TargetDrawer ? *TargetDrawer->GetName() : TEXT("NULL"),
		CurrentlyOpenDrawer ? *CurrentlyOpenDrawer->GetName() : TEXT("NULL"));

	if (!TargetDrawer || TargetDrawer == CurrentlyOpenDrawer)
		return;

	if (CurrentlyOpenDrawer)
	{
		CurrentlyOpenDrawer->CloseDrawer();
	}

	TargetDrawer->OpenDrawer();
	CurrentlyOpenDrawer = TargetDrawer;
}

void ACabinetActor::HandleSecretDrawerTriggered(ADrawerActor* TriggeredDrawer)
{
	IsCabinetOpen = !IsCabinetOpen;
	OnSecretCabinetToggled.Broadcast(IsCabinetOpen);

	UE_LOG(LogTemp, Warning, TEXT("Secret Cabinet Toggled: bIsCabinetOpen=%d"), IsCabinetOpen);
}

bool ACabinetActor::IsOpen() const
{
	return IsCabinetOpen;
}

void ACabinetActor::CloseCurrentDrawer()
{
	if (CurrentlyOpenDrawer)
	{
		CurrentlyOpenDrawer->CloseDrawer();
		CurrentlyOpenDrawer = nullptr;
	}
}

FText ACabinetActor::GetInteractionText_Implementation()
{
	return FText::FromString(TEXT("Press E to Interact"));
}