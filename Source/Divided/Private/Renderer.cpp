// Fill out your copyright notice in the Description page of Project Settings.

#include "Renderer.h"
#include "GameFramework/HUD.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "DividedMathUtility.h"

URenderer::URenderer()
{
}

void URenderer::Init(ACharacter* Character)
{
}



float URenderer::GetDrawScale(const FVector& Point, ACharacter* Character)
{
	float D = FVector::Distance(Point, Character->GetActorLocation());
	float Dist = D < MaxScalorDistance ? D : MaxScalorDistance;
	return Dist / ScaleDivisor;
}

void URenderer::RenderLine(const FVector& P1, const FVector& P2, ELineType Type, ACharacter* Character, ELineType PrevType)
{
	int DepthPriority1 = 10;
	int DepthPriority2 = 0;
	if (Type == ELineType::ACTIVE_FACE_LINE) {
		float s1 = GetDrawScale(P1, Character);
		float s2 = GetDrawScale(P2, Character);
		DrawDebugSphere(Character->GetWorld(), P1, 1 * s1, 10, FColor::White, false, 0);
		DrawDebugSphere(Character->GetWorld(), P2, 1 * s2, 10, FColor::White, false, 0);
	}
	else if (Type == ELineType::COMPLETED) {
		if (PrevType == ELineType::DIVIDEND) {
			//DrawDebugLine(GetWorld(), P1, P2, FColor::Orange, false, 0, DepthPriority2, 3);
		}
		else if(PrevType == ELineType::DIVISOR){
			//DrawDebugLine(GetWorld(), P1, P2, FColor::Blue, false, 0, DepthPriority2, 3);
		}
		else {
			//DrawDebugLine(GetWorld(), P1, P2, FColor::White, false, 0, DepthPriority2, 3);
		}
	}
	else if (Type == ELineType::ACTIVATOR) {
		DrawDebugLine(GetWorld(), P1, P2, FColor::White, false, 0, DepthPriority2, 2);
	}
	else if (Type == ELineType::GROUP_COMPLETED) {
		DrawDebugLine(GetWorld(), P1, P2, FColor::White, true, INFINITY, DepthPriority2, 20);
	}
	else if (Type == ELineType::DIVIDEND) {
		//float s1 = GetDrawScale(P1, Character);
		//float s2 = GetDrawScale(P2, Character);
		//DrawDebugLine(GetWorld(), P1, P2, FColor::Orange, false, 0, DepthPriority1, 3 * ((s1 + s2) * 0.5f));
	}
	else if (Type == ELineType::DIVISOR) {
		//float s1 = GetDrawScale(P1, Character);
		//float s2 = GetDrawScale(P2, Character);
		//DrawDebugLine(GetWorld(), P1, P2, FColor::Blue, false, 0, DepthPriority1, 3 * ((s1 + s2) * 0.5f));
	}

}

void URenderer::UpdateALines(const Line& Line, ACharacter* Character)
{
	// Create the main lines 
	if (!LineMap.Contains(Line.Id) && !Line.ShouldBeDeleted){
		ELineType Type = Line.Type;
		if (Line.Type == ELineType::COMPLETED) {
			Type = Line.PreviousType;
		}
		ALine* RenderLine = CreateALine(Line.P1, Line.P2, Type, Character);
		if (RenderLine == nullptr)
			return;
		RenderLine->Text = Character->GetWorld()->SpawnActor<AMyTextRenderActor>();
		RenderLine->Text->SetLineText(Line);

		LineMap.Add(Line.Id, { RenderLine });
	}

	if (LineMap.Contains(Line.Id) && Line.ShouldBeDeleted) {
		TArray<ALine*> RenderLines = LineMap[Line.Id];
		for (ALine* RenderLine : RenderLines) {
			if(RenderLine->Text != nullptr)
				RenderLine->Text->Destroy();
			RenderLine->Destroy();
		}
		LineMap.FindAndRemoveChecked(Line.Id);
	}
}

