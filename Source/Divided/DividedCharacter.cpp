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

struct Line {
	FVector P1;
	FVector P2;
	FVector N;
	FVector T;
};

struct Face {
	TArray<Line> Lines;
	FVector N;
	FVector B;
	FVector B2;
	FVector C;

	void SetCenter() {
		float Count = 0;
		FVector Center(0, 0, 0);
		for (auto& l : Lines) {
			Center += l.P1;
			Center += l.P2;
			Count += 2;
		}
		Center /= Count;
		C = Center;
	}

	void SetBottom() {
		FVector Bottom(0, 0, BIG_NUMBER);
		FVector Bottom2nd(0, 0, BIG_NUMBER);
		for (int i = 0; i < Lines.Num(); ++i) {
			const Line& L = Lines[i];

			const FVector& Lower = L.P1.Z < L.P2.Z ? L.P1 : L.P2;
			const FVector& Higher = L.P1.Z < L.P2.Z ? L.P2 : L.P1;

			if (Lower.Z <= Bottom.Z && Higher.Z <= Bottom2nd.Z) {
				Bottom = Lower;
				Bottom2nd = Higher;
			}
		}
		B = Bottom;
		B2 = Bottom2nd;
	}
};

uint32 GetKey(const Line& Line) {
	uint32 x = static_cast<uint32>((Line.N.X + 1.0f) * 127.5f);
	uint32 y = static_cast<uint32>((Line.N.Y + 1.0f) * 127.5f);
	uint32 z = static_cast<uint32>((Line.N.Z + 1.0f) * 127.5f);

	uint32 key = (x << 16) | (y << 8) | z;
	return key;
}


uint64 Morton(uint32 x, uint32 y, uint32 z) {
	x = (x | (x << 16)) & 0x030000FF;
	x = (x | (x << 8)) & 0x0300F00F;
	x = (x | (x << 4)) & 0x030C30C3;
	x = (x | (x << 2)) & 0x09249249;

	y = (y | (y << 16)) & 0x030000FF;
	y = (y | (y << 8)) & 0x0300F00F;
	y = (y | (y << 4)) & 0x030C30C3;
	y = (y | (y << 2)) & 0x09249249;

	z = (z | (z << 16)) & 0x030000FF;
	z = (z | (z << 8)) & 0x0300F00F;
	z = (z | (z << 4)) & 0x030C30C3;
	z = (z | (z << 2)) & 0x09249249;

	return x | (y << 1) | (z << 2);
}

uint64 GetKey(const FVector& Vec) {
	return Morton(Vec.X, Vec.Y, Vec.Z);
}

