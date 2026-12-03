#include "SyncProbeSimulationController.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/NetConnection.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

void FSyncProbeSimulationController::SetProfile(ESyncProbeProfile InProfile)
{
    Profile = InProfile;
    switch (Profile)
    {
    case ESyncProbeProfile::Ideal: Settings = {0, 0, 0}; break;
    case ESyncProbeProfile::Stable: Settings = {40, 5, 0}; break;
    case ESyncProbeProfile::Unstable: Settings = {150, 30, 5}; break;
    case ESyncProbeProfile::Custom: break;
    }
    ApplyIfEnabled();
}

void FSyncProbeSimulationController::SetLatency(int32 InLatencyMs)
{
    Settings.LatencyMs = FMath::Clamp(InLatencyMs, 0, 500);
    Profile = ESyncProbeProfile::Custom;
    ApplyIfEnabled();
}

void FSyncProbeSimulationController::SetJitter(int32 InJitterMs)
{
    Settings.JitterMs = FMath::Clamp(InJitterMs, 0, 100);
    Profile = ESyncProbeProfile::Custom;
    ApplyIfEnabled();
}

void FSyncProbeSimulationController::SetPacketLoss(int32 InPacketLossPercent)
{
    Settings.PacketLossPercent = FMath::Clamp(InPacketLossPercent, 0, 30);
    Profile = ESyncProbeProfile::Custom;
    ApplyIfEnabled();
}

void FSyncProbeSimulationController::SetEnabled(bool bInEnabled)
{
    if (bEnabled == bInEnabled) return;
    bEnabled = bInEnabled;
    if (bEnabled) ApplyToPIEWorlds();
    else RestoreOriginalSettings();
}

void FSyncProbeSimulationController::ApplyIfEnabled()
{
    if (bEnabled) ApplyToPIEWorlds();
}

void FSyncProbeSimulationController::GetAvailableTargets(TArray<FSyncProbeEmulationTarget>& Targets) const
{
    Targets.Reset();
    if (!GEngine) return;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType != EWorldType::PIE) continue;
        UWorld* World = Context.World();
        if (!IsValid(World) || World->GetNetMode() != NM_Client) continue;
        UNetDriver* Driver = World->GetNetDriver();
        APlayerController* PC = World->GetFirstPlayerController();
        if (!IsValid(Driver) || !IsValid(Driver->ServerConnection.Get()) || !IsValid(PC) || !PC->IsLocalController() || !IsValid(PC->PlayerState)) continue;
        if (Targets.ContainsByPredicate([Driver](const FSyncProbeEmulationTarget& Target) { return Target.Driver.Get() == Driver; })) continue;
        FSyncProbeEmulationTarget& Target = Targets.AddDefaulted_GetRef();
        Target.Driver = Driver;
        Target.Connection = Driver->ServerConnection.Get();
        Target.Label = FString::Printf(TEXT("%s (ID: %d | PIE %d)"), *PC->PlayerState->GetPlayerName(), PC->PlayerState->GetPlayerId(), Context.PIEInstance);
    }
    Targets.Sort([](const FSyncProbeEmulationTarget& A, const FSyncProbeEmulationTarget& B) { return A.Label < B.Label; });
}

void FSyncProbeSimulationController::SetGlobalTarget()
{
    if (bGlobalTarget) return;
    bGlobalTarget = true;
    SelectedTarget = {};
    ApplyIfEnabled();
}

void FSyncProbeSimulationController::SetPlayerTarget(const FSyncProbeEmulationTarget& Target)
{
    TArray<FSyncProbeEmulationTarget> Targets;
    GetAvailableTargets(Targets);
    const FSyncProbeEmulationTarget* Found = Targets.FindByPredicate([&Target](const FSyncProbeEmulationTarget& Entry) { return Entry.Driver == Target.Driver && Entry.Connection == Target.Connection; });
    if (!Found) return;
    if (!bGlobalTarget && SelectedTarget.Driver == Found->Driver && SelectedTarget.Connection == Found->Connection) return;
    bGlobalTarget = false;
    SelectedTarget = *Found;
    ApplyIfEnabled();
}

