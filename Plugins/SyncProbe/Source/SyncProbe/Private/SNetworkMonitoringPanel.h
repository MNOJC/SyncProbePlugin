#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SComboBox.h"
#include "SyncProbeSubsystem.h"

class APlayerState;
class STextBlock;
class SVerticalBox;

class SNetworkMonitoringPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SNetworkMonitoringPanel) {}
    SLATE_END_ARGS()
    void Construct(const FArguments& InArgs);
    void SetMonitoringActive(bool bActive);
private:
    struct FPlayerOption
    {
        TWeakObjectPtr<APlayerState> Player;
        FString Label;
    };
    struct FStatRowWidgets
    {
        TSharedPtr<STextBlock> Label;
        TSharedPtr<STextBlock> Value;
    };
    EActiveTimerReturnType RefreshTimer(double CurrentTime, float DeltaTime);
    void RefreshMonitoring();
    void RefreshSelectedStats();
    void OnPlayerSelected(TSharedPtr<FPlayerOption> Option, ESelectInfo::Type SelectInfo);
    TSharedRef<SWidget> MakePlayerOption(TSharedPtr<FPlayerOption> Option) const;
    FText GetSelectedPlayerText() const;
    TArray<TSharedPtr<FPlayerOption>> PlayerOptions;
    TSharedPtr<FPlayerOption> SelectedPlayer;
    TSharedPtr<SComboBox<TSharedPtr<FPlayerOption>>> PlayerComboBox;
    TSharedPtr<STextBlock> SessionStatus;
    TSharedPtr<SVerticalBox> StatRows;
    TWeakObjectPtr<USyncProbeSubsystem> CurrentSource;
    TArray<FSyncProbeStatLine> LastLines;
    TArray<FStatRowWidgets> StatRowWidgets;
    bool bMonitoringActive = false;
    bool bTimerRegistered = false;
};
