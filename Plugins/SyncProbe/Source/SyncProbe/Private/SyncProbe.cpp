#include "SyncProbe.h"
#include "SNetworkSimulationPanel.h"
#include "SyncProbeSimulationController.h"
#include "SyncProbeStyle.h"
#include "SyncProbeCommands.h"
#include "Editor.h"
#include "Framework/Commands/UICommandList.h"
#include "Framework/Docking/TabManager.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

static const FName SyncProbeTabName(TEXT("SyncProbe"));

#define LOCTEXT_NAMESPACE "FSyncProbeModule"

void FSyncProbeModule::StartupModule()
{
    FSyncProbeStyle::Initialize();
    FSyncProbeStyle::ReloadTextures();
    FSyncProbeCommands::Register();
    PluginCommands = MakeShared<FUICommandList>();
    PluginCommands->MapAction(FSyncProbeCommands::Get().OpenPluginWindow, FExecuteAction::CreateRaw(this, &FSyncProbeModule::PluginButtonClicked), FCanExecuteAction());
    SimulationController = MakeShared<FSyncProbeSimulationController>();
    FEditorDelegates::PostPIEStarted.AddRaw(this, &FSyncProbeModule::OnPostPIEStarted);
    FEditorDelegates::PrePIEEnded.AddRaw(this, &FSyncProbeModule::OnPrePIEEnded);
    UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FSyncProbeModule::RegisterMenus));
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(SyncProbeTabName, FOnSpawnTab::CreateRaw(this, &FSyncProbeModule::OnSpawnPluginTab))
        .SetDisplayName(LOCTEXT("FSyncProbeTabTitle", "SyncProbe"))
        .SetMenuType(ETabSpawnerMenuType::Hidden);
}

void FSyncProbeModule::ShutdownModule()
{
    FEditorDelegates::PostPIEStarted.RemoveAll(this);
    FEditorDelegates::PrePIEEnded.RemoveAll(this);
    if (SimulationController.IsValid()) SimulationController->RestoreOriginalSettings();
    SimulationController.Reset();
    UToolMenus::UnRegisterStartupCallback(this);
    UToolMenus::UnregisterOwner(this);
    FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(SyncProbeTabName);
    FSyncProbeCommands::Unregister();
    FSyncProbeStyle::Shutdown();
}

TSharedRef<SDockTab> FSyncProbeModule::OnSpawnPluginTab(const FSpawnTabArgs& SpawnTabArgs)
{
    return SNew(SDockTab).TabRole(ETabRole::NomadTab)
    [
        SNew(SNetworkSimulationPanel).Controller(SimulationController)
    ];
}

void FSyncProbeModule::PluginButtonClicked()
{
    FGlobalTabmanager::Get()->TryInvokeTab(SyncProbeTabName);
}

void FSyncProbeModule::OnPostPIEStarted(bool bIsSimulating)
{
    if (SimulationController.IsValid()) SimulationController->ApplyToPIEWorlds();
}

void FSyncProbeModule::OnPrePIEEnded(bool bIsSimulating)
{
    if (SimulationController.IsValid()) SimulationController->RestoreOriginalSettings();
}

void FSyncProbeModule::RegisterMenus()
{
    FToolMenuOwnerScoped OwnerScoped(this);
    UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
    FToolMenuSection& WindowSection = Menu->FindOrAddSection("WindowLayout");
    WindowSection.AddMenuEntryWithCommandList(FSyncProbeCommands::Get().OpenPluginWindow, PluginCommands);
    UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
    FToolMenuSection& ToolbarSection = ToolbarMenu->FindOrAddSection("PluginTools");
    FToolMenuEntry& Entry = ToolbarSection.AddEntry(FToolMenuEntry::InitToolBarButton(FSyncProbeCommands::Get().OpenPluginWindow));
    Entry.SetCommandList(PluginCommands);
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FSyncProbeModule, SyncProbe)
