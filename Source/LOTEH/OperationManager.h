// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AudioLibrary.h"
#include "OperationManager.generated.h"

UENUM(BlueprintType)
enum class EShopPhase : uint8
{
	Morning UMETA(DisplayName = "Morning"),
	Noon UMETA(DisplayName = "Noon"),
	Afternoon UMETA(DisplayName = "Afternoon")
};

USTRUCT(BlueprintType)
struct FShopPhaseConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop Phase")
	EShopPhase Phase = EShopPhase::Morning;

	// 24-hour clock, MORNING starts at 6, NOON = 10, Afternoon = 14
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop Phase", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float StartHour = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop Phase")
	ELotehBGM PhaseBGM = ELotehBGM::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop Phase", meta = (ClampMin = "0.0"))
	float CustomerFrequencyMultiplier = 1.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShopOpened);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShopClosed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShopPhaseChanged, EShopPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBusinessDayEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCultivationChosen, bool, bCultivate);


UCLASS(Blueprintable)
class LOTEH_API AOperationManager : public AActor
{
	GENERATED_BODY()
	
public:
	AOperationManager();

protected:
	virtual void BeginPlay() override;

public:	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation")
	TArray<FShopPhaseConfig> PhaseConfigs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation")
	TObjectPtr<class ATimeManager> TimeManagerRef;

	// Force shop to close
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float DayEndHour = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation")
	ELotehSFX PhaseChangeSFX = ELotehSFX::None;

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnShopOpened OnShopOpened;

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnShopClosed OnShopClosed;

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnShopPhaseChanged OnShopPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnBusinessDayEnded OnBusinessDayEnded;

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnCultivationChosen OnCultivationChosen;

	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	void OpenShop();

	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	void CloseShop();

	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	void ChooseCultivation(bool bCultivate);

	// Whether the shop can open now, check before the curtain interaction
	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	bool CanOpenShop() const;

	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	bool IsShopOpen() const { return bIsShopOpen; }

	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	EShopPhase GetCurrentPhase() const { return CurrentPhase; }

	// Let event system (customer order) knows if it's operation hours -- Don't receive any if the shop is closed
	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	bool CanReceiveCustomerOrders() const { return bIsShopOpen; }

	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	FShopPhaseConfig GetCurrentPhaseConfig() const;

protected:
	// Change bgm etc. (exclude switching direct light angle -> under time manager)
	UFUNCTION(BlueprintImplementableEvent, Category = "Shop Operation")
	void OnPhaseVisualUpdate(EShopPhase NewPhase, const FShopPhaseConfig& Config);

private:
	UFUNCTION()
	void HandleTimeChanged(float NewHour);

	int32 ResolvePhaseIndexForHour(float Hour) const;

	UPROPERTY()
	bool bIsShopOpen = false;

	// Last received hour, used to detect crossing the opening hour
	float LastHour = 0.0f;

	UPROPERTY()
	EShopPhase CurrentPhase = EShopPhase::Morning;

	int32 CurrentPhaseIndex = 0;

	void PlayCurrentPhaseBGM();
	void PlayPhaseChangeSFX();

	UFUNCTION()
	void HandleTutorialFinished();

	// Clock runs only while the shop is open and no tutorial is active
	void UpdateClockState();
};
