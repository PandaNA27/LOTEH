// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LOTEHAudioSettings.generated.h"

class UAudioLibrary;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "LOTEH Audio"))
class LOTEH_API ULotehAudioSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<UAudioLibrary> AudioLibrary;

	UPROPERTY(Config, EditAnywhere, Category = "Audio", meta = (ClampMin = "0.0"))
	float DefaultBGMFadeTime = 1.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DefaultBGMVolume = 1.0f;

	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	bool bBGMPlaysWhilePaused = false;
};

