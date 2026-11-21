#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimeManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimeChanged, float, NewHour);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNewDayStarted, int32, NewDayNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHourCapReached, float, CappedHour); // Time reached the hour cap (e.g. 18:00) and stopped
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFastForwardFinished); // Fast-forward finished

UCLASS(Blueprintable)
class LOTEH_API ATimeManager : public AActor
{
	GENERATED_BODY()

public:
	ATimeManager();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time of a Day")
	TObjectPtr<class ADirectionalLight> SunLight;

	// [No longer used] time no longer runs by itself, it only moves on player actions / fast-forward
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Of a Day", meta = (ClampMin = "1.0"))
	//float RealSecondsPerGameDay = 600.0f; //10 mins a day

	// How fast action time is played out smoothly (game hours per real second)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Of a Day", meta = (ClampMin = "0.1"))
	float ActionHoursPerRealSecond = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Of a Day", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float CurrentHour = 6.0f; //in game

	UPROPERTY(BlueprintReadOnly, Category = "Time Of a Day")
	int32 CurrentDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Of a Day")
	bool bClampSunToDaytimeArc = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Of a Day", meta = (EditCondition = "bClampSunToDaytimeArc"))
	float MinPitch = -180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Of a Day", meta = (EditCondition = "bClampSunToDaytimeArc"))
	float MaxPitch = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Of a Day")
	float SunYawDegrees = 0.0f;

	UPROPERTY(BlueprintAssignable, Category = "Time Of a Day|Events")
	FOnTimeChanged OnTimeChanged;

	UPROPERTY(BlueprintAssignable, Category = "Time Of a Day|Events")
	FOnNewDayStarted OnNewDayStarted;

	UPROPERTY(BlueprintAssignable, Category = "Time Of a Day|Events")
	FOnHourCapReached OnHourCapReached;

	UPROPERTY(BlueprintAssignable, Category = "Time Of a Day|Events")
	FOnFastForwardFinished OnFastForwardFinished;

	UFUNCTION(BlueprintCallable, Category = "Time Of a Day")
	void SetTimeOfDay(float NewHour);

	// Pause / resume time (e.g. during dialogue)
	// Only affects action time, not fast-forward
	UFUNCTION(BlueprintCallable, Category = "Time Of a Day")
	void SetClockRunning(bool bRunning) 
	{ 
		bClockRunning = bRunning; 
	}

	UFUNCTION(BlueprintPure, Category = "Time Of a Day")
	float GetCurrentHour() const { return CurrentHour; }

	UFUNCTION(BlueprintPure, Category = "Time Of a Day")
	bool IsClockRunning() const { return bClockRunning; }

	UFUNCTION(BlueprintCallable, Category = "Time Of a Day")
	void StartNewDayAt(float NewHour);

	UFUNCTION(BlueprintPure, Category = "Time Of a Day")
	int32 GetCurrentDay() const { return CurrentDay; }

	// Set the day number directly (tutorial uses day 0)
	UFUNCTION(BlueprintCallable, Category = "Time Of a Day")
	void SetCurrentDay(int32 NewDay) { CurrentDay = NewDay; }

	// [No longer used] Speed multiplier, 1 = normal, <1 slows time (tutorial)
	UFUNCTION(BlueprintCallable, Category = "Time Of a Day")
	void SetClockSpeedMultiplier(float NewMultiplier) { ClockSpeedMultiplier = FMath::Max(0.0f, NewMultiplier); }
	
	// Hour cap: time stops here and OnHourCapReached fires.
	// Set to DayEndHour while the shop is open
	UFUNCTION(BlueprintCallable, Category = "Time Of a Day")
	void SetHourCap(float NewCapHour) { HourCap = NewCapHour; }

	UFUNCTION(BlueprintCallable, Category = "Time Of a Day")
	void ClearHourCap() { HourCap = -1.0f; }

	// Player did an action: smoothly advance N game minutes (clamped by HourCap)
	UFUNCTION(BlueprintCallable, Category = "Time Of a Day")
	void ConsumeTimeMinutes(float GameMinutes);

	// Smoothly fast-forward to TargetHour (same day) within RealSeconds, then fire OnFastForwardFinished
	UFUNCTION(BlueprintCallable, Category = "Time Of a Day")
	void FastForwardToHour(float TargetHour, float RealSeconds);

	UFUNCTION(BlueprintPure, Category = "Time Of a Day")
	bool IsFastForwarding() const { return bFastForwarding; }

	// Whether time is still moving (fast-forward or action time not finished yet)
	UFUNCTION(BlueprintPure, Category = "Time Of a Day")
	bool IsAdvancingTime() const { return bFastForwarding || PendingHours > KINDA_SMALL_NUMBER; }

private:
	void UpdateSunRotation();
	void AdvanceTime(float DeltaHours);
	void TickFastForward(float DeltaTime);
	void FinishFastForward();

	bool bClockRunning = true;
	float ClockSpeedMultiplier = 1.0f;
	float HourCap = -1.0f; // negative = no cap

	// Action time still to be played out (game hours)
	float PendingHours = 0.0f;

	bool bFastForwarding = false;
	float FFTargetHour = 0.0f;
	float FFHoursPerSecond = 0.0f;
};
