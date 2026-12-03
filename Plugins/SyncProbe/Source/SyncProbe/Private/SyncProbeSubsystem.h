#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SyncProbeSubsystem.generated.h"

class AHUD;
class APlayerState;
class UCanvas;
class UNetConnection;
class UWorld;

enum class ESyncProbePerformanceProfile : uint8 { Competitive, Balanced, Casual, Custom };

struct FSyncProbePerformanceTargets
{
    float MaxPingMs = 80.0f;
    float MaxJitterMs = 15.0f;
    float MaxPacketLossPercent = 1.0f;
    float DownloadBudgetKBps = 50.0f;
    float UploadBudgetKBps = 20.0f;
};

struct FSyncProbeConnectionStats
{
    bool bIsLocalHost = false;
    bool bHasConnection = false;
    double PingMs = -1.0;
    float JitterMs = -1.0f;
    float LossRX = -1.0f;
    float LossTX = -1.0f;
    float DownloadKBps = -1.0f;
    float UploadKBps = -1.0f;
    float TotalRXMB = -1.0f;
    float TotalTXMB = -1.0f;
};

struct FSyncProbeStatLine
{
    FString Text;
    FLinearColor Color;
};

UCLASS()
class SYNCPROBE_API USyncProbeSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    static const FSyncProbePerformanceTargets& GetPerformanceTargets();
    static ESyncProbePerformanceProfile GetPerformanceProfile();
    static void SetPerformanceProfile(ESyncProbePerformanceProfile InProfile);
    static void SetPerformanceTarget(float FSyncProbePerformanceTargets::* Member, float Value);
    static void ResetPerformanceTargets();
    static USyncProbeSubsystem* FindMonitoringSource();
    static float GetStatsUpdateInterval() { return StatsUpdateInterval; }
    void RefreshNetworkStatsIfNeeded();
    void GetPlayerStatLines(const APlayerState* PlayerState, TArray<FSyncProbeStatLine>& Lines) const;
protected:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
private:
    UWorld* FindServerWorld() const;
    USyncProbeSubsystem* ResolveStatsSource();
    FSyncProbeConnectionStats ReadConnectionStats(const UNetConnection* Connection) const;
    void DrawNetworkStats(AHUD* HUD, UCanvas* Canvas);
    FDelegateHandle HUDRenderHandle;

    static constexpr float StatsUpdateInterval = 0.25f;
    double LastStatsUpdateTime = -1.0;
    TMap<int32, FSyncProbeConnectionStats> CachedPlayerStats;
    void UpdateNetworkStats();
};
