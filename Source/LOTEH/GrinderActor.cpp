// Fill out your copyright notice in the Description page of Project Settings.


#include "GrinderActor.h"
#include "Components/StaticMeshComponent.h"
#include "CraftingComponent.h"

AGrinderActor::AGrinderActor()
{
 	PrimaryActorTick.bCanEverTick = false;

	Handle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Handle"));
	RootComponent = Handle;
}

void AGrinderActor::BeginPlay()
{
	Super::BeginPlay();
	
	APlayerController* PC =	GetWorld()->GetFirstPlayerController();

	if (PC)
	{
		AActor* Player = PC->GetPawn();

		if (Player)
		{
			Crafting = Player->FindComponentByClass<UCraftingComponent>();
		}
	}
}

void AGrinderActor::Interact_Implementation()
{
}

FText AGrinderActor::GetInteractionText_Implementation() const
{
	return FText::FromString("Hold LMB to Grind");

}

void AGrinderActor::StartInteraction_Implementation()
{
	if (!Crafting)
		return;

	Crafting->StartGrinding();

	isDragging = true;
}

void AGrinderActor::StopInteraction_Implementation()
{
	isDragging = false;
}

void AGrinderActor::UpdateInteraction_Implementation(float MouseDelta)
{
	if (!isDragging)
		return;

	float GrindAmount =	FMath::Abs(MouseDelta);

	Crafting->AddGrindingProgress(GrindAmount);
}

