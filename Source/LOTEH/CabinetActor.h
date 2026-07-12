// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CabinetActor.generated.h"

class ADrawerActor;

UCLASS()
class LOTEH_API ACabinetActor : public AActor
{
	GENERATED_BODY()
	
public:
	ACabinetActor();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintCallable)
	TArray<ADrawerActor*> GetDrawers() const;

private:
	UPROPERTY(EditAnywhere, Category = "Cabinet")
	TArray<ADrawerActor*> Drawers;
};
