#include "SNetworkSimulationPanel.h"
#include "SNetworkMonitoringPanel.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "SyncProbeSubsystem.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    TSharedRef<SWidget> MakePerformanceProfileButton(const TCHAR* Label, const TCHAR* Tooltip, ESyncProbePerformanceProfile Profile)
    {
        return SNew(SButton).Text(FText::FromString(Label)).ToolTipText(FText::FromString(Tooltip)).HAlign(HAlign_Center).ContentPadding(FMargin(8.0f, 10.0f))
            .ButtonColorAndOpacity_Lambda([Profile]() { return FSlateColor(USyncProbeSubsystem::GetPerformanceProfile() == Profile ? FLinearColor(0.30f, 0.1f, 0.72f) : FLinearColor(0.18f, 0.18f, 0.18f)); })
            .OnClicked_Lambda([Profile]() { USyncProbeSubsystem::SetPerformanceProfile(Profile); return FReply::Handled(); });
    }

    TSharedRef<SWidget> MakeTargetRow(const TCHAR* Label, const TCHAR* Tooltip, float FSyncProbePerformanceTargets::* Member, float MaxValue)
    {
        return SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
            [
                SNew(STextBlock).Text(FText::FromString(Label)).ToolTipText(FText::FromString(Tooltip))
            ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(SNumericEntryBox<float>).MinDesiredValueWidth(90.0f).AllowSpin(true).MinValue(0.0f).MaxValue(MaxValue).MinSliderValue(0.0f).MaxSliderValue(MaxValue)
                .Value_Lambda([Member]() -> TOptional<float> { return USyncProbeSubsystem::GetPerformanceTargets().*Member; })
                .OnValueChanged_Lambda([Member](float Value) { USyncProbeSubsystem::SetPerformanceTarget(Member, Value); })
                .OnValueCommitted_Lambda([Member](float Value, ETextCommit::Type) { USyncProbeSubsystem::SetPerformanceTarget(Member, Value); })
            ];
    }
}

void SNetworkSimulationPanel::Construct(const FArguments& InArgs)
{
    Controller = InArgs._Controller;
    ChildSlot
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(8.0f, 8.0f, 8.0f, 4.0f)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2.0f)
            [
                SNew(SButton).Text(FText::FromString(TEXT("Simulation"))).HAlign(HAlign_Center).ContentPadding(FMargin(8.0f, 10.0f)).ButtonColorAndOpacity(this, &SNetworkSimulationPanel::GetPageColor, 0).OnClicked(this, &SNetworkSimulationPanel::OnPageClicked, 0)
            ]
            + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2.0f)
            [
                SNew(SButton).Text(FText::FromString(TEXT("Monitoring"))).HAlign(HAlign_Center).ContentPadding(FMargin(8.0f, 10.0f)).ButtonColorAndOpacity(this, &SNetworkSimulationPanel::GetPageColor, 1).OnClicked(this, &SNetworkSimulationPanel::OnPageClicked, 1)
            ]
        ]
        + SVerticalBox::Slot().FillHeight(1.0f)
        [
            SAssignNew(PageSwitcher, SWidgetSwitcher).WidgetIndex(0)
            + SWidgetSwitcher::Slot()
            [
                BuildSimulationPage()
            ]
            + SWidgetSwitcher::Slot()
            [
                SAssignNew(MonitoringPanel, SNetworkMonitoringPanel)
            ]
        ]
    ];
}

FReply SNetworkSimulationPanel::OnPageClicked(int32 PageIndex)
{
    ActivePage = PageIndex;
    PageSwitcher->SetActiveWidgetIndex(ActivePage);
    MonitoringPanel->SetMonitoringActive(ActivePage == 1);
    return FReply::Handled();
}

FSlateColor SNetworkSimulationPanel::GetPageColor(int32 PageIndex) const
{
    return FSlateColor(ActivePage == PageIndex ? FLinearColor(0.30f, 0.1f, 0.72f) : FLinearColor(0.18f, 0.18f, 0.18f));
}

