// Copyright Epic Games, Inc. All Rights Reserved.

#include "DividedGameMode.h"
#include "DividedCharacter.h"
#include "UObject/ConstructorHelpers.h"

ADividedGameMode::ADividedGameMode()
	: Super()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnClassFinder(TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter"));
	DefaultPawnClass = PlayerPawnClassFinder.Class;

}
