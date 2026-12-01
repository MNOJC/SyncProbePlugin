#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SyncProbeSubsystem.generated.h"

class UNetConnection;
class UWorld;

UCLASS()
class SYNCPROBE_API USyncProbeSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void UpdateNetConnectionStats();
	UWorld* FindServerWorld() const;
	FString FormatConnectionStats(const UNetConnection* Connection) const;
};