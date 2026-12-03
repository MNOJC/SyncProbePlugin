#include "SyncProbeSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "Engine/NetConnection.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "GameFramework/HUD.h"
#include "HAL/PlatformTime.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"

namespace
{
    FSyncProbePerformanceTargets PerformanceTargets;
    ESyncProbePerformanceProfile PerformanceProfile = ESyncProbePerformanceProfile::Balanced;
    enum class ETargetStatus : uint8 { Neutral, Good, Warning, Critical };

    const FLinearColor NeutralColor(0.65f, 0.65f, 0.65f);
    const FLinearColor GoodColor(0.25f, 0.9f, 0.45f);
    const FLinearColor WarningColor(1.0f, 0.55f, 0.12f);
    const FLinearColor CriticalColor(1.0f, 0.22f, 0.22f);

    bool IsValidMetric(double Value)
    {
        return FMath::IsFinite(Value) && Value >= 0.0;
    }

    ETargetStatus EvaluateMetric(double Value, float Target, bool bOptional = false)
    {
        if (!IsValidMetric(Value) || (bOptional && Target <= 0.0f)) return ETargetStatus::Neutral;
        if (Value <= Target) return ETargetStatus::Good;
        if (Value <= Target * 1.25) return ETargetStatus::Warning;
        return ETargetStatus::Critical;
    }

    FLinearColor GetStatusColor(ETargetStatus Status)
    {
        switch (Status)
        {
        case ETargetStatus::Good: return GoodColor;
        case ETargetStatus::Warning: return WarningColor;
        case ETargetStatus::Critical: return CriticalColor;
        default: return NeutralColor;
        }
    }

    const TCHAR* GetStatusLabel(ETargetStatus Status)
    {
        switch (Status)
        {
        case ETargetStatus::Good: return TEXT("OK");
        case ETargetStatus::Warning: return TEXT("Warning");
        case ETargetStatus::Critical: return TEXT("Critical");
        default: return TEXT("N/A");
        }
    }

    void AddMetric(TArray<FSyncProbeStatLine>& Lines, ETargetStatus& Worst, const TCHAR* Name, double Value, float Target, const TCHAR* Unit, bool bOptional = false)
    {
        const ETargetStatus Status = EvaluateMetric(Value, Target, bOptional);
        if (static_cast<uint8>(Status) > static_cast<uint8>(Worst)) Worst = Status;
        if (!IsValidMetric(Value))
        {
            Lines.Add({FString::Printf(TEXT("%s: N/A"), Name), NeutralColor});
            return;
        }
        const FString Measured = FString::Printf(TEXT("%.2f"), Value);
        if (bOptional && Target <= 0.0f)
        {
            Lines.Add({FString::Printf(TEXT("%s: %s %s"), Name, *Measured, Unit), NeutralColor});
            return;
        }
        const FString Limit = FString::Printf(TEXT("%.2f"), static_cast<double>(Target));

        Lines.Add({FString::Printf(TEXT("%s: %s / %s %s [%s]"), Name, *Measured, *Limit, Unit, GetStatusLabel(Status)), GetStatusColor(Status)});
    }

    void AddTotal(TArray<FSyncProbeStatLine>& Lines, const TCHAR* Name, float Value)
    {
        Lines.Add({IsValidMetric(Value) ? FString::Printf(TEXT("%s: %.2f MB"), Name, Value) : FString::Printf(TEXT("%s: N/A"), Name), NeutralColor});
    }
}

const FSyncProbePerformanceTargets& USyncProbeSubsystem::GetPerformanceTargets()
{
    return PerformanceTargets;
}

ESyncProbePerformanceProfile USyncProbeSubsystem::GetPerformanceProfile()
{
    return PerformanceProfile;
}

void USyncProbeSubsystem::SetPerformanceProfile(ESyncProbePerformanceProfile InProfile)
{
    PerformanceProfile = InProfile;
    switch (InProfile)
    {
    case ESyncProbePerformanceProfile::Competitive:
        PerformanceTargets.MaxPingMs = 50.0f;
        PerformanceTargets.MaxJitterMs = 5.0f;
        PerformanceTargets.MaxPacketLossPercent = 0.5f;
        break;
    case ESyncProbePerformanceProfile::Balanced:
        PerformanceTargets.MaxPingMs = 80.0f;
        PerformanceTargets.MaxJitterMs = 15.0f;
        PerformanceTargets.MaxPacketLossPercent = 1.0f;
        break;
    case ESyncProbePerformanceProfile::Casual:
        PerformanceTargets.MaxPingMs = 150.0f;
        PerformanceTargets.MaxJitterMs = 30.0f;
        PerformanceTargets.MaxPacketLossPercent = 3.0f;
        break;
    case ESyncProbePerformanceProfile::Custom:
        break;
    }
}

