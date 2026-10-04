#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AudioLibrary.h" 
#include "AudioSubsystem.generated.h"

class UAudioComponent;

UCLASS()
class LOTEH_API UAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UAudioSubsystem* Get(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayBGM(ELotehBGM BGM, float FadeTime = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void StopBGM(float FadeTime = -1.0f);

	UFUNCTION(BlueprintPure, Category = "Audio")
	ELotehBGM GetCurrentBGM() const { return CurrentBGM; }

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlaySFX2D(ELotehSFX SFX, float VolumeMultiplier = 1.0f, float PitchMultiplier = 1.0f);

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlaySFXAtLocation(ELotehSFX SFX, FVector Location, float VolumeMultiplier = 1.0f, float PitchMultiplier = 1.0f);

private:
	UWorld* GetAudioWorld() const;

	UPROPERTY()
	TObjectPtr<UAudioLibrary> Library;

	UPROPERTY()
	TObjectPtr<UAudioComponent> CurrentBGMComp;

	ELotehBGM CurrentBGM = ELotehBGM::None;
};
