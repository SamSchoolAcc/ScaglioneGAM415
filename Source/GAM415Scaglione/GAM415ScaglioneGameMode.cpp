// Copyright Epic Games, Inc. All Rights Reserved.

#include "GAM415ScaglioneGameMode.h"
#include "GAM415ScaglioneCharacter.h"
#include "UObject/ConstructorHelpers.h"

AGAM415ScaglioneGameMode::AGAM415ScaglioneGameMode()
	: Super()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnClassFinder(TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter"));
	DefaultPawnClass = PlayerPawnClassFinder.Class;

}
