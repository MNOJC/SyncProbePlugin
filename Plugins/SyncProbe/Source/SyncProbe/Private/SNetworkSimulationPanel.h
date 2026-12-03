#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateColor.h"
#include "Widgets/SCompoundWidget.h"
#include "SyncProbeSimulationController.h"

class SWidgetSwitcher;
class SNetworkMonitoringPanel;

class SNetworkSimulationPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SNetworkSimulationPanel) {}
        SLATE_ARGUMENT(TSharedPtr<FSyncProbeSimulationController>, Controller)
    SLATE_END_ARGS()
    void Construct(const FArguments& InArgs);
private:
    TSharedRef<SWidget> BuildSimulationPage();
    TSharedRef<SWidget> BuildTargetMenu();
    FText GetTargetText() const;
    FReply OnPageClicked(int32 PageIndex);
    FSlateColor GetPageColor(int32 PageIndex) const;
    TSharedPtr<SWidgetSwitcher> PageSwitcher;
    TSharedPtr<SNetworkMonitoringPanel> MonitoringPanel;
    int32 ActivePage = 0;
    FReply OnProfileClicked(ESyncProbeProfile InProfile);
    FReply OnToggleClicked();
    void OnLatencyChanged(float Value);
    void OnJitterChanged(float Value);
    void OnPacketLossChanged(float Value);
    FSlateColor GetProfileColor(ESyncProbeProfile InProfile) const;
    FSlateColor GetToggleColor() const;
    FText GetToggleText() const;
    FText GetStatusText() const;
    FText GetLatencyText() const;
    FText GetJitterText() const;
    FText GetPacketLossText() const;
    float GetLatencyValue() const;
    float GetJitterValue() const;
    float GetPacketLossValue() const;
    TSharedPtr<FSyncProbeSimulationController> Controller;
};
