#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AudioLibrary.h"
#include "OperationManager.generated.h"

class UTutorialManagerSubsystem;
class UProgressionSubsystem;

UENUM(BlueprintType)
enum class EShopPhase : uint8
{
	Morning		UMETA(DisplayName = "Morning"),
	Noon		UMETA(DisplayName = "Noon"),
	Afternoon	UMETA(DisplayName = "Afternoon")
};

// Why closing was refused, for the UI hint
UENUM(BlueprintType)
enum class EShopCloseBlockReason : uint8
{
	None            UMETA(DisplayName = "None"),
	ShopNotOpen     UMETA(DisplayName = "ShopNotOpen"),
	NotClosingTime  UMETA(DisplayName = "NotClosingTime"), // Not closing time yet
	CustomerPending UMETA(DisplayName = "CustomerPending") // A customer is at the door or queued

};

//// Real actions that cost game time. Walking and dialogue are NOT here
//UENUM(BlueprintType)
//enum class EShopTimeAction : uint8
//{
//	TakeIngredients UMETA(DisplayName = "TakeIngredients"), // Confirm ingredients from cabinet
//	GrindStage      UMETA(DisplayName = "GrindStage"),
//	MixStage        UMETA(DisplayName = "MixStage"),
//	MoldStage       UMETA(DisplayName = "MoldStage"),
//	FurnaceStage    UMETA(DisplayName = "FurnaceStage"),
//	ServeCustomer   UMETA(DisplayName = "ServeCustomer") // Hand the pill to the customer
//};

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

	// NO LONGER USED by the customer director (see the three values below). Safe to ignore
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop Phase", meta = (ClampMin = "0.0"))
	float CustomerFrequencyMultiplier = 1.0f;

	// Random customers: after a customer leaves, the next one comes after a random wait
	// between these two values. The values are "seconds of a reference day"
	// (CustomerDirector > Delay Reference Day Seconds) and are converted to GAME time,
	// so they scale with the length of the game day.
	// A short wait = a busy phase, a long wait = a quiet phase
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop Phase", meta = (ClampMin = "0.0"))
	float NextCustomerMinDelaySeconds = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop Phase", meta = (ClampMin = "0.0"))
	float NextCustomerMaxDelaySeconds = 30.0f;

	// Max random customers that may come during this phase (0 = none in this phase).
	// The daily cap (MaxFillersPerDay on the customer director) still applies on top of this
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop Phase", meta = (ClampMin = "0"))
	int32 MaxRandomCustomersInPhase = 1;
};

// One kind of pill sold today
USTRUCT(BlueprintType)
struct FSoldPillRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	FName RecipeID;

	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	FText PillName;

	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	int32 Quantity = 0;

	// Total spirit stones from this pill
	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	int32 TotalEarned = 0;
};

// End-of-day result data for the UI
USTRUCT(BlueprintType)
struct FDayReport
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	int32 Day = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	TArray<FSoldPillRecord> SoldPills;

	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	int32 TotalPillsSold = 0;

	// Earned today
	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	int32 TotalEarned = 0;

	// Total currency after today
	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	int32 SpiritStonesTotal = 0;

	// How many pills the player made today
	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	int32 TotalPillsMade = 0;

	// How many customers were served today
	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	int32 CustomersServed = 0;

	// How many customers were rejected today
	UPROPERTY(BlueprintReadOnly, Category = "Day Report")
	int32 CustomersRejected = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShopOpened);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShopClosed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShopPhaseChanged, EShopPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBusinessDayEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCultivationChosen, bool, bCultivate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShopClosingSoon, float, MinutesLeft); // Closing soon hint, param = game minutes left
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShopClosingTime); // Closing time reached, wait for the player to use the curtain
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCloseShopBlocked, EShopCloseBlockReason, Reason); // Player tried to close but was refused
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTutorialStageFinished); // Last tutorial day is over, load the real map

UCLASS(Blueprintable)
class LOTEH_API AOperationManager : public AActor
{
	GENERATED_BODY()

public:
	AOperationManager();

	// Get the OperationManager in the level from any Blueprint
	UFUNCTION(BlueprintPure, Category = "Shop Operation", meta = (WorldContext = "WorldContextObject"))
	static AOperationManager* Get(const UObject* WorldContextObject);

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

	// Bell played once when closing time is reached (clock stops, player should now close the shop)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation")
	ELotehSFX ClosingTimeSFX = ELotehSFX::None;

	// ---------- Tutorial stage ----------
	// Tick on in the tutorial map (starts at day 0)，leave off in the real map (starts at day 1)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation|Tutorial")
	bool bIsTutorialStage = false;

