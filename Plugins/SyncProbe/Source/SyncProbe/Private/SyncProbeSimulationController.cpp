#include "SyncProbeSimulationController.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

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

void FSyncProbeSimulationController::ApplyToPIEWorlds()
{
    if (!bEnabled || !GEngine) return;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType != EWorldType::PIE) continue;
        
        UWorld* World = Context.World();
        
        if (!IsValid(World)) continue;
        
        UNetDriver* NetDriver = World->GetNetDriver();
        
        if (!IsValid(NetDriver)) continue;
        
        const TWeakObjectPtr<UNetDriver> Key(NetDriver);
        
        if (!OriginalSettings.Contains(Key)) OriginalSettings.Add(Key, NetDriver->PacketSimulationSettings);
        FPacketSimulationSettings NewSettings;
        
        NewSettings.ResetSettings();
        NewSettings.PktLag = Settings.LatencyMs;
        NewSettings.PktLagVariance = Settings.LatencyMs > 0 ? Settings.JitterMs : 0;
        NewSettings.PktLagMin = 0;
        NewSettings.PktLagMax = Settings.LatencyMs == 0 ? Settings.JitterMs : 0;
        NewSettings.PktJitter = 0;
        NewSettings.PktLoss = Settings.PacketLossPercent;
        NetDriver->SetPacketSimulationSettings(NewSettings);
        
        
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
