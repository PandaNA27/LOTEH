#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AudioLibrary.h" 
#include "AudioSubsystem.generated.h"

class UAudioComponent;

UCLASS(Config = GameUserSettings)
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

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayLoopSFX(ELotehSFX SFX, float FadeInTime = 0.1f);

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void StopLoopSFX(ELotehSFX SFX, float FadeOutTime = 0.1f);

	UFUNCTION(BlueprintCallable, Category = "Audio|Volume")
	void SetBGMVolume(float NewVolume);

	UFUNCTION(BlueprintCallable, Category = "Audio|Volume")
	void SetSFXVolume(float NewVolume);

	UFUNCTION(BlueprintPure, Category = "Audio|Volume")
	float GetBGMVolume() const { return UserBGMVolume; }

	UFUNCTION(BlueprintPure, Category = "Audio|Volume")
	float GetSFXVolume() const { return UserSFXVolume; }

	UFUNCTION(BlueprintCallable, Category = "Audio|Volume")
	void SaveVolumeSettings();

private:
	UWorld* GetAudioWorld() const;

	UPROPERTY()
	TObjectPtr<UAudioLibrary> Library;

	UPROPERTY()
	TObjectPtr<UAudioComponent> CurrentBGMComp;

	ELotehBGM CurrentBGM = ELotehBGM::None;

	UPROPERTY()
	TMap<ELotehSFX, TObjectPtr<UAudioComponent>> LoopingSFXComps;

	UPROPERTY(Config)
	float UserBGMVolume = 1.0f;

	UPROPERTY(Config)
	float UserSFXVolume = 1.0f;
};
