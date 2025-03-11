// Fill out your copyright notice in the Description page of Project Settings.

#include "SelectionHandler.h"

SelectionHandler::SelectionHandler()
{
}

SelectionHandler::~SelectionHandler()
{
}

void SelectionHandler::HandleInteract(SelectionState* SelectionState, UWorld* World, const FVector& HitLocation, 
	const FVector& HitNormal, TArray<Line>& Lines)
{

	TMap<uint32, Face> FaceMap;
	for (Line& Line : Lines) {
		uint32 key = DividedMathUtility::GetLineKey(Line);
		Face& Face = FaceMap.FindOrAdd(key);
		Face.N = Line.N;
		Line.T = Line.P2 - Line.P1;
		Line.T.Normalize();
		Line.ShouldBeDeleted = true;
		Face.Lines.Add(Line);
	}

	for (TPair<uint32, Face>& Pair : FaceMap) {
		Pair.Value.SetBottom();
		Pair.Value.SetCenter();
	}



	float ClosestNormal = -BIG_NUMBER;
	Line ClosestLine;
	for (int i = 0; i < Lines.Num(); ++i) {
		float Dist = DividedMathUtility::PointDistanceToLine(HitLocation, Lines[i]);
		FVector Normal = Lines[i].N;
		float dot = Normal.Dot(HitNormal);
		if (dot > ClosestNormal) {
			ClosestNormal = dot;
			ClosestLine = Lines[i];
			ClosestLine.N = HitNormal;
		}
	}

	SelectionState->ClosestNormal = ClosestLine.N;

	uint64 key = DividedMathUtility::GetLineKey(ClosestLine);

	const Face& Face = FaceMap[key];
	const FVector CenterFace = Face.C;


	TArray<Line>FilteredLines;
	TMap<uint64, FVector> PointMap;

	FilterLines(Face, FilteredLines);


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
		uint64 PointKey1 = DividedMathUtility::GetKey(Line.P1);
		uint64 PointKey2 = DividedMathUtility::GetKey(Line.P2);
		Line.Type = ELineType::ACTIVE_FACE_LINE;
		PointMap.FindOrAdd(PointKey1) = Line.P1;
		PointMap.FindOrAdd(PointKey2) = Line.P2;
		SelectionState->Lines.Add(Line);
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

	SelectionState->ClosestP = ClosestPoint;
	SelectionState->ClosestPDist = ClosestDist;

}

void SelectionHandler::SelectA(SelectionState* SelectionState, UWorld* World)
{
	if (SelectionState->ClosestPDist >= SelectionState->MIN_DIST) {
		return;
	}
	uint64 Key = DividedMathUtility::GetKey(SelectionState->ClosestP);
	if (SelectionState->Points.Contains(Key)) {
		return;
	}

	if (SelectionState->ActivePoints & (1 << 1)) {
		return;
	}

	if (SelectionState->ActivePoints & 1) {
		// check it doesn't intersect other completed lines
		if (!CheckLineDoesntIntersect(true, SelectionState, World))
			return;

		SelectionState->ActivePoints |= (1 << 1);
		SelectionState->DividendP2 = SelectionState->ClosestP;
		SelectionState->Lines.Add(Line(SelectionState->DividendP1, SelectionState->DividendP2, 
			ELineType::DIVIDEND, SelectionState->ClosestNormal));
	}
	else {
		SelectionState->ActivePoints |= 1;
		SelectionState->DividendP1 = SelectionState->ClosestP;
	}

	SelectionState->Points.FindOrAdd(Key) = Point(SelectionState->ClosestP, EPointType::SELECTED);
}

