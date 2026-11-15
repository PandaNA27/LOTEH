#include "OperationManager.h"
#include "TimeManager.h"
#include "AudioSubsystem.h"
#include "DialogueSubsystem.h"
#include "TutorialManagerSubsystem.h"

AOperationManager::AOperationManager()
{
	PrimaryActorTick.bCanEverTick = false;

	PhaseConfigs.Add(FShopPhaseConfig{EShopPhase::Morning, 6.0f, ELotehBGM::ShopMorning, 0.8f});
	PhaseConfigs.Add(FShopPhaseConfig{EShopPhase::Noon, 10.0f, ELotehBGM::ShopNoon, 1.5f});
	PhaseConfigs.Add(FShopPhaseConfig{EShopPhase::Afternoon, 14.0f, ELotehBGM::ShopAfternoon, 1.0f});
}

void AOperationManager::BeginPlay()
{
	Super::BeginPlay();
	bIsShopOpen = false;
	bAfterHours = false;
	PendingCustomerCount = 0;

	if (TimeManagerRef)
	{
		TimeManagerRef->OnTimeChanged.AddDynamic(this, &AOperationManager::HandleTimeChanged);
		TimeManagerRef->OnHourCapReached.AddDynamic(this, &AOperationManager::HandleHourCapReached);
		// Clock stays stopped while the shop is closed, it runs only after opening
		TimeManagerRef->SetClockRunning(false);
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
		{
			Tutorial->OnTutorialFinished.AddUniqueDynamic(this, &AOperationManager::HandleTutorialFinished);
		}
	}
}

bool AOperationManager::CanOpenShop() const
{
	if (bIsShopOpen || PhaseConfigs.Num() == 0 || !TimeManagerRef)
	{
		return false;
	}

	// Only allowed between opening hour and closing hour
	const float Hour = TimeManagerRef->GetCurrentHour();
	return Hour >= PhaseConfigs[0].StartHour && Hour < DayEndHour;
}

bool AOperationManager::IsFinalDay() const
{
	return TimeManagerRef && TimeManagerRef->GetCurrentDay() >= FinalDay;
}

void AOperationManager::OpenShop()
{
	if (!CanOpenShop())
	{
		return;
	}

	bIsShopOpen = true;
	bAfterHours = false;
	bClosingWarningFired = false;
	PendingCustomerCount = 0;

	// Time stops when it reaches closing time
	TimeManagerRef->SetHourCap(DayEndHour);

	CurrentPhaseIndex = ResolvePhaseIndexForHour(TimeManagerRef->GetCurrentHour());
	CurrentPhase = PhaseConfigs[CurrentPhaseIndex].Phase;

	OnShopOpened.Broadcast();
	// Tutorial may have started inside the broadcast, so decide the clock after it
	UpdateClockState();
	OnShopPhaseChanged.Broadcast(CurrentPhase);

	UE_LOG(LogTemp, Warning, TEXT("[OperationManager] about to play BGM: %s"), *UEnum::GetValueAsString(PhaseConfigs[CurrentPhaseIndex].PhaseBGM));
	PlayCurrentPhaseBGM();

	OnPhaseVisualUpdate(CurrentPhase, PhaseConfigs[CurrentPhaseIndex]);
}

bool AOperationManager::CanCloseShop(EShopCloseBlockReason& OutReason) const
{
	OutReason = EShopCloseBlockReason::None;

	if (!bIsShopOpen)
	{
		OutReason = EShopCloseBlockReason::ShopNotOpen;
		return false;
	}
	if (!bAfterHours)
	{
		OutReason = EShopCloseBlockReason::NotClosingTime;
		return false;
	}
	if (PendingCustomerCount > 0)
	{
		OutReason = EShopCloseBlockReason::CustomerPending;
		return false;
	}
	return true;
}

bool AOperationManager::RequestCloseShop()
{
	EShopCloseBlockReason Reason;
	if (!CanCloseShop(Reason))
	{
		OnCloseShopBlocked.Broadcast(Reason);
		return false;
	}

	ForceCloseShop(true);
	return true;
}

void AOperationManager::CloseShop()
{
	ForceCloseShop(true);
}