void USyncProbeSubsystem::SetPerformanceTarget(float FSyncProbePerformanceTargets::* Member, float Value)
{
    if (!FMath::IsFinite(Value)) return;
    const bool bQualityTarget = Member == &FSyncProbePerformanceTargets::MaxPingMs || Member == &FSyncProbePerformanceTargets::MaxJitterMs || Member == &FSyncProbePerformanceTargets::MaxPacketLossPercent;
    float MaxValue = 0.0f;
    if (Member == &FSyncProbePerformanceTargets::MaxPingMs) MaxValue = 2000.0f;
    else if (Member == &FSyncProbePerformanceTargets::MaxJitterMs) MaxValue = 1000.0f;
    else if (Member == &FSyncProbePerformanceTargets::MaxPacketLossPercent) MaxValue = 100.0f;
    else if (Member == &FSyncProbePerformanceTargets::DownloadBudgetKBps || Member == &FSyncProbePerformanceTargets::UploadBudgetKBps) MaxValue = 100000.0f;
    else return;
    const float NewValue = FMath::Clamp(Value, 0.0f, MaxValue);
    if (PerformanceTargets.*Member == NewValue) return;
    PerformanceTargets.*Member = NewValue;
    if (bQualityTarget) PerformanceProfile = ESyncProbePerformanceProfile::Custom;
}

void USyncProbeSubsystem::ResetPerformanceTargets()
{
    PerformanceTargets = FSyncProbePerformanceTargets();
    SetPerformanceProfile(ESyncProbePerformanceProfile::Balanced);
}

void USyncProbeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    HUDRenderHandle = AHUD::OnHUDPostRender.AddUObject(this, &USyncProbeSubsystem::DrawNetworkStats);

}

void USyncProbeSubsystem::Deinitialize()
{
    AHUD::OnHUDPostRender.Remove(HUDRenderHandle);
    Super::Deinitialize();
}

bool USyncProbeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::PIE;
}

UWorld* USyncProbeSubsystem::FindServerWorld() const
{
    UWorld* World = GetWorld();

    if (!IsValid(World) || !GEngine)
        return nullptr;
    if (World->GetNetMode() != NM_Client)
        return World;

    UWorld* ServerWorld = nullptr;

    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType != EWorldType::PIE)
            continue;

        UWorld* OtherWorld = Context.World();

        if (!IsValid(OtherWorld))
            continue;

        if (OtherWorld->GetNetMode() != NM_ListenServer && OtherWorld->GetNetMode() != NM_DedicatedServer)
            continue;

        if (ServerWorld)
            return nullptr;

        ServerWorld = OtherWorld;
    }
    return ServerWorld;
}

FSyncProbeConnectionStats USyncProbeSubsystem::ReadConnectionStats(const UNetConnection* Connection) const
{
    FSyncProbeConnectionStats Stats;

    if (!IsValid(Connection) || !IsValid(Connection->GetWorld()))
        return Stats;

    const bool bServerSide = Connection->GetWorld()->GetNetMode() != NM_Client;
    const float InLoss = Connection->GetInLossPercentage().GetLossPercentage();
    const float OutLoss = Connection->GetOutLossPercentage().GetLossPercentage();

    Stats.bHasConnection = true;
    Stats.PingMs = Connection->RawPingInSeconds * 1000.0;
    Stats.JitterMs = Connection->GetAverageJitterInMS();
    Stats.LossRX = bServerSide ? OutLoss : InLoss;
    Stats.LossTX = bServerSide ? InLoss : OutLoss;
    Stats.DownloadKBps = (bServerSide ? Connection->OutBytesPerSecond : Connection->InBytesPerSecond) / 1000.0f;
    Stats.UploadKBps = (bServerSide ? Connection->InBytesPerSecond : Connection->OutBytesPerSecond) / 1000.0f;
    Stats.TotalRXMB = (bServerSide ? Connection->OutTotalBytes : Connection->InTotalBytes) / 1000000.0f;
    Stats.TotalTXMB = (bServerSide ? Connection->InTotalBytes : Connection->OutTotalBytes) / 1000000.0f;

    return Stats;
}

