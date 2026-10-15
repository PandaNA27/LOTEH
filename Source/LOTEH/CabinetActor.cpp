// Fill out your copyright notice in the Description page of Project Settings.


#include "CabinetActor.h"
#include "Components/StaticMeshComponent.h"
#include "DrawerActor.h"
#include "ShopIngredientRegistrySubsystem.h"
#include "TutorialManagerSubsystem.h"
#include "Components/SphereComponent.h"
#include "CraftingComponent.h"
#include "Kismet/GameplayStatics.h"

ACabinetActor::ACabinetActor()
{
	PrimaryActorTick.bCanEverTick = false;

	CabinetMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cabinet Mesh"));
	SetRootComponent(CabinetMesh);

	ProximitySphere = CreateDefaultSubobject<USphereComponent>(TEXT("ProximitySphere"));
	ProximitySphere->SetupAttachment(RootComponent);
	ProximitySphere->SetSphereRadius(200.f);
	ProximitySphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ProximitySphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	ProximitySphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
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

		if (ProximitySphere)
		{
			ProximitySphere->OnComponentBeginOverlap.AddDynamic(this, &ACabinetActor::HandleProximityOverlap);
		}
	}
}

TArray<ADrawerActor*> ACabinetActor::GetDrawers() const
{
	return Drawers;
}

void ACabinetActor::Interact_Implementation()
{
	if (APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (UCraftingComponent* Crafting = Player->FindComponentByClass<UCraftingComponent>())
		{
			if (Crafting->IsCraftInProgress())
				return;
		}
	}

	OnCabinetInteracted.Broadcast(this);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
		{
			Tutorial->NotifyAction(FName("CabinetOpened"));
		}
	}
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
	if (APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (UCraftingComponent* Crafting = Player->FindComponentByClass<UCraftingComponent>())
		{
			if (Crafting->IsCraftInProgress())
				return FText::FromString(TEXT("Finish your current pill first"));
		}
	}
	return FText::FromString(TEXT("Press E to Interact"));
}

void ACabinetActor::HandleProximityOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || !OtherActor->IsA(APawn::StaticClass()))
		return;

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
		{
			Tutorial->NotifyAction(FName("NearCabinet"));
		}
	}
}