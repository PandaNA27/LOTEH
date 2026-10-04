#include "OperationManager.h"
#include "TimeManager.h"

AOperationManager::AOperationManager()
{
	PrimaryActorTick.bCanEverTick = false;

	PhaseConfigs.Add(FShopPhaseConfig{ EShopPhase::Morning, 6.0f, nullptr, 0.8f });
	PhaseConfigs.Add(FShopPhaseConfig{ EShopPhase::Noon, 10.0f, nullptr, 1.5f });
	PhaseConfigs.Add(FShopPhaseConfig{ EShopPhase::Afternoon, 14.0f, nullptr, 1.0f });

}

void AOperationManager::BeginPlay()
{
	Super::BeginPlay();
	bIsShopOpen = false;

	if (TimeManagerRef)
	{
		TimeManagerRef->OnTimeChanged.AddDynamic(this, &AOperationManager::HandleTimeChanged);
	}
}

void AOperationManager::OpenShop()
{
	if (bIsShopOpen || PhaseConfigs.Num() == 0 || !TimeManagerRef)
	{
		return;
	}

	bIsShopOpen = true;

	CurrentPhaseIndex = ResolvePhaseIndexForHour(TimeManagerRef->GetCurrentHour());
	CurrentPhase = PhaseConfigs[CurrentPhaseIndex].Phase;

	OnShopOpened.Broadcast();
	OnShopPhaseChanged.Broadcast(CurrentPhase);
	OnPhaseVisualUpdate(CurrentPhase, PhaseConfigs[CurrentPhaseIndex]);
}

void AOperationManager::CloseShop()
{
	if (!bIsShopOpen)
	{
		return;
	}

	bIsShopOpen = false;

	OnShopClosed.Broadcast();
	OnBusinessDayEnded.Broadcast();
}

void AOperationManager::HandleTimeChanged(float NewHour)
{
	if (!bIsShopOpen)
	{
		return; // Ignore customer order and event when the shop is not opening, but the sun (direct light) will still go on
	}

	if (NewHour >= DayEndHour || NewHour < PhaseConfigs[0].StartHour)
	{
		CloseShop();
		return;
	}

	const int32 NewPhaseIndex = ResolvePhaseIndexForHour(NewHour);
	if (NewPhaseIndex != CurrentPhaseIndex)
	{
		CurrentPhaseIndex = NewPhaseIndex;
		CurrentPhase = PhaseConfigs[CurrentPhaseIndex].Phase;

		OnShopPhaseChanged.Broadcast(CurrentPhase);
		OnPhaseVisualUpdate(CurrentPhase, PhaseConfigs[CurrentPhaseIndex]);
	}
}

int32 AOperationManager::ResolvePhaseIndexForHour(float Hour) const
{
	int32 Result = 0;
	for (int32 i = 0; i < PhaseConfigs.Num(); ++i)
	{
		if (PhaseConfigs[i].StartHour <= Hour)
		{
			Result = i;
		}
	}
	return Result;
}

FShopPhaseConfig AOperationManager::GetCurrentPhaseConfig() const
{
	return PhaseConfigs.IsValidIndex(CurrentPhaseIndex) ? PhaseConfigs[CurrentPhaseIndex] : FShopPhaseConfig();
}


