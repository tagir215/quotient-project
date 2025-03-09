// Copyright Epic Games, Inc. All Rights Reserved.

#include "DividedCharacter.h"
#include "DividedProjectile.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Public/DividedMathUtility.h"
#include "Engine/LocalPlayer.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

//////////////////////////////////////////////////////////////////////////
// ADividedCharacter

ADividedCharacter::ADividedCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
		
	// Create a CameraComponent	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCameraComponent->SetupAttachment(GetCapsuleComponent());
	FirstPersonCameraComponent->SetRelativeLocation(FVector(-10.f, 0.f, 60.f)); // Position the camera
	FirstPersonCameraComponent->bUsePawnControlRotation = true;

	// Create a mesh component that will be used when being viewed from a '1st person' view (when controlling this pawn)
	Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh1P"));
	Mesh1P->SetOnlyOwnerSee(true);
	Mesh1P->SetupAttachment(FirstPersonCameraComponent);
	Mesh1P->bCastDynamicShadow = false;
	Mesh1P->CastShadow = false;
	Mesh1P->SetRelativeLocation(FVector(-30.f, 0.f, -150.f));

}



void ADividedCharacter::Tick(float deltaTime)
{
	Super::Tick(deltaTime);

	Renderer->RenderSelectionState(SelectionState, this);

	if ((SelectionState.ActivePoints & 0b00001111) == 0b00001111) {
		if (!BroadcastedDivisionEvent) {
			float l1 = FVector::Distance(SelectionState.DividendP1, SelectionState.DividendP2);
			float l2 = FVector::Distance(SelectionState.DivisorP1, SelectionState.DivisorP2);
			float value = l1 / l2;
			Quotient = value;
			Text->SetText(FText::FromString(FString::SanitizeFloat(value)));
			OnDivision.Broadcast(l1, l2);
			BroadcastedDivisionEvent = true;
		}
	}
	else {
		BroadcastedDivisionEvent = false;
	}


	for (const Line& CompletedLine : SelectionState.CompletedLines) {
		FVector P1 = CompletedLine.P1;
		FVector P2 = CompletedLine.P2;
		Renderer->RenderLine(P1, P2, ELineType::COMPLETED, this);
	}

	for (const Line& activeLine : SelectionState.ActiveFaceLines) {
		FVector P1 = activeLine.P1;
		FVector P2 = activeLine.P2;
		Renderer->RenderLine(P1, P2, ELineType::FACE_LINE, this);
	}
	SelectionState.ActiveFaceLines.Empty();
}

void ADividedCharacter::BeginPlay()
{
	Super::BeginPlay();
	Text = FindComponentByClass<UTextRenderComponent>();
}

void ADividedCharacter::LockSolution()
{
	SelectionHandler.LockSolution(&SelectionState);
}

void ADividedCharacter::FinalizeSolution()
{
	SelectionHandler.FinalizeSolution(&SelectionState);
}

void ADividedCharacter::ResetSolution()
{
	SelectionHandler.ResetSolution(&SelectionState);
}


//////////////////////////////////////////////////////////////////////////// Input

void ADividedCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// Add Input Mapping Context
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void ADividedCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ADividedCharacter::Move);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ADividedCharacter::Look);

		EnhancedInputComponent->BindAction(SelectDividendAction, ETriggerEvent::Started, this, &ADividedCharacter::SelectA);
		EnhancedInputComponent->BindAction(SelectDivisorAction, ETriggerEvent::Started, this, &ADividedCharacter::SelectB);
		EnhancedInputComponent->BindAction(ClearAction, ETriggerEvent::Completed, this, &ADividedCharacter::Clear);
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void ADividedCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// add movement 
		AddMovementInput(GetActorForwardVector(), MovementVector.Y);
		AddMovementInput(GetActorRightVector(), MovementVector.X);
	}
}

void ADividedCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}


void ADividedCharacter::HighLight(UStaticMeshComponent* MeshComponent, FVector HitLocation, FVector HitNormal)
{
	Renderer->RenderInspectedPoint(HitLocation, this);

	FStaticMeshLODResources* LODResources = &MeshComponent->GetStaticMesh()->GetRenderData()->LODResources[0];
	FPositionVertexBuffer* Buffer = &LODResources->VertexBuffers.PositionVertexBuffer;
	FIndexArrayView IndexArray = LODResources->IndexBuffer.GetArrayView();

	const int32 Num = IndexArray.Num();
	const FTransform Transform = MeshComponent->GetOwner()->GetActorTransform();

	TArray<Line> Lines;

	// Gets all lines
	for (int i = 0; i < Num; i += 3) {
		uint32 v1 = IndexArray[i];
		uint32 v2 = IndexArray[i + 1];
		uint32 v3 = IndexArray[i + 2];

		FVector3f LocalVerticesF1 = Buffer->VertexPosition(v1);
		FVector3f LocalVerticesF2 = Buffer->VertexPosition(v2);
		FVector3f LocalVerticesF3 = Buffer->VertexPosition(v3);
		FVector LocalVertex1(LocalVerticesF1.X, LocalVerticesF1.Y, LocalVerticesF1.Z);
		FVector LocalVertex2(LocalVerticesF2.X, LocalVerticesF2.Y, LocalVerticesF2.Z);
		FVector LocalVertex3(LocalVerticesF3.X, LocalVerticesF3.Y, LocalVerticesF3.Z);

		FVector WorldLocation1 = Transform.TransformPosition(LocalVertex1);
		FVector WorldLocation2 = Transform.TransformPosition(LocalVertex2);
		FVector WorldLocation3 = Transform.TransformPosition(LocalVertex3);

		FVector Dir1 = WorldLocation2 - WorldLocation1;
		FVector Dir2 = WorldLocation3 - WorldLocation2;
		FVector Normal = FVector::CrossProduct(Dir2, Dir1).GetSafeNormal();

		Lines.Add({ WorldLocation1, WorldLocation2, Normal });
		Lines.Add({ WorldLocation1, WorldLocation3, Normal });
		Lines.Add({ WorldLocation2, WorldLocation3, Normal });
	}

	SelectionHandler.HandleInteract(&SelectionState, GetWorld(), HitLocation, HitNormal, Lines);

}

void ADividedCharacter::SelectA()
{
	SelectionHandler.SelectA(&SelectionState, GetWorld());
}

void ADividedCharacter::SelectB()
{
	SelectionHandler.SelectB(&SelectionState, GetWorld());
}


void ADividedCharacter::Clear()
{
	SelectionHandler.Clear(&SelectionState);
}