void ADividedCharacter::Tick(float deltaTime)
{
	Super::Tick(deltaTime);


	float r = 8;
	float sA = GetDrawScale((DividendP1 + DividendP2) * 0.5f);
	if ((ActivePoints & 0b00000001) == 0b00000001) {
		DrawDebugSphere(GetWorld(), DividendP1, r * sA, 0, FColor::Orange);
	}
	if ((ActivePoints & 0b00000010) == 0b00000010) {
		DrawDebugSphere(GetWorld(), DividendP2, r * sA, 0, FColor::Orange);
	}
	if ((ActivePoints & 0b00000011) == 0b00000011) {
		DrawDebugLine(GetWorld(), DividendP1, DividendP2, FColor::Orange, false, 0, 100, 3 * sA);
	}

	float sB = GetDrawScale((DivisorP1 + DivisorP2) * 0.5f);
	if ((ActivePoints & 0b00000100) == 0b00000100) {
		DrawDebugSphere(GetWorld(), DivisorP1, r * sB, 0, FColor::Blue);
	}
	if ((ActivePoints & 0b00001000) == 0b00001000) {
		DrawDebugSphere(GetWorld(), DivisorP2, r * sB, 0, FColor::Blue);
	}
	if ((ActivePoints & 0b00001100) == 0b00001100) {
		DrawDebugLine(GetWorld(), DivisorP1, DivisorP2, FColor::Blue, false, 0, 100, 3 * sB);
	}

	if ((ActivePoints & 0b00001111) == 0b00001111) {
		if (!BroadcastedDivisionEvent) {
			float l1 = FVector::Distance(DividendP1, DividendP2);
			float l2 = FVector::Distance(DivisorP1, DivisorP2);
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


	for (const CompletedLine& completedLine : CompletedLines) {
		FVector P1 = CompletedPoints[completedLine.P1];
		FVector P2 = CompletedPoints[completedLine.P2];
		DrawDebugLine(GetWorld(), P1, P2, FColor::FromHex("#808080"), false, 0, 10, 3);
	}
}

void ADividedCharacter::BeginPlay()
{
	Super::BeginPlay();
	Text = FindComponentByClass<UTextRenderComponent>();
}

void ADividedCharacter::LockSolution()
{
	uint64 KeyA1 = GetKey(DividendP1);
	uint64 KeyA2 = GetKey(DividendP2);
	uint64 KeyB1 = GetKey(DivisorP1);
	uint64 KeyB2 = GetKey(DivisorP2);
	CompletedPoints.FindOrAdd(KeyA1) = DividendP1;
	CompletedPoints.FindOrAdd(KeyA2) = DividendP2;
	CompletedPoints.FindOrAdd(KeyB1) = DivisorP1;
	CompletedPoints.FindOrAdd(KeyB2) = DivisorP2;
	CompletedLines.Add(CompletedLine(KeyA1, KeyA2));
	CompletedLines.Add(CompletedLine(KeyB1, KeyB2));
	ToFinalizeCount += 2;

	Clear();
}

void ADividedCharacter::FinalizeSolution()
{
	ToFinalizeCount = 0;
}

void ADividedCharacter::ResetSolution()
{
	for (int i = 0; i < ToFinalizeCount; ++i) {
		uint64 key1 = CompletedLines.Last().P1;
		uint64 key2 = CompletedLines.Last().P2;
		int Num = CompletedLines.Num();
		CompletedLines.RemoveAt(Num - 1);
		CompletedPoints.Remove(key1);
		CompletedPoints.Remove(key2);
	}
	ToFinalizeCount = 0;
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

float ADividedCharacter::GetDrawScale(const FVector& Point)
{
	float D = FVector::Distance(Point, GetActorLocation());
	float Dist = D < MaxScalorDistance ? D : MaxScalorDistance;
	return Dist / ScaleDivisor;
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

float PointDistanceToLine(FVector Point, Line Line) {
	FVector PDir1 = Point - Line.P1;
	FVector PDir2 = Point - Line.P2;
	if (PDir1.Dot(PDir2) > 0)
		return BIG_NUMBER;

	FVector LineDir = Line.P2 - Line.P1;
	LineDir.Normalize();
	FVector PointDir = Point - Line.P1;
	FVector Projection = PointDir.Dot(LineDir) * LineDir;

	return (Point - (Line.P1 + Projection)).Size();
}


const FVector GetIntersectPoint(Line& LineA, Line& LineB) {
	FVector Result;
	return Result;
}

FVector2D FVectorTo2D(const FVector& Vec, const Face& Face) {
	FVector Center = Face.C;
	FVector ArbitaryPoint = Face.Lines[0].P1;
	FVector Xline = Face.B - Face.B2;
	FVector Yline = FVector::CrossProduct(Xline, Face.N);
	Xline.Normalize();
	Yline.Normalize();
	float x = Xline.Dot(Vec);
	float y = Yline.Dot(Vec);
	return FVector2D(x, y);
}

void ADividedCharacter::HighLight(UStaticMeshComponent* MeshComponent, FVector HitLocation)
{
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

	TMap<uint32, Face> FaceMap;
	for (Line& Line : Lines) {
		uint32 key = GetKey(Line);
		Face& Face = FaceMap.FindOrAdd(key);
		Face.N = Line.N;
		Line.T = Line.P2 - Line.P1;
		Line.T.Normalize();
		Face.Lines.Add(Line);
	}

	for (TPair<uint32, Face>& Pair : FaceMap) {
		Pair.Value.SetBottom();
		Pair.Value.SetCenter();
	}



	float MinDist = BIG_NUMBER;
	Line ClosestLine;
	for (int i = 0; i < Lines.Num(); ++i) {
		float Dist = PointDistanceToLine(HitLocation, Lines[i]);
		if (Dist < MinDist) {
			MinDist = Dist;
			ClosestLine = Lines[i];
		}
	}

	DrawDebugSphere(
		GetWorld(),
		HitLocation,
		0.5f * GetDrawScale(HitLocation),
		10,
		FColor::Yellow
	);

	uint64 key = GetKey(ClosestLine);

	const Face& Face = FaceMap[key];
	const FVector CenterFace = Face.C;


	TArray<Line>FilteredLines;
	TMap<uint64, FVector> PointMap;


	//FVector Center;
	for (int i = 0; i < Face.Lines.Num(); ++i) {

		TArray<FVector2D> IntersectPoints;

		FVector2D BoundA1 = FVectorTo2D(Face.Lines[i].P1, Face);
		FVector2D BoundA2 = FVectorTo2D(Face.Lines[i].P2, Face);
		FVector2D CenterA2D = (BoundA1 + BoundA2) * 0.5f;
		FVector Perp = FVector::CrossProduct(Face.Lines[i].T, Face.N);
		FVector2D LineA = FVectorTo2D(Perp, Face);

		bool isVertical1 = FMath::IsNearlyZero(LineA.X);
		float k1 = 0;
		float c1 = 0;

		if (!isVertical1) {
			k1 = LineA.Y / LineA.X;
		}
		c1 = CenterA2D.Y - k1 * CenterA2D.X;

		for (int j = 0; j < Face.Lines.Num(); ++j) {
			if (i == j) continue;

			FVector2D BoundB1 = FVectorTo2D(Face.Lines[j].P1, Face);
			FVector2D BoundB2 = FVectorTo2D(Face.Lines[j].P2, Face);
			FVector2D CenterB2D = (BoundB1 + BoundB2) * 0.5f;
			FVector2D LineB = FVectorTo2D(Face.Lines[j].T, Face);

			bool isVertical2 = FMath::IsNearlyZero(LineB.X);

			if (isVertical1 && isVertical2) {
				continue;
			}

			float k2 = 0;
			float c2 = 0;

			if (!isVertical2) {
				k2 = LineB.Y / LineB.X;
			}
			c2 = CenterB2D.Y - k2 * CenterB2D.X;

			float IntersectX, IntersectY;

			if (!isVertical1) {
				float divider = k1 - k2;
				if (FMath::Abs(divider) <= 0.01f)
					continue;
				else
					IntersectX = (c2 - c1) / divider;
			}
			else {
				IntersectX = CenterA2D.X;
			}
			if (isVertical2) {
				IntersectX = CenterB2D.X;
			}

			if (!isVertical1)
				IntersectY = k1 * IntersectX + c1;
			else
				IntersectY = k2 * IntersectX + c2;

			FVector2D Intersect = { IntersectX, IntersectY };
			FVector2D Dir1 = Intersect - BoundB1;
			FVector2D Dir2 = Intersect - BoundB2;

			float dot = Dir1.Dot(Dir2);
			if (dot > 1) {
				continue;
			}

			IntersectPoints.Add(Intersect);
		}

		FVector2D DebugCenter = FVectorTo2D(Face.C, Face);

		bool PositiveDot = false;
		bool NegativeDot = false;
		for (FVector2D& Vec : IntersectPoints) {
			FVector2D LineVec = Vec - CenterA2D;
			float dot = LineA.Dot(LineVec);
			if (dot > 1.01f)
				PositiveDot = true;
			else if (dot < -1.01f)
				NegativeDot = true;
		}

		Line Line = Face.Lines[i];

		FColor Color = PositiveDot && NegativeDot ? FColor::Red : FColor::Cyan;
		if (PositiveDot && NegativeDot) continue;

		FilteredLines.Add(Line);

		//DrawDebugLine(
		//	GetWorld(),
		//	Line.P1,
		//	Line.P2,
		//	Color,
		//	false,           // Persistent (false means it disappears after the duration)
		//	0.1f,            // Duration in seconds
		//	0,               // Depth priority (0 = default)
		//	2.0f             // Line thickness
		//);
	}

	TArray<int> Removed;

	for (int i = 0; i < FilteredLines.Num(); ++i) {
		Line& LineA = FilteredLines[i];
		if (Removed.Contains(i)) continue;

		for (int j = 0; j < FilteredLines.Num(); ++j) {
			if (Removed.Contains(j)) continue;

			Line& LineB = FilteredLines[j];

			if (FVector::PointsAreSame(LineA.P2, LineB.P1)) {
				FVector DirA = LineA.P2 - LineA.P1;
				FVector DirB = LineB.P1 - LineB.P2;
				DirA.Normalize();
				DirB.Normalize();
				if (DirA.Dot(DirB) <= -0.5f) {
					Removed.Add(j);
					LineA.P2 = LineB.P2;
				}
			}
		}
	}

	for (int i = FilteredLines.Num(); i >= 0; --i) {
		if (Removed.Contains(i)) {
			FilteredLines.RemoveAt(i);
		}
	}


	for (Line& Line : FilteredLines) {
		uint64 PointKey1 = GetKey(Line.P1);
		uint64 PointKey2 = GetKey(Line.P2);
		PointMap.FindOrAdd(PointKey1) = Line.P1;
		PointMap.FindOrAdd(PointKey2) = Line.P2;
	}


	FVector ClosestPoint;
	float ClosestDist = BIG_NUMBER;
	for (TPair<uint64, FVector>Pair : PointMap) {
		//DrawDebugSphere(
		//	GetWorld(),
		//	Pair.Value,
		//	2,
		//	0,
		//	FColor::Blue
		//);

		float Dist = FVector::DistSquared(Pair.Value, HitLocation);
		if (Dist < ClosestDist) {
			ClosestPoint = Pair.Value;
			ClosestDist = Dist;
		}
	}

	ClosestP = ClosestPoint;
	ClosestPDist = ClosestDist;

	if (ClosestDist < MIN_DIST) {
		DrawDebugSphere(
			GetWorld(),
			ClosestPoint,
			4 * GetDrawScale(ClosestPoint),
			0,
			FColor::Yellow
		);
	}

}

void ADividedCharacter::SelectA()
{
	if (ClosestPDist >= MIN_DIST) {
		return;
	}
	uint64 Key = GetKey(ClosestP);
	if (SelectedPoints.Contains(Key) || CompletedPoints.Contains(Key)) {
		return;
	}

	if (ActivePoints & (1 << 1)) {
		return;
	}

	if (ActivePoints & 1) {
		// check it doesn't intersect other completed lines
		if (!CheckLineDoesntIntersect(true))
			return;

		ActivePoints |= (1 << 1);
		DividendP2 = ClosestP;
	}
	else {
		ActivePoints |= 1;
		DividendP1 = ClosestP;
	}

	SelectedPoints.FindOrAdd(Key) = ClosestP;
}

void ADividedCharacter::SelectB()
{
	if (ClosestPDist >= MIN_DIST) {
		return;
	}
	uint64 Key = GetKey(ClosestP);
	if (SelectedPoints.Contains(Key) || CompletedPoints.Contains(Key)) {
		return;
	}

	if (ActivePoints & (1 << 3)) {
		return;
	}

	if (ActivePoints & (1 << 2)) {
		if (!CheckLineDoesntIntersect(false))
			return;

		ActivePoints |= (1 << 3);
		DivisorP2 = ClosestP;
	}
	else {
		ActivePoints |= (1 << 2);
		DivisorP1 = ClosestP;
	}

	SelectedPoints.FindOrAdd(Key) = ClosestP;
}

bool ADividedCharacter::CheckLineDoesntIntersect(bool IsA)
{
	FVector TestLineA;
	FVector TestLineB;
	if (IsA) {
		TestLineA = DividendP1;
		TestLineB = ClosestP;
	}
	else {
		TestLineA = DivisorP1;
		TestLineB = ClosestP;
	}

	bool Intersects = false;
	FVector IntersectPoint;
	for (CompletedLine& line : CompletedLines) {
		FVector LineA = CompletedPoints[line.P1];
		FVector LineB = CompletedPoints[line.P2];
		DividedMathUtility::IntersectBetweenLines(TestLineA, TestLineB, LineA, LineB, &Intersects, &IntersectPoint);
		if (Intersects) {
			DrawDebugSphere(GetWorld(), IntersectPoint, 5.0f, 10, FColor::Red, false, 40, 20);
			return false;
		}
	}
	bool CheckOther = false;
	FVector OtherA, OtherB;
	if (IsA) {
		if ((ActivePoints & 0b00001100) == 0b00001100) 
			CheckOther = true;
		else 
			return true;
		OtherA = DivisorP1;
		OtherB = DivisorP2;
	}
	else {
		if ((ActivePoints & 0b00000011) == 0b00000011) 
			CheckOther = true;
		else 
			return true;
		OtherA = DividendP1;
		OtherB = DividendP2;
	}

	if (CheckOther) {
		DividedMathUtility::IntersectBetweenLines(TestLineA, TestLineB, OtherA, OtherB, &Intersects, &IntersectPoint);
		if (Intersects) {
			DrawDebugSphere(GetWorld(), IntersectPoint, 5.0f, 10, FColor::Red, false, 40, 20);
			return false;
		}
	}
	return true;
}

void ADividedCharacter::Clear()
{
	SelectedPoints.Empty();
	ActivePoints &= 0;
}