USyncProbeSubsystem* USyncProbeSubsystem::FindMonitoringSource()
{
    if (!GEngine) return nullptr;
    USyncProbeSubsystem* ServerSource = nullptr;
    USyncProbeSubsystem* ClientSource = nullptr;
    USyncProbeSubsystem* StandaloneSource = nullptr;
    int32 ServerCount = 0;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType != EWorldType::PIE) continue;
        UWorld* World = Context.World();
        if (!IsValid(World) || !IsValid(World->GetGameState())) continue;
        USyncProbeSubsystem* Source = World->GetSubsystem<USyncProbeSubsystem>();
        if (!IsValid(Source)) continue;
        switch (World->GetNetMode())
        {
        case NM_ListenServer:
        case NM_DedicatedServer:
            if (!ServerSource) ServerSource = Source;
            ++ServerCount;
            break;
        case NM_Client:
            if (!ClientSource) ClientSource = Source;
            break;
        default:
            if (!StandaloneSource) StandaloneSource = Source;
            break;
        }
    }
    if (ServerCount == 1) return ServerSource;
    if (ClientSource) return ClientSource;
    return ServerSource ? ServerSource : StandaloneSource;
}

USyncProbeSubsystem* USyncProbeSubsystem::ResolveStatsSource()
{
    UWorld* ServerWorld = FindServerWorld();
    if (IsValid(ServerWorld) && ServerWorld != GetWorld() && IsValid(ServerWorld->GetGameState()))
    {
        if (USyncProbeSubsystem* Source = ServerWorld->GetSubsystem<USyncProbeSubsystem>()) return Source;
    }
    return this;
}

void USyncProbeSubsystem::RefreshNetworkStatsIfNeeded()
{
    const double CurrentTime = FPlatformTime::Seconds();
    if (LastStatsUpdateTime >= 0.0 && CurrentTime - LastStatsUpdateTime < StatsUpdateInterval) return;
    UpdateNetworkStats();
    LastStatsUpdateTime = CurrentTime;
}

void USyncProbeSubsystem::GetPlayerStatLines(const APlayerState* PlayerState, TArray<FSyncProbeStatLine>& Lines) const
{
    Lines.Reset();
    if (!IsValid(PlayerState)) return;
    const FSyncProbePerformanceTargets& Targets = GetPerformanceTargets();
    const FSyncProbeConnectionStats* FoundStats = CachedPlayerStats.Find(PlayerState->GetPlayerId());
    const FSyncProbeConnectionStats Stats = FoundStats ? *FoundStats : FSyncProbeConnectionStats();
    ETargetStatus Worst = ETargetStatus::Neutral;

    if (Stats.bIsLocalHost)
    {
        Lines.Add({TEXT("Host - Local (no remote connection)"), NeutralColor});
    }
    else
    {
        AddMetric(Lines, Worst, TEXT("Ping"), Stats.PingMs, Targets.MaxPingMs, TEXT("ms"));
        AddMetric(Lines, Worst, TEXT("Jitter"), Stats.JitterMs, Targets.MaxJitterMs, TEXT("ms"));
        AddMetric(Lines, Worst, TEXT("Loss RX"), Stats.LossRX, Targets.MaxPacketLossPercent, TEXT("%"));
        AddMetric(Lines, Worst, TEXT("Loss TX"), Stats.LossTX, Targets.MaxPacketLossPercent, TEXT("%"));
        AddMetric(Lines, Worst, TEXT("Download"), Stats.DownloadKBps, Targets.DownloadBudgetKBps, TEXT("KB/s"), true);
        AddMetric(Lines, Worst, TEXT("Upload"), Stats.UploadKBps, Targets.UploadBudgetKBps, TEXT("KB/s"), true);

        AddTotal(Lines, TEXT("Total RX"), Stats.TotalRXMB);
        AddTotal(Lines, TEXT("Total TX"), Stats.TotalTXMB);

        const bool bPartial = !Stats.bHasConnection || !IsValidMetric(Stats.PingMs) || !IsValidMetric(Stats.JitterMs) || !IsValidMetric(Stats.LossRX) || !IsValidMetric(Stats.LossTX) || (Targets.DownloadBudgetKBps > 0 && !IsValidMetric(Stats.DownloadKBps)) || (Targets.UploadBudgetKBps > 0 && !IsValidMetric(Stats.UploadKBps));
        const FString Summary = bPartial ? FString::Printf(TEXT("%s | Partial data"), GetStatusLabel(Worst)) : FString(GetStatusLabel(Worst));

        Lines.Insert(FSyncProbeStatLine{Summary, bPartial && Worst == ETargetStatus::Good ? NeutralColor : GetStatusColor(Worst)}, 0);
    }
    Lines.Insert(FSyncProbeStatLine{PlayerState->GetPlayerName(), FLinearColor::White}, 0);
}

