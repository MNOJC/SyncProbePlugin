#pragma once

#include "CoreMinimal.h"
#include "Engine/NetDriver.h"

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
    void ApplyToPIEWorlds();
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
    TMap<TWeakObjectPtr<UNetDriver>, FPacketSimulationSettings> OriginalSettings;
};
