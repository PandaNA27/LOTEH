#include "TimeManager.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"

ATimeManager::ATimeManager()
{
	PrimaryActorTick.bCanEverTick = true;

}

void ATimeManager::BeginPlay()
{
	Super::BeginPlay();
	UpdateSunRotation();
}

void ATimeManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Fast-forward has priority and runs even if the normal clock is stopped
	if (bFastForwarding)
	{
		TickFastForward(DeltaTime);
		return;
	}

	if (!bClockRunning)
	{
		return;
	}

	// Time never drifts by itself: only play out the time that actions have queued up
	if (PendingHours > KINDA_SMALL_NUMBER)
	{
		const float Step = FMath::Min(PendingHours, ActionHoursPerRealSecond * DeltaTime);
		PendingHours -= Step;
		AdvanceTime(Step);
	}
}

void ATimeManager::ConsumeTimeMinutes(float GameMinutes)
{
	if (GameMinutes <= 0.0f)
	{
		return;
	}

	float Hours = GameMinutes / 60.0f;

	// Never queue past the cap
	if (HourCap >= 0.0f)
	{
		Hours = FMath::Min(Hours, HourCap - CurrentHour - PendingHours);
	}

	if (Hours > 0.0f)
	{
		PendingHours += Hours;
	}
}

void ATimeManager::AdvanceTime(float DeltaHours)
{
	// Already at the cap: nothing to do
	if (HourCap >= 0.0f && CurrentHour >= HourCap)
	{
		PendingHours = 0.0f;
		return;
	}

	CurrentHour += DeltaHours;

	// Reached the cap: stop right there
	if (HourCap >= 0.0f && CurrentHour >= HourCap)
	{
		CurrentHour = HourCap;
		bClockRunning = false;
		UpdateSunRotation();
		OnTimeChanged.Broadcast(CurrentHour);
		OnHourCapReached.Broadcast(CurrentHour);
		return;
	}

	if (CurrentHour >= 24.0f)
	{
		CurrentHour -= 24.0f; // Repeat a day cycle

		CurrentDay++;
		OnNewDayStarted.Broadcast(CurrentDay);
	}
	UpdateSunRotation();
	OnTimeChanged.Broadcast(CurrentHour);
}

void ATimeManager::FastForwardToHour(float TargetHour, float RealSeconds)
{
	TargetHour = FMath::Clamp(TargetHour, 0.0f, 24.0f);

	// Already there or past it -- done
	if (TargetHour <= CurrentHour)
	{
		OnFastForwardFinished.Broadcast();
		return;
	}

	PendingHours = 0.0f; // fast-forward takes over
	FFTargetHour = TargetHour;
	FFHoursPerSecond = (TargetHour - CurrentHour) / FMath::Max(RealSeconds, 0.1f);
	bFastForwarding = true;
}

void ATimeManager::TickFastForward(float DeltaTime)
{
	const float Remaining = FFTargetHour - CurrentHour;
	AdvanceTime(FMath::Min(FFHoursPerSecond * DeltaTime, Remaining));

	const bool bReachedTarget = CurrentHour >= FFTargetHour - KINDA_SMALL_NUMBER;
	const bool bHitCap = HourCap >= 0.0f && CurrentHour >= HourCap - KINDA_SMALL_NUMBER;
	if (bReachedTarget || bHitCap)
	{
		FinishFastForward();
	}
}

void ATimeManager::FinishFastForward()
{
	bFastForwarding = false;
	OnFastForwardFinished.Broadcast();
}


void ATimeManager::SetTimeOfDay(float NewHour)
{
	CurrentHour = FMath::Fmod(FMath::Max(NewHour, 0.0f), 24.0f);
	UpdateSunRotation();
	OnTimeChanged.Broadcast(CurrentHour);
}

void ATimeManager::UpdateSunRotation()
{
	if (!SunLight)
	{
		return;
	}

	float TargetPitch = 90.0f - (CurrentHour / 24.0f) * 360.0f;

	if (bClampSunToDaytimeArc)
	{
		TargetPitch = FMath::Clamp(TargetPitch, MinPitch, MaxPitch);
	}
	SunLight->SetActorRotation(FRotator(TargetPitch, SunYawDegrees, 0.0f));
}

void ATimeManager::StartNewDayAt(float NewHour)
{
	bFastForwarding = false;

	// Jumping days skips midnight, so bump the day manually
	CurrentDay++;
	OnNewDayStarted.Broadcast(CurrentDay);
	SetTimeOfDay(NewHour);
}