ALine* URenderer::CreateALine(const FVector& P1, const FVector& P2, ELineType Type, ACharacter* Character)
{
	ALine* RenderLine = Character->GetWorld()->SpawnActor<ALine>();

	FColor Color;
	UMaterialInstanceDynamic* Material = nullptr;
	float r = 1.1f;

	if (Type == ELineType::DIVIDEND) {
		Material = UMaterialInstanceDynamic::Create(LineMaterial, RenderLine);
		Color = LineAColor;
		Material->SetVectorParameterValue(FName("Color"), FVector(Color.R, Color.G, Color.B));
		r = ProblemLineThickness;
	}
	else if (Type == ELineType::DIVISOR) {
		Material = UMaterialInstanceDynamic::Create(LineMaterial, RenderLine);
		Color = LineBColor;
		Material->SetVectorParameterValue(FName("Color"), FVector(Color.R, Color.G, Color.B));
		r = ProblemLineThickness;
	}
	else if (Type == ELineType::ACTIVATOR) {
		Material = UMaterialInstanceDynamic::Create(ActivatorMaterial, RenderLine);
		r = ConnectingLineThickness;
	}
	else {
		return nullptr;
	}

	RenderLine->Mesh = NewObject<UStaticMeshComponent>(RenderLine);
	RenderLine->Mesh->SetStaticMesh(LineMesh);
	RenderLine->Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RenderLine->Mesh->SetGenerateOverlapEvents(false);

	float Length = FVector::Distance(P1, P2);
	float scale = 0.01f;
	RenderLine->Mesh->SetWorldScale3D({ scale * r, scale * r,Length * 0.01f });
	FVector Center = (P1 + P2) * 0.5f;
	RenderLine->Mesh->SetWorldLocation(Center);
	FVector Dir = P2 - P1;
	Dir.Normalize();
	FQuat RotationQuat = FRotationMatrix::MakeFromZ(Dir).ToQuat();
	RenderLine->Mesh->SetWorldRotation(RotationQuat);

	RenderLine->Mesh->SetMaterial(0, Material);
	RenderLine->Mesh->RegisterComponent();

	return RenderLine;
}


void URenderer::RenderAllLines(const TArray<Line>& Lines, ACharacter* Character)
{
	for (const Line& Line : Lines) {
		FVector P1 = Line.P1 + Line.N;
		FVector P2 = Line.P2 + Line.N;
		RenderLine(P1, P2, Line.Type, Character, Line.PreviousType);

		UpdateALines(Line, Character);

		if (Line.Type == ELineType::DIVIDEND || Line.Type == ELineType::DIVISOR) {
			CreateConnectingLines(Line, Character, Line.Type);
		}
		else if (Line.PreviousType == ELineType::DIVIDEND || Line.PreviousType == ELineType::DIVISOR) {
			CreateConnectingLines(Line, Character, Line.PreviousType);
		}


	}
}

void URenderer::CreateConnectingLines(const Line& Line, ACharacter* Character, ELineType LineType)
{
	if (!LineMap.Contains(Line.Id))
		return;

	if (LineMap[Line.Id].Num() > 1 || Line.ShouldBeDeleted)
		return;

	const float EnergyBallOffsetZ = -0;
	const float EnergyBallOffsetY = 0;
	const float DistBetweenPoints = 50;
	const float RayHeight = 50;
	const float LedgeMargin = 1;
	const float Thickness = 1.3f;
	const int PointOffset = 11;
	const float LedgeOffset = -3;

	FVector LineP = Line.P1.Z < Line.P2.Z ? Line.P1 : Line.P2;
	FVector PuzzleP = Line.PuzzleP;
	PuzzleP += FVector(0, EnergyBallOffsetY, EnergyBallOffsetZ);
	float Dist = FVector::Distance(LineP, PuzzleP);
	FColor Color = LineType == ELineType::DIVIDEND ? FColor::Orange : FColor::Blue;
	FVector LastStartPoint = LineP;
	FVector LastDrawPoint = LineP;

	bool FlatSurface = true;
	bool LastWasEdge = false;

	for (int i = 0; i < 300; ++i) {
		FVector Dir3D = PuzzleP - LastStartPoint;
		FVector Dir2D = FVector(Dir3D.X, Dir3D.Y, 0);
		float CurrentDistanceToTheEnd = Dir3D.Length();
		if (CurrentDistanceToTheEnd < 70) {
			//DrawDebugLine(Character->GetWorld(), LastDrawPoint, PuzzleP, Color, false, 0, Thickness);
			ALine* RenderLine = CreateALine(LastDrawPoint, PuzzleP, ELineType::ACTIVATOR, Character);
			break;
		}
		Dir2D.Normalize();
		float absX = FMath::Abs(Dir2D.X);
		float absY = FMath::Abs(Dir2D.Y);
		if (absX > absY) {
			Dir2D = FVector(Dir2D.X / absX, 0, 0);
		}
		else {
			Dir2D = FVector(0, Dir2D.Y / absY, 0);
		}

		float DistBetweenPointsCurrent = LastWasEdge ? LedgeMargin : CurrentDistanceToTheEnd * 0.4f + DistBetweenPoints;

		FVector NextStartPoint = LastStartPoint + Dir2D * DistBetweenPointsCurrent + FVector(0, 0, RayHeight);
		if (i == 0) {
			NextStartPoint = LineP + Line.N * LedgeMargin + FVector(0, 0, RayHeight);
		}
		const float RayDepth = -100000;
		FVector NextEndPoint = NextStartPoint + FVector(0, 0, RayDepth);
		FHitResult HitResultTop;
		Character->GetWorld()->LineTraceSingleByChannel(HitResultTop, NextStartPoint, NextEndPoint, ECollisionChannel::ECC_Visibility);

		FVector LedgeOffsetV = FVector(0, 0, LedgeOffset);
		FVector NextLedgeStartPoint = FVector(NextStartPoint.X, NextStartPoint.Y, LastDrawPoint.Z + LedgeOffset);
		FVector NextLedgeEndPoint = LastDrawPoint + LedgeOffsetV;
		FHitResult HitResultLedge;
		Character->GetWorld()->LineTraceSingleByChannel(HitResultLedge, NextLedgeStartPoint, NextLedgeEndPoint, ECollisionChannel::ECC_Visibility);

		FColor ledgeColor = HitResultLedge.bBlockingHit ? FColor::Yellow : FColor::Blue;

		//DrawDebugLine(Character->GetWorld(), NextStartPoint, NextEndPoint, FColor::Cyan, true, 10000000000);
		//DrawDebugLine(Character->GetWorld(), NextLedgeStartPoint, NextLedgeEndPoint, ledgeColor, true, 1000000000000, 100, 2);

		bool LedgePoint = HitResultLedge.bBlockingHit && FlatSurface && !LastWasEdge;
		LastWasEdge = LedgePoint;

		FVector ImpactPoint = LedgePoint ? HitResultLedge.ImpactPoint - LedgeOffsetV : HitResultTop.ImpactPoint;

		if (i == 0) {
			Dir2D = Line.N;
			ALine* RenderLine = CreateALine(LineP, HitResultTop.ImpactPoint, ELineType::ACTIVATOR, Character);
			LineMap[Line.Id].Add(RenderLine);

			LastStartPoint = HitResultTop.ImpactPoint;
			LastDrawPoint = HitResultTop.ImpactPoint;
		}
		else {
			const int segments = 10;
			ALine* RenderLine = CreateALine(ImpactPoint, LastDrawPoint, ELineType::ACTIVATOR, Character);
			LineMap[Line.Id].Add(RenderLine);

			FVector LineDir = ImpactPoint - LastDrawPoint;
			FlatSurface = FMath::IsNearlyZero(LineDir.Z);

			LastDrawPoint = ImpactPoint;

			const float radius = 1.2f;
			//DrawDebugSphere(Character->GetWorld(), ImpactPoint, radius, segments, Color, true, 100000000);

			LastStartPoint = ImpactPoint;
		}


	}
}

