#pragma once

#include "Modules/ModuleManager.h"

class FUICommandList;
class FSyncProbeSimulationController;
class SDockTab;

class FSyncProbeModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
    void PluginButtonClicked();
private:
    void RegisterMenus();
    void OnPostPIEStarted(bool bIsSimulating);
    void OnPrePIEEnded(bool bIsSimulating);
    TSharedRef<SDockTab> OnSpawnPluginTab(const FSpawnTabArgs& SpawnTabArgs);
    TSharedPtr<FUICommandList> PluginCommands;
    TSharedPtr<FSyncProbeSimulationController> SimulationController;
};
