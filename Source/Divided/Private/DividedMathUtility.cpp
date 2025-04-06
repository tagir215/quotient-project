// Fill out your copyright notice in the Description page of Project Settings.


#include "DividedMathUtility.h"

DividedMathUtility::DividedMathUtility()
{
}

DividedMathUtility::~DividedMathUtility()
{
}

void DividedMathUtility::IntersectBetweenLines(FVector PA1, FVector PA2, FVector PB1, 
	FVector PB2, bool* Intersects, FVector* IntersectPoint)
{
	FVector DirA = PA2 - PA1;
	FVector DirB = PB2 - PB1;
	float MagA = DirA.Length();
	float MagB = DirB.Length();
	DirA.Normalize();
	DirB.Normalize();

	float DetYZ = DirA.Y * (- DirB.Z) - (- DirB.Y) * DirA.Z;
	float DetXY = DirA.X * (- DirB.Y) - (- DirB.X) * DirA.Y;
	float DetXZ = DirA.X * (- DirB.Z) - (- DirB.X) * DirA.Z;

	if (FMath::IsNearlyZero(DetYZ) && FMath::IsNearlyZero(DetXY) && FMath::IsNearlyZero(DetXZ)) {
		// check that line doesn't surround the other line
		FVector BToA = PA1 - PB1;
		FVector BToA2 = PA2 - PB1;
		if (BToA.Dot(BToA2) < 0) {
			BToA.Normalize();
			if (FMath::Abs(BToA.Dot(DirA)) >= 1) {
				*Intersects = true;
				return;
			}
		}
		// otherwise it doesn't intersect
		*Intersects = false;
		return;
	}

	float sY = 0;
	float DivisorY = DirB.Y * DirA.X - DirB.X * DirA.Y;
	if (DivisorY != 0) {
		sY = (PA1.Y * DirA.X + PB1.X * DirA.Y - PA1.X * DirA.Y - PB1.Y * DirA.X)
			/ DivisorY;
	}

	float sZ = 0;
	float DivisorZ = DirB.Z * DirA.X - DirB.X * DirA.Z;
	if (DivisorZ != 0) {
		sZ = (PA1.Z * DirA.X + PB1.X * DirA.Z - PA1.X * DirA.Z - PB1.Z * DirA.X)
			/ DivisorZ;
	}

	if (FMath::IsNearlyZero(sY) && FMath::IsNearlyZero(sZ)) {
		*Intersects = false;
		return;
	}

	float s = sY > sZ ? sY : sZ;
	FVector PotentialPoint = PB1 + DirB * s;
	FVector PointDirA = PotentialPoint - PA1;
	FVector PointDirB = PotentialPoint - PB1;
	PointDirA.Normalize();
	PointDirB.Normalize();
	float DotA = PointDirA.Dot(DirA);
	float DotB = PointDirB.Dot(DirB);

	if (FMath::Abs(DotA) >= 1 && FMath::Abs(DotB) >= 1) {
		// check it's between line points
		float BetweenDotA = (PA1 - PotentialPoint).Dot(PA2 - PotentialPoint);
		float BetweenDotB = (PB1 - PotentialPoint).Dot(PB2 - PotentialPoint);
		if (BetweenDotA > 0 || BetweenDotB > 0) {
			*Intersects = false;
			return;
		}

		*Intersects = true;
		*IntersectPoint = PotentialPoint;
	}

	//float s = (PB1.Y * DirA.X + PA1.X * DirA.Y - PA1.Y * DirA.X - PB1.X * DirA.Y) 
	//	/ (DirB.X * DirA.Y - DirB.Y * DirA.X);
	//float t = (PB1.X + DirB.X * s - PA1.X) / DirA.X;

	//if (FMath::Abs(t) > MagA || FMath::Abs(s) > MagB) {
	//	*Intersects = false;
	//}
	//else {
	//	*Intersects = true;
	//}
}


FVector2D DividedMathUtility::FVectorTo2D(const FVector& Vec, const Face& Face)
{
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

uint64 DividedMathUtility::Morton(uint32 x, uint32 y, uint32 z) {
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