void URenderer::DrawText(const FString& String, const FVector& Pos, FColor Color, ACharacter* Character)
{
	FVector2D TextPos;
	APlayerController* Controller = Character->GetWorld()->GetFirstPlayerController();
	Controller->ProjectWorldLocationToScreen(Pos, TextPos);
	GEngine->AddOnScreenDebugMessage((int)TextPos.X, (int)TextPos.Y, Color, String);

}

void URenderer::RenderSelectionState(const SelectionState& SelectionState, ACharacter* Character)
{
	UWorld* World = Character->GetWorld();
	const float r = 8;
	float sp1 = GetDrawScale(SelectionState.DividendP1, Character);
	float sp2 = GetDrawScale(SelectionState.DividendP2, Character);

	if ((SelectionState.ActivePoints & 0b00000001) == 0b00000001) {
		DrawDebugSphere(World, SelectionState.DividendP1, r * sp1, 0, FColor::Orange);
	}
	if ((SelectionState.ActivePoints & 0b00000010) == 0b00000010) {
		DrawDebugSphere(World, SelectionState.DividendP2, r * sp2, 0, FColor::Orange);
	}

	float sp3 = GetDrawScale(SelectionState.DivisorP1, Character);
	float sp4 = GetDrawScale(SelectionState.DivisorP2, Character);
	if ((SelectionState.ActivePoints & 0b00000100) == 0b00000100) {
		DrawDebugSphere(World, SelectionState.DivisorP1, r * sp3, 0, FColor::Blue);
	}
	if ((SelectionState.ActivePoints & 0b00001000) == 0b00001000) {
		DrawDebugSphere(World, SelectionState.DivisorP2, r * sp4, 0, FColor::Blue);
	}

	if (SelectionState.ClosestPDist < SelectionState.MIN_DIST) {
		RenderSnappingPoint(SelectionState.ClosestP, Character);
	}


}

void URenderer::RenderInspectedPoint(const FVector& P, ACharacter* Character)
{
	DrawDebugSphere(
		Character->GetWorld(),
		P,
		0.5f * GetDrawScale(P, Character),
		10,
		FColor::Yellow
	);
}

void URenderer::RenderSnappingPoint(const FVector& P, ACharacter* Character)
{
	DrawDebugSphere(
		Character->GetWorld(),
		P,
		4 * GetDrawScale(P, Character),
		0,
		FColor::Yellow
	);
}