	// Day number the tutorial map starts at
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation|Tutorial")
	int32 TutorialStartDay = 0;

	// Last tutorial day. After it ends (cultivation chosen) we go to the real map. 0,1,2 = 3 days
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation|Tutorial")
	int32 TutorialLastDay = 2;

	//// ---------- Time cost of actions ----------
	//// Game minutes per action. Only counts while shop is open
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation|Time")
	//TMap<EShopTimeAction, float> ActionTimeCostMinutes;

	// ---------- Cultivation reward ----------
	// Key = day number, Value = recipe ID given if the player chooses cultivate that day
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation|Cultivation")
	TMap<int32, FName> CultivationRewardRecipes;

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnShopOpened OnShopOpened;

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnShopClosed OnShopClosed;

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnShopPhaseChanged OnShopPhaseChanged;

	// Day is over, start the result / cultivation flow (on tutorial day 0 it waits for the outro dialogue)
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

	UPROPERTY(BlueprintAssignable, Category = "Shop Operation|Events")
	FOnTutorialStageFinished OnTutorialStageFinished;

	// The last day: clearing the game after this day ends
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Operation", meta = (ClampMin = "1"))
	int32 FinalDay = 7;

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

	// Player picks cultivate or not. Cultivate + reward recipe today -> unlock it. 
	// It does NOT jump to the next day, call StartNextDay after the black-screen sequence
	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	void ChooseCultivation(bool bCultivate);

	// Recipe the player would get by cultivating today
	// None if no reward or already owned
	UFUNCTION(BlueprintPure, Category = "Shop Operation")
	FName GetCultivationRewardRecipe() const;

	// Go to the next day (morning, clock stopped). 
	// If the last tutorial day is over, broadcast OnTutorialStageFinished instead
	UFUNCTION(BlueprintCallable, Category = "Shop Operation")
	void StartNextDay();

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

	//// ---------- Action time ----------
	//// Call when the player does a time-costing action
	//// The cost comes from ActionTimeCostMinutes
	//UFUNCTION(BlueprintCallable, Category = "Shop Operation|Time")
	//void ConsumeActionTime(EShopTimeAction Action);

	//// Same but with a custom amount of game minutes
	//UFUNCTION(BlueprintCallable, Category = "Shop Operation|Time")
	//void ConsumeTimeMinutes(float GameMinutes);

	// ---------- Sales ----------
	// Call when a pill is sold: adds to today's report and pays spirit stones into the wallet
	UFUNCTION(BlueprintCallable, Category = "Shop Operation|Sales")
	void RecordPillSale(FName RecipeID, const FText& PillName, int32 Price);

	UFUNCTION(BlueprintPure, Category = "Shop Operation|Sales")
	FDayReport GetDayReport() const;

	// Call when the player finishes making a pill
	UFUNCTION(BlueprintCallable, Category = "Shop Operation|Day Report")
	void RecordPillMade(int32 Amount = 1);

	// Call when a customer is served successfully
	UFUNCTION(BlueprintCallable, Category = "Shop Operation|Day Report")
	void RecordCustomerServed();

	// Call when a customer is rejected
	UFUNCTION(BlueprintCallable, Category = "Shop Operation|Day Report")
	void RecordCustomerRejected();

protected:
	// Change bgm etc. (exclude switching direct light angle -> under time manager)
	UFUNCTION(BlueprintImplementableEvent, Category = "Shop Operation")
	void OnPhaseVisualUpdate(EShopPhase NewPhase, const FShopPhaseConfig& Config);

private:
	UFUNCTION()
	void HandleTimeChanged(float NewHour);

	UFUNCTION()
	void HandleHourCapReached(float CappedHour);

	// Only fire OnBusinessDayEnded once the tutorial outro dialogue is done
	UFUNCTION()
	void HandleTutorialOutroFinished();

	int32 ResolvePhaseIndexForHour(float Hour) const;

	UTutorialManagerSubsystem* GetTutorial() const;
	UProgressionSubsystem* GetProgression() const;

	// Fire OnBusinessDayEnded now, or wait for the tutorial outro
	void BroadcastDayEndedWhenReady();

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

	// Today's sales
	TArray<FSoldPillRecord> TodaySales;
	int32 TodayEarned = 0;

	int32 TodayPillsMade = 0;
	int32 TodayCustomersServed = 0;
	int32 TodayCustomersRejected = 0;

	// Set all of today's numbers back to zero
	void ResetDayStats();

	void PlayCurrentPhaseBGM();
	void PlayPhaseChangeSFX();
	void PlayClosingTimeSFX();
};