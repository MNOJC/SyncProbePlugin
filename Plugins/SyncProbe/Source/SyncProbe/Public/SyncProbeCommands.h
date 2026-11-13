// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Framework/Commands/Commands.h"
#include "SyncProbeStyle.h"

class FSyncProbeCommands : public TCommands<FSyncProbeCommands>
{
public:

	FSyncProbeCommands()
		: TCommands<FSyncProbeCommands>(TEXT("SyncProbe"), NSLOCTEXT("Contexts", "SyncProbe", "SyncProbe Plugin"), NAME_None, FSyncProbeStyle::GetStyleSetName())
	{
	}

	// TCommands<> interface
	virtual void RegisterCommands() override;

public:
	TSharedPtr< FUICommandInfo > OpenPluginWindow;
};