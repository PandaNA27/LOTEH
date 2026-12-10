// Fill out your copyright notice in the Description page of Project Settings.


#include "GrinderActor.h"
#include "Components/StaticMeshComponent.h"
#include "CraftingComponent.h"

AGrinderActor::AGrinderActor()
{
 	PrimaryActorTick.bCanEverTick = false;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;
	Handle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Handle"));
	Handle->SetupAttachment(Body);
}

void AGrinderActor::BeginPlay()
{
	Super::BeginPlay();
	
	HandleBaseLocation = Handle->GetRelativeLocation();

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
	if (!Crafting)
		return;

	if (!isCrafting)
	{
		isCrafting = true;
		//Crafting->StartGrinding(); // Only enters crafting stage if player press 'E'
		UE_LOG(LogTemp, Warning, TEXT("Entered Crafting Mode"));
	}
	else
	{
		isCrafting = false;
		isDragging = false;
		UE_LOG(LogTemp, Warning, TEXT("Exited Crafting Mode"));
	}
}

void AGrinderActor::StartInteraction_Implementation()
{
	if (!Crafting || !isCrafting)
		return;

	isDragging = true;
}

void AGrinderActor::StopInteraction_Implementation()
{
	isDragging = false;
}

//void AGrinderActor::UpdateInteraction_Implementation(float MouseDelta)
//{
//	if (!isDragging || !Crafting)
//		return;
//
//	float GrindAmount =	FMath::Abs(MouseDelta);
//
//	//Crafting->AddGrindingProgress(GrindAmount);
//
//	//Handle Moving
//	HandleOffset += MouseDelta;
//	HandleOffset = FMath::Clamp(HandleOffset, -HandleMoveRange, HandleMoveRange);
//
//	FVector NewLocation = HandleBaseLocation;
//	NewLocation.X += HandleOffset;
//	Handle->SetRelativeLocation(NewLocation);
//}

