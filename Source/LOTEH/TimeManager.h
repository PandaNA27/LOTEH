#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimeManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimeChanged, float, NewHour);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNewDayStarted, int32, NewDayNumber);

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Of a Day", meta = (ClampMin = "1.0"))
	float RealSecondsPerGameDay = 600.0f; //10 mins a day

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

	UFUNCTION(BlueprintCallable, Category = "Time Of a Day")
	void SetTimeOfDay(float NewHour);

	// Stop or Resume time running (eg: when opening UI)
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

private:
	void UpdateSunRotation();
	bool bClockRunning = true;
};
