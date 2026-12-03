#pragma once

#include "CoreMinimal.h"
#include "Engine/NetDriver.h"

class UNetConnection;

struct FSyncProbeEmulationTarget
{
    TWeakObjectPtr<UNetDriver> Driver;
    TWeakObjectPtr<UNetConnection> Connection;
    FString Label;
};

enum class ESyncProbeProfile : uint8 { Ideal, Stable, Unstable, Custom };

struct FSyncProbeSimulationSettings
{
    int32 LatencyMs = 0;
    int32 JitterMs = 0;
    int32 PacketLossPercent = 0;
};

class FSyncProbeSimulationController
{
public:
    void SetProfile(ESyncProbeProfile InProfile);
    void SetLatency(int32 InLatencyMs);
    void SetJitter(int32 InJitterMs);
    void SetPacketLoss(int32 InPacketLossPercent);
    void SetEnabled(bool bInEnabled);
    void ApplyToPIEWorlds(bool bRefreshExisting = true);
    void EndPIE();
    void SetGlobalTarget();
    void SetPlayerTarget(const FSyncProbeEmulationTarget& Target);
    void GetAvailableTargets(TArray<FSyncProbeEmulationTarget>& Targets) const;
    FString GetTargetLabel() const;
    bool IsGlobalTarget() const { return bGlobalTarget; }
    void RestoreOriginalSettings();
    bool IsEnabled() const { return bEnabled; }
    int32 GetAppliedDriverCount() const;
    ESyncProbeProfile GetProfile() const { return Profile; }
    const FSyncProbeSimulationSettings& GetSettings() const { return Settings; }
private:
    void ApplyIfEnabled();
    ESyncProbeProfile Profile = ESyncProbeProfile::Ideal;
    FSyncProbeSimulationSettings Settings;
    bool bEnabled = false;
    bool bGlobalTarget = true;
    FSyncProbeEmulationTarget SelectedTarget;
    TMap<TWeakObjectPtr<UNetDriver>, FPacketSimulationSettings> OriginalSettings;
};
