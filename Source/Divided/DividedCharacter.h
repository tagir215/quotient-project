// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "Components/TextRenderComponent.h"
#include "DividedCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDivision, float, Dividend, float, Divisor);

UCLASS(config=Game)
class ADividedCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Pawn mesh: 1st person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category=Mesh, meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* Mesh1P;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

	/** MappingContext */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Input, meta=(AllowPrivateAccess = "true"))
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Input, meta=(AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* LookAction;


	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* SelectDividendAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* SelectDivisorAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* ClearAction;
	
public:
	ADividedCharacter();

	virtual void Tick(float deltaTime) override;
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Quotient, meta = (AllowPrivateAccess = "true"))
	float Quotient;

	UFUNCTION(BlueprintCallable)
	void LockSolution();

	UFUNCTION(BlueprintCallable)
	void FinalizeSolution();

	UFUNCTION(BlueprintCallable)
	void ResetSolution();

	UPROPERTY()
	FOnDivision OnDivision;

protected:
	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	/** Check if pointing at something */
	UFUNCTION(BlueprintCallable)
	void HighLight(UStaticMeshComponent* MeshComponent, FVector HitLocation);

	/** Selects Divident */
	void SelectA();

	/** Selects Divisor */
	void SelectB();

	bool CheckLineDoesntIntersect(bool IsA);

	void Clear();

protected:
	// APawn interface
	virtual void NotifyControllerChanged() override;
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	// End of APawn interface

public:
	/** Returns Mesh1P subobject **/
	USkeletalMeshComponent* GetMesh1P() const { return Mesh1P; }
	/** Returns FirstPersonCameraComponent subobject **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Design")
	float ScaleDivisor = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Design")
	float MaxScalorDistance = 1000;

private:


	float GetDrawScale(const FVector& Point);

	TMap<uint64, FVector> SelectedPoints;
	TMap<uint64, FVector> CompletedPoints;

	struct CompletedLine {
		uint64 P1;
		uint64 P2;
	};

	TArray<CompletedLine> CompletedLines;
	int ToFinalizeCount = 0;

	uint8 ActivePoints = 0;
	FVector DividendP1;
	FVector DividendP2;
	FVector DivisorP1;
	FVector DivisorP2;

	FVector ClosestP;
	float ClosestPDist = BIG_NUMBER;
	const float MIN_DIST = 100000;
	bool BroadcastedDivisionEvent = false;

	UTextRenderComponent* Text;
};

