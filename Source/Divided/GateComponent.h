// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SphereComponent.h"
#include "DividedCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "GateComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnOpen, float, Dividend, float, Divisor);

/**
 * 
 */
UCLASS(Blueprintable, BlueprintType, ClassGroup= (Custom), meta = (BlueprintSpawnableComponent))
class DIVIDED_API UGateComponent : public USphereComponent
{
	GENERATED_BODY()
	
public:
	UGateComponent();

	UFUNCTION()
	void Open(float Dividend, float Divisor);

	/** Delegate to whom anyone can subscribe to receive this event */
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnOpen OnOpen;


	void BeginPlay() override;

	UFUNCTION()
	void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Design")
	float GateQuotient;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Design")
	float GateDividend;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Design")
	float GateDivisor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Design")
	bool GateIsStrict = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Design")
	float Multiplier = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Design")
	float Epsilon = 0.01f;

private:

};

