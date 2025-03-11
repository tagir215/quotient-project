// Fill out your copyright notice in the Description page of Project Settings.


#include "MyTextRenderActor.h"

AMyTextRenderActor::AMyTextRenderActor()
{
}

void AMyTextRenderActor::SetLineText(const Line& Line)
{
	UTextRenderComponent* Text = GetTextRender();
	Text->SetText(FText::FromString(FString::SanitizeFloat(Line.L)));
	Text->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	Text->SetVerticalAlignment(EVerticalTextAligment::EVRTA_TextCenter);

	FVector Up = FVector(0, 0, 1);
	FVector Offset = FVector::CrossProduct(Line.N, Line.T) * 10;
	if (Offset.Dot(Up) < 0) Offset *= -1;
	SetActorLocation(Line.HalfP + Line.N + Offset);
	FRotator Rotation = FRotationMatrix::MakeFromXZ(Line.N, Offset).Rotator();
	SetActorRotation(Rotation);
	SetActorScale3D(FVector(0.4f, 0.4f, 0.4f));
}