TSharedRef<SWidget> SNetworkSimulationPanel::BuildSimulationPage()
{
    return SNew(SScrollBox)
        + SScrollBox::Slot()
        [
            SNew(SBorder)
            .Padding(FMargin(18.0f))
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("Network Conditions"))).Font(FAppStyle::GetFontStyle("HeadingFont"))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("Emulation Target")))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
                [
                    SNew(SComboButton).OnGetMenuContent(this, &SNetworkSimulationPanel::BuildTargetMenu).ButtonContent()
                    [
                        SNew(STextBlock).Text(this, &SNetworkSimulationPanel::GetTargetText)
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
                [
                    SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Select all players or a local PIE client. The local host has no separate network connection.")))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2.0f)
                    [
                        SNew(SButton).Text(FText::FromString(TEXT("Ideal"))).HAlign(HAlign_Center).ContentPadding(FMargin(8.0f, 10.0f))
                        .ButtonColorAndOpacity(this, &SNetworkSimulationPanel::GetProfileColor, ESyncProbeProfile::Ideal)
                        .OnClicked(this, &SNetworkSimulationPanel::OnProfileClicked, ESyncProbeProfile::Ideal)
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2.0f)
                    [
                        SNew(SButton).Text(FText::FromString(TEXT("Stable"))).HAlign(HAlign_Center).ContentPadding(FMargin(8.0f, 10.0f))
                        .ButtonColorAndOpacity(this, &SNetworkSimulationPanel::GetProfileColor, ESyncProbeProfile::Stable)
                        .OnClicked(this, &SNetworkSimulationPanel::OnProfileClicked, ESyncProbeProfile::Stable)
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2.0f)
                    [
                        SNew(SButton).Text(FText::FromString(TEXT("Unstable"))).HAlign(HAlign_Center).ContentPadding(FMargin(8.0f, 10.0f))
                        .ButtonColorAndOpacity(this, &SNetworkSimulationPanel::GetProfileColor, ESyncProbeProfile::Unstable)
                        .OnClicked(this, &SNetworkSimulationPanel::OnProfileClicked, ESyncProbeProfile::Unstable)
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2.0f)
                    [
                        SNew(SButton).Text(FText::FromString(TEXT("Custom"))).HAlign(HAlign_Center).ContentPadding(FMargin(8.0f, 10.0f))
                        .ButtonColorAndOpacity(this, &SNetworkSimulationPanel::GetProfileColor, ESyncProbeProfile::Custom)
                        .OnClicked(this, &SNetworkSimulationPanel::OnProfileClicked, ESyncProbeProfile::Custom)
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
                [
                    SNew(SSeparator)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("Latency")))
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        SNew(STextBlock).Text(this, &SNetworkSimulationPanel::GetLatencyText)
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 16.0f)
                [
                    SNew(SSlider).Value(this, &SNetworkSimulationPanel::GetLatencyValue).OnValueChanged(this, &SNetworkSimulationPanel::OnLatencyChanged)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("Jitter")))
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        SNew(STextBlock).Text(this, &SNetworkSimulationPanel::GetJitterText)
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 16.0f)
                [
                    SNew(SSlider).Value(this, &SNetworkSimulationPanel::GetJitterValue).OnValueChanged(this, &SNetworkSimulationPanel::OnJitterChanged)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("Packet Loss")))
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        SNew(STextBlock).Text(this, &SNetworkSimulationPanel::GetPacketLossText)
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 20.0f)
                [
                    SNew(SSlider).Value(this, &SNetworkSimulationPanel::GetPacketLossValue).OnValueChanged(this, &SNetworkSimulationPanel::OnPacketLossChanged)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
                [
                    SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(12.0f, 11.0f))
                    .ButtonColorAndOpacity(this, &SNetworkSimulationPanel::GetToggleColor)
                    .Text(this, &SNetworkSimulationPanel::GetToggleText)
                    .OnClicked(this, &SNetworkSimulationPanel::OnToggleClicked)
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock).AutoWrapText(true).Text(this, &SNetworkSimulationPanel::GetStatusText)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 16.0f, 0.0f, 12.0f)
                [
                    SNew(SSeparator)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("Performance Targets"))).Font(FAppStyle::GetFontStyle("HeadingFont"))
                    ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [
                        SNew(SButton).Text(FText::FromString(TEXT("Reset"))).OnClicked_Lambda([]() { USyncProbeSubsystem::ResetPerformanceTargets(); return FReply::Handled(); })
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
                [
                    SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Set acceptable limits for measured network performance. These targets do not modify network simulation.")))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2.0f)
                    [
                        MakePerformanceProfileButton(TEXT("Competitive"), TEXT("Strict targets for latency-sensitive games."), ESyncProbePerformanceProfile::Competitive)
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2.0f)
                    [
                        MakePerformanceProfileButton(TEXT("Balanced"), TEXT("General-purpose targets for multiplayer games."), ESyncProbePerformanceProfile::Balanced)
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2.0f)
                    [
                        MakePerformanceProfileButton(TEXT("Casual"), TEXT("Relaxed targets for less latency-sensitive games."), ESyncProbePerformanceProfile::Casual)
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2.0f)
                    [
                        MakePerformanceProfileButton(TEXT("Custom"), TEXT("Keep the current targets and edit them manually."), ESyncProbePerformanceProfile::Custom)
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
                [
                    MakeTargetRow(TEXT("Max Ping (ms)"), TEXT("Maximum measured round-trip ping in milliseconds."), &FSyncProbePerformanceTargets::MaxPingMs, 2000.0f)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
                [
                    MakeTargetRow(TEXT("Max Jitter (ms)"), TEXT("Maximum measured average jitter in milliseconds."), &FSyncProbePerformanceTargets::MaxJitterMs, 1000.0f)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
                [
                    MakeTargetRow(TEXT("Max Packet Loss (%)"), TEXT("Maximum measured loss in each direction (RX and TX)."), &FSyncProbePerformanceTargets::MaxPacketLossPercent, 100.0f)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
                [
                    MakeTargetRow(TEXT("Download Budget (KB/s)"), TEXT("Maximum download rate per connection. Set to 0 to disable this target."), &FSyncProbePerformanceTargets::DownloadBudgetKBps, 100000.0f)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
                [
                    MakeTargetRow(TEXT("Upload Budget (KB/s)"), TEXT("Maximum upload rate per connection. Set to 0 to disable this target."), &FSyncProbePerformanceTargets::UploadBudgetKBps, 100000.0f)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 6.0f)
                [
                    SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Bandwidth budgets are independent of performance profiles. Set a budget to 0 to disable its evaluation.")))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("OK: within target"))).ColorAndOpacity(FSlateColor(FLinearColor(0.25f, 0.9f, 0.45f)))
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("Warning: up to 25% over target"))).ColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.55f, 0.12f)))
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("Critical: more than 25% over target"))).ColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.22f, 0.22f)))
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("Neutral: unavailable or not evaluated"))).ColorAndOpacity(FSlateColor(FLinearColor(0.65f, 0.65f, 0.65f)))
                ]
            ]
        ];
}