void AOperationManager::ForceCloseShop(bool bBroadcastDayEnded)
{
	if (!bIsShopOpen)
	{
		return;
	}

	bIsShopOpen = false;
	bAfterHours = false;
	PendingCustomerCount = 0;

	// The clock stops after closing, until the next opening
	if (TimeManagerRef)
	{
		TimeManagerRef->SetClockRunning(false);
		TimeManagerRef->ClearHourCap();
	}

	if (UAudioSubsystem* Audio = UAudioSubsystem::Get(this))
	{
		Audio->StopBGM();
	}

	OnShopClosed.Broadcast();
	if (bBroadcastDayEnded)
	{
		OnBusinessDayEnded.Broadcast();
	}
}

void AOperationManager::ChooseCultivation(bool bCultivate)
{
	// The night choice should never happen while the shop is open
	if (bIsShopOpen)
	{
		return;
	}

	OnCultivationChosen.Broadcast(bCultivate);

	if (TimeManagerRef && PhaseConfigs.Num() > 0)
	{
		// Jump to next morning, the clock stays stopped until the curtain is used
		TimeManagerRef->StartNewDayAt(PhaseConfigs[0].StartHour);
	}

}
void AOperationManager::HandleTimeChanged(float NewHour)
{
	if (!bIsShopOpen)
	{
		// Ignore customer order and event when the shop is not opening, but the sun (direct light) will still go on
		return; 
	}

	// Closing-soon hint (only once)
	if (!bClosingWarningFired && !bAfterHours && NewHour >= DayEndHour - ClosingWarningHours && NewHour < DayEndHour)
	{
		bClosingWarningFired = true;
		OnShopClosingSoon.Broadcast(ClosingWarningHours * 60.0f);
	}

	const int32 NewPhaseIndex = ResolvePhaseIndexForHour(NewHour);
	if (NewPhaseIndex != CurrentPhaseIndex)
	{
		CurrentPhaseIndex = NewPhaseIndex;
		CurrentPhase = PhaseConfigs[CurrentPhaseIndex].Phase;

		UE_LOG(LogTemp, Warning, TEXT("[OperationManager] Phase changed -> %s, BGM = %s"),	*UEnum::GetValueAsString(CurrentPhase), *UEnum::GetValueAsString(PhaseConfigs[CurrentPhaseIndex].PhaseBGM));

		OnShopPhaseChanged.Broadcast(CurrentPhase);
		PlayCurrentPhaseBGM();
		PlayPhaseChangeSFX();
		OnPhaseVisualUpdate(CurrentPhase, PhaseConfigs[CurrentPhaseIndex]);
	}
}

void AOperationManager::HandleHourCapReached(float CappedHour)
{
	// Closing time: don't auto close, just stop new customers and wait for the curtain
	if (!bIsShopOpen || bAfterHours)
	{
		return;
	}

	bAfterHours = true;
	UE_LOG(LogTemp, Log, TEXT("[OperationManager] Closing time reached at %.1f, waiting for the curtain"), CappedHour);
	OnShopClosingTime.Broadcast();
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

void AOperationManager::PlayCurrentPhaseBGM()
{
	UAudioSubsystem* Audio = UAudioSubsystem::Get(this);
	if (!Audio)
	{
		UE_LOG(LogTemp, Warning, TEXT("OperationManager: AudioSubsystem not found"));
		return;
	}
	
	const ELotehBGM BGM = GetCurrentPhaseConfig().PhaseBGM;
	UE_LOG(LogTemp, Warning, TEXT("[OpMgr] Phase BGM = %s"), *UEnum::GetValueAsString(BGM));

	if (BGM == ELotehBGM::None)
	{
		Audio->StopBGM();
	}
	else
	{
		Audio->PlayBGM(BGM);
	}
}

void AOperationManager::PlayPhaseChangeSFX()
{
	UAudioSubsystem* Audio = UAudioSubsystem::Get(this);
	if (!Audio)
	{
		UE_LOG(LogTemp, Warning, TEXT("OperationManager: AudioSubsystem not found"));
		return;
	}

	if (PhaseChangeSFX == ELotehSFX::None)
	{
		return;
	}

	Audio->PlaySFX2D(PhaseChangeSFX);
}

void AOperationManager::UpdateClockState()
{
	if (!TimeManagerRef)
	{
		return;
	}

	bool bTutorialActive = false;
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
		{
			bTutorialActive = Tutorial->IsTutorialActive();
		}
	}

	// Keep the clock stopped after closing time
	TimeManagerRef->SetClockRunning(bIsShopOpen && !bAfterHours && !bTutorialActive);
}

void AOperationManager::HandleTutorialFinished()
{
	// Tutorial is over, resume the clock if the shop is already open
	UpdateClockState();
}