void SelectionHandler::SelectB(SelectionState * SelectionState, UWorld* World)
{
	if (SelectionState->ClosestPDist >= SelectionState->MIN_DIST) {
		return;
	}
	uint64 Key = DividedMathUtility::GetKey(SelectionState->ClosestP);
	if (SelectionState->Points.Contains(Key)) {
		return;
	}

	if (SelectionState->ActivePoints & (1 << 3)) {
		return;
	}

	if (SelectionState->ActivePoints & (1 << 2)) {
		if (!CheckLineDoesntIntersect(false, SelectionState, World))
			return;

		SelectionState->ActivePoints |= (1 << 3);
		SelectionState->DivisorP2 = SelectionState->ClosestP;
		SelectionState->Lines.Add(Line(SelectionState->DivisorP1, SelectionState->DivisorP2, 
			ELineType::DIVISOR, SelectionState->ClosestNormal));
	}
	else {
		SelectionState->ActivePoints |= (1 << 2);
		SelectionState->DivisorP1 = SelectionState->ClosestP;
	}

	SelectionState->Points.FindOrAdd(Key) = Point(SelectionState->ClosestP, EPointType::SELECTED);
}

bool SelectionHandler::CheckLineDoesntIntersect(bool IsA, SelectionState* SelectionState, UWorld* World)
{
	FVector TestLineA;
	FVector TestLineB;
	if (IsA) {
		TestLineA = SelectionState->DividendP1;
		TestLineB = SelectionState->ClosestP;
	}
	else {
		TestLineA = SelectionState->DivisorP1;
		TestLineB = SelectionState->ClosestP;
	}

	bool Intersects = false;
	FVector IntersectPoint;
	for (Line& Line : SelectionState->Lines) {
		FVector LineA = Line.P1;
		FVector LineB = Line.P2;
		DividedMathUtility::IntersectBetweenLines(TestLineA, TestLineB, LineA, LineB, &Intersects, &IntersectPoint);
		if (Intersects) {
			DrawDebugSphere(World, IntersectPoint, 5.0f, 10, FColor::Red, false, 40, 20);
			return false;
		}
	}
	//bool CheckOther = false;
	//FVector OtherA, OtherB;
	//if (IsA) {
	//	if ((SelectionState->ActivePoints & 0b00001100) == 0b00001100) 
	//		CheckOther = true;
	//	else 
	//		return true;
	//	OtherA = SelectionState->DivisorP1;
	//	OtherB = SelectionState->DivisorP2;
	//}
	//else {
	//	if ((SelectionState->ActivePoints & 0b00000011) == 0b00000011) 
	//		CheckOther = true;
	//	else 
	//		return true;
	//	OtherA = SelectionState->DividendP1;
	//	OtherB = SelectionState->DividendP2;
	//}

	//if (CheckOther) {
	//	DividedMathUtility::IntersectBetweenLines(TestLineA, TestLineB, OtherA, OtherB, &Intersects, &IntersectPoint);
	//	if (Intersects) {
	//		DrawDebugSphere(World, IntersectPoint, 5.0f, 10, FColor::Red, false, 40, 20);
	//		return false;
	//	}
	//}
	return true;
}

