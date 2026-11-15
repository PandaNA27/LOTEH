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

// Why closing was refused, for the UI hint
UENUM(BlueprintType)
enum class EShopCloseBlockReason : uint8
{
	None            UMETA(DisplayName = "None"),
	ShopNotOpen     UMETA(DisplayName = "ShopNotOpen"),
	NotClosingTime  UMETA(DisplayName = "NotClosingTime"),   // Not closing time yet
	CustomerPending UMETA(DisplayName = "CustomerPending")   // A customer is at the door or queued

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
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShopClosingSoon, float, MinutesLeft); // Closing soon hint, param = game minutes left
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShopClosingTime); // Closing time reached, wait for the player to use the curtain
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCloseShopBlocked, EShopCloseBlockReason, Reason); // Player tried to close but was refused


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

	// Closing time: time stops here and no new customers come
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float DayEndHour = 18.0f;

	// Game hours before closing to show the hint (0.5 = 30 mins)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation", meta = (ClampMin = "0.0"))
	float ClosingWarningHours = 0.5f;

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

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnShopClosingSoon OnShopClosingSoon;

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnShopClosingTime OnShopClosingTime;

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnCloseShopBlocked OnCloseShopBlocked;

	// The last day: clearing the game after this day ends
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation", meta = (ClampMin = "1"))
	int32 FinalDay = 3;

	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	bool IsFinalDay() const;

	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	void OpenShop();

	// Player uses the curtain to close: only works after closing time with no customer pending
	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	bool RequestCloseShop();

	// Force close (tutorial wrap-up etc.), curtain animation listens to OnShopClosed
	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	void ForceCloseShop(bool bBroadcastDayEnded = true);

	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	void CloseShop();

	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	void ChooseCultivation(bool bCultivate);

	// Whether the shop can open now, check before the curtain interaction
	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	bool CanOpenShop() const;

	// Whether the shop can close, with the reason if not
	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	bool CanCloseShop(EShopCloseBlockReason& OutReason) const;

	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	bool IsShopOpen() const { return bIsShopOpen; }

	// Past closing time (clock frozen at DayEndHour)
	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	bool IsAfterHours() const { return bAfterHours; }

	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	EShopPhase GetCurrentPhase() const { return CurrentPhase; }

	// Let event system (customer order) knows if it's operation hours -- Don't receive any if the shop is closed
	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	bool CanReceiveCustomerOrders() const { return bIsShopOpen; }

	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	FShopPhaseConfig GetCurrentPhaseConfig() const;

	// Customer director registers customers at the door / queued
	// Closing is blocked while > 0
	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	void RegisterPendingCustomer() { ++PendingCustomerCount; }

	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	void UnregisterPendingCustomer() { PendingCustomerCount = FMath::Max(0, PendingCustomerCount - 1); }

	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	int32 GetPendingCustomerCount() const { return PendingCustomerCount; }

protected:
	// Change bgm etc. (exclude switching direct light angle -> under time manager)
	UFUNCTION(BlueprintImplementableEvent, Category = "Shop Operation")
	void OnPhaseVisualUpdate(EShopPhase NewPhase, const FShopPhaseConfig& Config);

private:
	UFUNCTION()
	void HandleTimeChanged(float NewHour);

	UFUNCTION()
	void HandleHourCapReached(float CappedHour);

	int32 ResolvePhaseIndexForHour(float Hour) const;

	UPROPERTY()
	bool bIsShopOpen = false;

	// Past closing time
	bool bAfterHours = false;

	// Closing hint already sent this business day
	bool bClosingWarningFired = false;

	int32 PendingCustomerCount = 0;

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