TSharedRef<SWidget> SNetworkSimulationPanel::BuildTargetMenu()
{
    FMenuBuilder Menu(true, nullptr);
    if (!Controller.IsValid()) return Menu.MakeWidget();
    const TWeakPtr<FSyncProbeSimulationController> WeakController = Controller;
    Menu.AddMenuEntry(FText::FromString(TEXT("Global - All Players")), FText::FromString(TEXT("Apply network emulation to all local PIE NetDrivers.")), FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([WeakController]() { if (const TSharedPtr<FSyncProbeSimulationController> Pinned = WeakController.Pin()) Pinned->SetGlobalTarget(); })));
    TArray<FSyncProbeEmulationTarget> Targets;
    Controller->GetAvailableTargets(Targets);
    if (Targets.IsEmpty()) Menu.AddWidget(SNew(STextBlock).Text(FText::FromString(TEXT("No connected local PIE client"))), FText::GetEmpty());
    for (const FSyncProbeEmulationTarget& Target : Targets)
    {
        Menu.AddMenuEntry(FText::FromString(Target.Label), FText::FromString(TEXT("Emulate incoming and outgoing traffic for this client only.")), FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([WeakController, Target]() { if (const TSharedPtr<FSyncProbeSimulationController> Pinned = WeakController.Pin()) Pinned->SetPlayerTarget(Target); })));
    }
    return Menu.MakeWidget();
}