void SelectionHandler::FilterLines(const Face& Face, TArray<Line>& FilteredLines)
{
	//FVector Center;
	for (int i = 0; i < Face.Lines.Num(); ++i) {

		TArray<FVector2D> IntersectPoints;

		FVector2D BoundA1 = DividedMathUtility::FVectorTo2D(Face.Lines[i].P1, Face);
		FVector2D BoundA2 = DividedMathUtility::FVectorTo2D(Face.Lines[i].P2, Face);
		FVector2D CenterA2D = (BoundA1 + BoundA2) * 0.5f;
		FVector Perp = FVector::CrossProduct(Face.Lines[i].T, Face.N);
		FVector2D LineA = DividedMathUtility::FVectorTo2D(Perp, Face);

		bool isVertical1 = FMath::IsNearlyZero(LineA.X);
		float k1 = 0;
		float c1 = 0;

		if (!isVertical1) {
			k1 = LineA.Y / LineA.X;
		}
		c1 = CenterA2D.Y - k1 * CenterA2D.X;

		for (int j = 0; j < Face.Lines.Num(); ++j) {
			if (i == j) continue;

			FVector2D BoundB1 = DividedMathUtility::FVectorTo2D(Face.Lines[j].P1, Face);
			FVector2D BoundB2 = DividedMathUtility::FVectorTo2D(Face.Lines[j].P2, Face);
			FVector2D CenterB2D = (BoundB1 + BoundB2) * 0.5f;
			FVector2D LineB = DividedMathUtility::FVectorTo2D(Face.Lines[j].T, Face);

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

		FVector2D DebugCenter = DividedMathUtility::FVectorTo2D(Face.C, Face);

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
	}
}

void SelectionHandler::LockSolution(SelectionState* SelectionState)
{
	uint64 KeyA1 = DividedMathUtility::GetKey(SelectionState->DividendP1);
	uint64 KeyA2 = DividedMathUtility::GetKey(SelectionState->DividendP2);
	uint64 KeyB1 = DividedMathUtility::GetKey(SelectionState->DivisorP1);
	uint64 KeyB2 = DividedMathUtility::GetKey(SelectionState->DivisorP2);
	SelectionState->Points.FindOrAdd(KeyA1) = Point(SelectionState->DividendP1, EPointType::COMPLETED);
	SelectionState->Points.FindOrAdd(KeyA2) = Point(SelectionState->DividendP2, EPointType::COMPLETED);
	SelectionState->Points.FindOrAdd(KeyB1) = Point(SelectionState->DivisorP1, EPointType::COMPLETED);
	SelectionState->Points.FindOrAdd(KeyB2) = Point(SelectionState->DivisorP2, EPointType::COMPLETED);
	for (Line& Line : SelectionState->Lines) {
		if (Line.Type == ELineType::DIVIDEND || Line.Type == ELineType::DIVISOR) {
			Line.Type = ELineType::COMPLETED;
		}
	}
	SelectionState->ToFinalizeCount += 2;

	Clear(SelectionState);
}

void SelectionHandler::FinalizeSolution(SelectionState* SelectionState)
{
	SelectionState->ToFinalizeCount = 0;
}

void SelectionHandler::ResetSolution(SelectionState* SelectionState)
{
	for (int i = 0; i < SelectionState->ToFinalizeCount; ++i) {
		int Num = SelectionState->Lines.Num();
		Line& Line = SelectionState->Lines[Num - i - 1];
		uint64 key1 = DividedMathUtility::GetKey(Line.P1);
		uint64 key2 = DividedMathUtility::GetKey(Line.P2);
		Line.ShouldBeDeleted = true;
		SelectionState->Points.Remove(key1);
		SelectionState->Points.Remove(key2);
	}
	SelectionState->ToFinalizeCount = 0;
}

void SelectionHandler::DeleteLines(SelectionState* SelectionState)
{
	const int Num = SelectionState->Lines.Num();
	for (int i = 0; i < Num; ++i) {
		Line& Line = SelectionState->Lines[Num - 1 - i];
		if (Line.ShouldBeDeleted || Line.Type == ELineType::FACE_LINE || Line.Type == ELineType::ACTIVE_FACE_LINE) {
			uint64 Key1 = DividedMathUtility::GetKey(Line.P1);
			uint64 Key2 = DividedMathUtility::GetKey(Line.P2);
			if(SelectionState->Points.Contains(Key1))
				SelectionState->Points.FindAndRemoveChecked(Key1);
			if(SelectionState->Points.Contains(Key2))
				SelectionState->Points.FindAndRemoveChecked(Key2);
			SelectionState->Lines.RemoveAt(Num - 1 - i);
		}
	}

}

void SelectionHandler::Clear(SelectionState* SelectionState)
{
	// remove points
	TArray<uint64>PointsToRemove;
	for (auto& Pair : SelectionState->Points) {
		Point& P = Pair.Value;
		if (P.Type == EPointType::SELECTED) {
			PointsToRemove.Add(Pair.Key);
		}
	}
	for (auto Key : PointsToRemove) {
		SelectionState->Points.FindAndRemoveChecked(Key);
	}


	// remove lines
	const int Num = SelectionState->Lines.Num();
	for (Line& Line : SelectionState->Lines) {
		if (Line.Type == ELineType::DIVIDEND || Line.Type == ELineType::DIVISOR) {
			Line.ShouldBeDeleted = true;
		}
	}

	// undo selection
	SelectionState->ActivePoints &= 0;
}
