// Copyright Epic Games, Inc. All Rights Reserved.

#include "SyncProbeCommands.h"

#define LOCTEXT_NAMESPACE "FSyncProbeModule"

void FSyncProbeCommands::RegisterCommands()
{
	UI_COMMAND(OpenPluginWindow, "SyncProbe", "Bring up SyncProbe window", EUserInterfaceActionType::Button, FInputChord());
}

#undef LOCTEXT_NAMESPACE
