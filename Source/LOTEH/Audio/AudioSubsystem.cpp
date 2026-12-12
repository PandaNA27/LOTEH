#include "AudioSubsystem.h"
#include "AudioLibrary.h"
#include "LOTEHAudioSettings.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(LogLotehAudio, Log, All);

void UAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadConfig();

	const ULotehAudioSettings* Settings = GetDefault<ULotehAudioSettings>();
	Library = Settings->AudioLibrary.LoadSynchronous();

	if (!Library)
	{
		UE_LOG(LogLotehAudio, Warning,
			TEXT("No Audio Library assigned. Set it in Project Settings -> LOTEH Audio."));
	}
}

void UAudioSubsystem::Deinitialize()
{
	if (IsValid(CurrentBGMComp))
	{
		CurrentBGMComp->Stop();
	}
	CurrentBGMComp = nullptr;

	// Stop all loop sfx
	for (auto& Pair : LoopingSFXComps)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->Stop();
		}
	}
	LoopingSFXComps.Empty();

	Library = nullptr;

	Super::Deinitialize();
}

UAudioSubsystem* UAudioSubsystem::Get(const UObject* WorldContextObject)
{
	if (!WorldContextObject || !GEngine)
	{
		return nullptr;
	}

	const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UAudioSubsystem>() : nullptr;
}

UWorld* UAudioSubsystem::GetAudioWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

void UAudioSubsystem::PlayBGM(ELotehBGM BGM, float FadeTime)
{
	UE_LOG(LogLotehAudio, Log, TEXT("PlayBGM requested: %s (Library=%s)"), *UEnum::GetValueAsString(BGM), *GetNameSafe(Library));

	const ULotehAudioSettings* Settings = GetDefault<ULotehAudioSettings>();
	if (FadeTime < 0.0f)
	{
		FadeTime = Settings->DefaultBGMFadeTime;
	}

	if (BGM == ELotehBGM::None)
	{
		StopBGM(FadeTime);
		return;
	}

	// Do nothing when the same bgm is playing
	if (BGM == CurrentBGM && IsValid(CurrentBGMComp) && CurrentBGMComp->IsPlaying())
	{
		return;
	}

	if (!Library)
	{
		UE_LOG(LogLotehAudio, Warning, TEXT("PlayBGM(%s) failed: no Audio Library."),
			*UEnum::GetValueAsString(BGM));
		StopBGM(FadeTime);
		return;
	}

	USoundBase* Sound = Library->FindBGM(BGM);
	if (!Sound)
	{
		UE_LOG(LogLotehAudio, Warning, TEXT("PlayBGM: %s not found in Audio Library."),
			*UEnum::GetValueAsString(BGM));
		StopBGM(FadeTime);
		return;
	}

	UWorld* World = GetAudioWorld();
	if (!World)
	{
		return;
	}

	// Fade out previous bgm and destroy
	if (IsValid(CurrentBGMComp))
	{
		CurrentBGMComp->FadeOut(FadeTime, 0.0f);
	}

	// Fade in new bgm
	UAudioComponent* NewComp = UGameplayStatics::CreateSound2D(World, Sound, Settings->DefaultBGMVolume * UserBGMVolume, 1.0f, 0.0f, nullptr, true, true);
	UE_LOG(LogLotehAudio, Log, TEXT("Playing BGM %s -> %s"), *UEnum::GetValueAsString(BGM), *GetNameSafe(Sound));

	if (NewComp)
	{
		NewComp->bIsUISound = Settings->bBGMPlaysWhilePaused;
		NewComp->FadeIn(FadeTime, 1.0f);
	}

	CurrentBGMComp = NewComp;
	CurrentBGM = NewComp ? BGM : ELotehBGM::None;
}

void UAudioSubsystem::StopBGM(float FadeTime)
{
	if (FadeTime < 0.0f)
	{
		FadeTime = GetDefault<ULotehAudioSettings>()->DefaultBGMFadeTime;
	}

	if (IsValid(CurrentBGMComp))
	{
		CurrentBGMComp->FadeOut(FadeTime, 0.0f);
	}

	CurrentBGMComp = nullptr;
	CurrentBGM = ELotehBGM::None;
}

void UAudioSubsystem::PlaySFX2D(ELotehSFX SFX, float VolumeMultiplier, float PitchMultiplier)
{
	USoundBase* Sound = Library ? Library->FindSFX(SFX) : nullptr;
	UWorld* World = GetAudioWorld();
	if (!Sound || !World)
	{
		UE_LOG(LogLotehAudio, Warning, TEXT("PlaySFX2D: %s not found."), *UEnum::GetValueAsString(SFX));
		return;
	}

	UGameplayStatics::PlaySound2D(World, Sound, VolumeMultiplier * UserSFXVolume, PitchMultiplier);
}

void UAudioSubsystem::PlaySFXAtLocation(ELotehSFX SFX, FVector Location, float VolumeMultiplier, float PitchMultiplier)
{
	USoundBase* Sound = Library ? Library->FindSFX(SFX) : nullptr;
	UWorld* World = GetAudioWorld();
	if (!Sound || !World)
	{
		UE_LOG(LogLotehAudio, Warning, TEXT("PlaySFXAtLocation: %s not found."), *UEnum::GetValueAsString(SFX));
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(World, Sound, Location, VolumeMultiplier * UserSFXVolume, PitchMultiplier);
}

void UAudioSubsystem::PlayLoopSFX(ELotehSFX SFX, float FadeInTime)
{
	TObjectPtr<UAudioComponent>* Found = LoopingSFXComps.Find(SFX);
	if (Found && IsValid(*Found) && (*Found)->IsPlaying())
	{
		return;
	}

	USoundBase* Sound = Library ? Library->FindSFX(SFX) : nullptr;
	UWorld* World = GetAudioWorld();
	if (!Sound || !World)
	{
		UE_LOG(LogLotehAudio, Warning, TEXT("PlayLoopSFX: %s not found."), *UEnum::GetValueAsString(SFX));
		return;
	}

	UAudioComponent* NewComp = UGameplayStatics::CreateSound2D(World, Sound, UserSFXVolume);
	if (NewComp)
	{
		NewComp->FadeIn(FadeInTime, 1.0f);
		LoopingSFXComps.Add(SFX, NewComp);
	}
}

void UAudioSubsystem::StopLoopSFX(ELotehSFX SFX, float FadeOutTime)
{
	TObjectPtr<UAudioComponent>* Found = LoopingSFXComps.Find(SFX);
	if (!Found)
	{
		return;
	}

	if (IsValid(*Found))
	{
		(*Found)->FadeOut(FadeOutTime, 0.0f);
	}

	LoopingSFXComps.Remove(SFX);
}

void UAudioSubsystem::SetBGMVolume(float NewVolume)
{
	UserBGMVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);

	if (IsValid(CurrentBGMComp))
	{
		const float BaseVolume = GetDefault<ULotehAudioSettings>()->DefaultBGMVolume;
		CurrentBGMComp->SetVolumeMultiplier(BaseVolume * UserBGMVolume);
	}
}

void UAudioSubsystem::SetSFXVolume(float NewVolume)
{
	UserSFXVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);

	for (auto& Pair : LoopingSFXComps)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->SetVolumeMultiplier(UserSFXVolume);
		}
	}
}

void UAudioSubsystem::SaveVolumeSettings()
{
	SaveConfig();
}