FText SNetworkSimulationPanel::GetTargetText() const
{
    return FText::FromString(Controller.IsValid() ? Controller->GetTargetLabel() : FString(TEXT("Global - All Players")));
}

FReply SNetworkSimulationPanel::OnProfileClicked(ESyncProbeProfile InProfile)
{
    if (Controller.IsValid()) Controller->SetProfile(InProfile);
    return FReply::Handled();
}

FReply SNetworkSimulationPanel::OnToggleClicked()
{
    if (Controller.IsValid()) Controller->SetEnabled(!Controller->IsEnabled());
    return FReply::Handled();
}

void SNetworkSimulationPanel::OnLatencyChanged(float Value)
{
    if (Controller.IsValid()) Controller->SetLatency(FMath::RoundToInt(Value * 500.0f));
}

void SNetworkSimulationPanel::OnJitterChanged(float Value)
{
    if (Controller.IsValid()) Controller->SetJitter(FMath::RoundToInt(Value * 100.0f));
}

void SNetworkSimulationPanel::OnPacketLossChanged(float Value)
{
    if (Controller.IsValid()) Controller->SetPacketLoss(FMath::RoundToInt(Value * 30.0f));
}

FSlateColor SNetworkSimulationPanel::GetProfileColor(ESyncProbeProfile InProfile) const
{
    return FSlateColor(Controller.IsValid() && Controller->GetProfile() == InProfile ? FLinearColor(0.30f, 0.1f, 0.72f) : FLinearColor(0.18f, 0.18f, 0.18f));
}

FSlateColor SNetworkSimulationPanel::GetToggleColor() const
{
    return FSlateColor(Controller.IsValid() && Controller->IsEnabled() ? FLinearColor(0.12f, 0.49f, 0.33f) : FLinearColor(0.22f, 0.35f, 0.54f));
}

FText SNetworkSimulationPanel::GetToggleText() const
{
    return FText::FromString(Controller.IsValid() && Controller->IsEnabled() ? TEXT("Simulation Enabled") : TEXT("Enable Simulation"));
}

FText SNetworkSimulationPanel::GetStatusText() const
{
    if (!Controller.IsValid() || !Controller->IsEnabled()) return FText::FromString(TEXT("Simulation disabled"));
    const int32 Count = Controller->GetAppliedDriverCount();
    if (Count == 0 && !Controller->IsGlobalTarget()) return FText::FromString(TEXT("Selected client unavailable. Choose another target. No emulation applied."));
    if (Count == 0) return FText::FromString(TEXT("Simulation enabled. Start a multiplayer PIE session to apply these settings."));
    if (!Controller->IsGlobalTarget()) return FText::FromString(FString::Printf(TEXT("Simulation active on %s."), *Controller->GetTargetLabel()));
    return FText::FromString(FString::Printf(TEXT("Simulation active on %d PIE NetDriver(s)."), Count));
}

FText SNetworkSimulationPanel::GetLatencyText() const
{
    return FText::FromString(FString::Printf(TEXT("%d ms"), Controller.IsValid() ? Controller->GetSettings().LatencyMs : 0));
}

FText SNetworkSimulationPanel::GetJitterText() const
{
    return FText::FromString(FString::Printf(TEXT("%d ms"), Controller.IsValid() ? Controller->GetSettings().JitterMs : 0));
}

FText SNetworkSimulationPanel::GetPacketLossText() const
{
    return FText::FromString(FString::Printf(TEXT("%d %%"), Controller.IsValid() ? Controller->GetSettings().PacketLossPercent : 0));
}

float SNetworkSimulationPanel::GetLatencyValue() const
{
    return Controller.IsValid() ? Controller->GetSettings().LatencyMs / 500.0f : 0.0f;
}

float SNetworkSimulationPanel::GetJitterValue() const
{
    return Controller.IsValid() ? Controller->GetSettings().JitterMs / 100.0f : 0.0f;
}

float SNetworkSimulationPanel::GetPacketLossValue() const
{
    return Controller.IsValid() ? Controller->GetSettings().PacketLossPercent / 30.0f : 0.0f;
}