FString FSyncProbeSimulationController::GetTargetLabel() const
{
    return bGlobalTarget ? TEXT("Global - All Players") : SelectedTarget.Label;
}

void FSyncProbeSimulationController::EndPIE()
{
    RestoreOriginalSettings();
    bGlobalTarget = true;
    SelectedTarget = {};
}

void FSyncProbeSimulationController::ApplyToPIEWorlds(bool bRefreshExisting)
{
    if (!bEnabled || !GEngine) return;
    TSet<TWeakObjectPtr<UNetDriver>> DesiredDrivers;
    if (bGlobalTarget)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            if (Context.WorldType != EWorldType::PIE) continue;
            UWorld* World = Context.World();
            if (!IsValid(World)) continue;
            if (UNetDriver* Driver = World->GetNetDriver(); IsValid(Driver)) DesiredDrivers.Add(TWeakObjectPtr<UNetDriver>(Driver));
        }
    }
    else
    {
        TArray<FSyncProbeEmulationTarget> Targets;
        GetAvailableTargets(Targets);
        if (Targets.ContainsByPredicate([this](const FSyncProbeEmulationTarget& Target) { return Target.Driver == SelectedTarget.Driver && Target.Connection == SelectedTarget.Connection; })) DesiredDrivers.Add(SelectedTarget.Driver);
    }
    for (auto It = OriginalSettings.CreateIterator(); It; ++It)
    {
        if (DesiredDrivers.Contains(It.Key())) continue;
        if (UNetDriver* Driver = It.Key().Get()) Driver->SetPacketSimulationSettings(It.Value());
        It.RemoveCurrent();
    }
    FPacketSimulationSettings NewSettings;
    NewSettings.ResetSettings();
    NewSettings.PktLag = Settings.LatencyMs;
    NewSettings.PktLagVariance = Settings.LatencyMs > 0 ? Settings.JitterMs : 0;
    NewSettings.PktLagMin = 0;
    NewSettings.PktLagMax = Settings.LatencyMs == 0 ? Settings.JitterMs : 0;
    NewSettings.PktJitter = 0;
    NewSettings.PktLoss = Settings.PacketLossPercent;
    if (!bGlobalTarget)
    {
        NewSettings.PktIncomingLagMin = FMath::Max(0, Settings.LatencyMs - Settings.JitterMs);
        NewSettings.PktIncomingLagMax = Settings.LatencyMs + Settings.JitterMs;
        NewSettings.PktIncomingLoss = Settings.PacketLossPercent;
    }
    for (const TWeakObjectPtr<UNetDriver>& Key : DesiredDrivers)
    {
        UNetDriver* Driver = Key.Get();
        if (!IsValid(Driver)) continue;
        const bool bAlreadyApplied = OriginalSettings.Contains(Key);
        if (!bAlreadyApplied) OriginalSettings.Add(Key, Driver->PacketSimulationSettings);
        if (!bAlreadyApplied || bRefreshExisting) Driver->SetPacketSimulationSettings(NewSettings);
    }
}

void FSyncProbeSimulationController::RestoreOriginalSettings()
{
    for (const TPair<TWeakObjectPtr<UNetDriver>, FPacketSimulationSettings>& Entry : OriginalSettings)
    {
        if (UNetDriver* NetDriver = Entry.Key.Get()) NetDriver->SetPacketSimulationSettings(Entry.Value);
    }
    OriginalSettings.Reset();
}

int32 FSyncProbeSimulationController::GetAppliedDriverCount() const
{
    int32 Count = 0;
    for (const TPair<TWeakObjectPtr<UNetDriver>, FPacketSimulationSettings>& Entry : OriginalSettings)
    {
        if (Entry.Key.IsValid()) ++Count;
    }
    return Count;
}
