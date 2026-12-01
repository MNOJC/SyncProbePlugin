#include "SyncProbeSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "Engine/NetConnection.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "DrawDebugHelpers.h"

void USyncProbeSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UpdateNetConnectionStats();
}

TStatId USyncProbeSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(USyncProbeSubsystem, STATGROUP_Tickables);
}

bool USyncProbeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::PIE;
}

UWorld* USyncProbeSubsystem::FindServerWorld() const
{
    UWorld* World = GetWorld();
    if (!IsValid(World) || !GEngine) return nullptr;
    if (World->GetNetMode() != NM_Client) return World;

    UWorld* ServerWorld = nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType != EWorldType::PIE) continue;
        UWorld* OtherWorld = Context.World();
        if (!IsValid(OtherWorld)) continue;
        if (OtherWorld->GetNetMode() != NM_ListenServer && OtherWorld->GetNetMode() != NM_DedicatedServer) continue;
        if (ServerWorld) return nullptr;
        ServerWorld = OtherWorld;
    }
    return ServerWorld;
}

FString USyncProbeSubsystem::FormatConnectionStats(const UNetConnection* Connection) const
{
    if (!IsValid(Connection)) return TEXT("No network connection");

    const bool bServerSide = Connection->GetWorld()->GetNetMode() != NM_Client;
    const double Ping = Connection->RawPingInSeconds * 1000.0;
    const float Jitter = Connection->GetAverageJitterInMS();
    const float InLoss = Connection->GetInLossPercentage().GetLossPercentage();
    const float OutLoss = Connection->GetOutLossPercentage().GetLossPercentage();
    const float Download = (bServerSide ? Connection->OutBytesPerSecond : Connection->InBytesPerSecond) / 1000.0f;
    const float Upload = (bServerSide ? Connection->InBytesPerSecond : Connection->OutBytesPerSecond) / 1000.0f;
    const float TotalReceived = (bServerSide ? Connection->OutTotalBytes : Connection->InTotalBytes) / 1000000.0f;
    const float TotalSent = (bServerSide ? Connection->InTotalBytes : Connection->OutTotalBytes) / 1000000.0f;

    return FString::Printf(TEXT("Ping: %.0f ms\nJitter: %.1f ms\nLoss RX: %.1f%% | TX: %.1f%%\nDownload: %.2f KB/s\nUpload: %.2f KB/s\nTotal RX: %.2f MB\nTotal TX: %.2f MB"), Ping, Jitter, bServerSide ? OutLoss : InLoss, bServerSide ? InLoss : OutLoss, Download, Upload, TotalReceived, TotalSent);
}

void USyncProbeSubsystem::UpdateNetConnectionStats()
{
    UWorld* World = GetWorld();
    if (!IsValid(World) || World->GetNetMode() == NM_DedicatedServer) return;

    AGameStateBase* GameState = World->GetGameState();
    if (!IsValid(GameState)) return;

    TMap<int32, FString> PlayerStats;
    UWorld* ServerWorld = FindServerWorld();

    if (IsValid(ServerWorld))
    {
        for (FConstPlayerControllerIterator It = ServerWorld->GetPlayerControllerIterator(); It; ++It)
        {
            APlayerController* PC = It->Get();
            if (!IsValid(PC) || !IsValid(PC->PlayerState)) continue;
            UNetConnection* Connection = PC->GetNetConnection();
            const FString Stats = !Connection && PC->IsLocalController() ? TEXT("Host - Local") : FormatConnectionStats(Connection);
            PlayerStats.Add(PC->PlayerState->GetPlayerId(), Stats);
        }
    }
    else if (UNetDriver* NetDriver = World->GetNetDriver())
    {
        UNetConnection* Connection = NetDriver->ServerConnection;
        APlayerController* PC = World->GetFirstPlayerController();
        if (IsValid(Connection) && IsValid(PC) && IsValid(PC->PlayerState))
        {
            PlayerStats.Add(PC->PlayerState->GetPlayerId(), FormatConnectionStats(Connection));
        }
    }

    for (APlayerState* PlayerState : GameState->PlayerArray)
    {
        if (!IsValid(PlayerState)) continue;
        APawn* Pawn = PlayerState->GetPawn();
        if (!IsValid(Pawn)) continue;

        const FString* Stats = PlayerStats.Find(PlayerState->GetPlayerId());
        const FString Text = Stats ? *Stats : FString::Printf(TEXT("Ping: %.0f ms\nJitter: N/A\nLoss: N/A"), PlayerState->GetPingInMilliseconds());
        FVector Origin, Extent;
        Pawn->GetActorBounds(true, Origin, Extent);
        const FVector Location = Origin + FVector(0.0f, 0.0f, Extent.Z + 30.0f);

        DrawDebugString(World, Location, Text, nullptr, FColor::White, 0.0f, true);
    }
}