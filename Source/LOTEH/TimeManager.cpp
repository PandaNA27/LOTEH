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

	if (!bClockRunning || RealSecondsPerGameDay <= 0.0f)
	{
		return;
	}

	// Every 1 seconds in real time, how many hours will the in-game time tick over
	const float HoursPerRealSecond = 24.0f / RealSecondsPerGameDay;
	CurrentHour += DeltaTime * HoursPerRealSecond;

	if (CurrentHour >= 24.0f)
	{
		CurrentHour -= 24.0f; // Repeat a day cycle

		CurrentDay++;
		OnNewDayStarted.Broadcast(CurrentDay);
	}

	UpdateSunRotation();
	OnTimeChanged.Broadcast(CurrentHour);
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
	// Jumping days skips midnight, so bump the day manually
	CurrentDay++;
	OnNewDayStarted.Broadcast(CurrentDay);
	SetTimeOfDay(NewHour);
}