void USyncProbeSubsystem::DrawNetworkStats(AHUD* HUD, UCanvas* Canvas)
{
    UWorld* World = GetWorld();

    if (!IsValid(World) || !IsValid(HUD) || HUD->GetWorld() != World || !IsValid(Canvas) || !GEngine || World->GetNetMode() == NM_DedicatedServer)
        return;

    APlayerController* Viewer = HUD->GetOwningPlayerController();
    AGameStateBase* GameState = World->GetGameState();
    UFont* Font = GEngine->GetSmallFont();

    if (!IsValid(Viewer) || !Viewer->IsLocalController() || !IsValid(GameState) || !IsValid(Font))
        return;

    USyncProbeSubsystem* Source = ResolveStatsSource();
    Source->RefreshNetworkStatsIfNeeded();
    FVector CameraLocation;
    FRotator CameraRotation;
    Viewer->GetPlayerViewPoint(CameraLocation, CameraRotation);
    const float LineHeight = FMath::Max(15.0f, static_cast<float>(Font->GetMaxCharHeight()) + 2.0f);
    for (APlayerState* PlayerState : GameState->PlayerArray)
    {
        if (!IsValid(PlayerState))
            continue;

        APawn* Pawn = PlayerState->GetPawn();

        if (!IsValid(Pawn))
            continue;

        FVector Origin, Extent;
        Pawn->GetActorBounds(true, Origin, Extent);

        const FVector Location = Origin + FVector(0.0, 0.0, Extent.Z + 30.0);

        if (FVector::DotProduct(Location - CameraLocation, CameraRotation.Vector()) <= 0.0)
            continue;

        const FVector Projected = HUD->Project(Location, false);

        if (!FMath::IsFinite(Projected.X) || !FMath::IsFinite(Projected.Y) || Projected.X < 0 || Projected.Y < 0 || Projected.X > Canvas->SizeX || Projected.Y > Canvas->SizeY)
            continue;

        TArray<FSyncProbeStatLine> Lines;
        Source->GetPlayerStatLines(PlayerState, Lines);
        float Y = FMath::Max(0.0f, static_cast<float>(Projected.Y) - Lines.Num() * LineHeight);

        for (const FSyncProbeStatLine& Line : Lines)
        {
            FCanvasTextItem Item(FVector2D(Projected.X, Y), FText::FromString(Line.Text), Font, Line.Color);
            Item.bCentreX = true;
            Item.EnableShadow(FLinearColor::Black);
            Canvas->DrawItem(Item);
            Y += LineHeight;
        }
    }
}

void USyncProbeSubsystem::UpdateNetworkStats()
{
    CachedPlayerStats.Reset();
    UWorld* World = GetWorld();
    if (!IsValid(World)) return;

    UWorld* ServerWorld = FindServerWorld();
    if (IsValid(ServerWorld))
    {
        for (FConstPlayerControllerIterator It = ServerWorld->GetPlayerControllerIterator(); It; ++It)
        {
            APlayerController* PC = It->Get();
            if (!IsValid(PC) || !IsValid(PC->PlayerState)) continue;
            UNetConnection* Connection = PC->GetNetConnection();
            FSyncProbeConnectionStats Stats = ReadConnectionStats(Connection);
            Stats.bIsLocalHost = !Connection && PC->IsLocalController();
            CachedPlayerStats.Add(PC->PlayerState->GetPlayerId(), Stats);
        }
    }
    else if (UNetDriver* NetDriver = World->GetNetDriver())
    {
        UNetConnection* Connection = NetDriver->ServerConnection;
        APlayerController* PC = World->GetFirstPlayerController();
        if (IsValid(Connection) && IsValid(PC) && IsValid(PC->PlayerState)) CachedPlayerStats.Add(PC->PlayerState->GetPlayerId(), ReadConnectionStats(Connection));
    }
    if (AGameStateBase* GameState = World->GetGameState())
    {
        for (APlayerState* PlayerState : GameState->PlayerArray)
        {
            if (!IsValid(PlayerState)) continue;
            FSyncProbeConnectionStats& Stats = CachedPlayerStats.FindOrAdd(PlayerState->GetPlayerId());
            if (!Stats.bHasConnection && !Stats.bIsLocalHost) Stats.PingMs = PlayerState->GetPingInMilliseconds();
        }
    }
}
