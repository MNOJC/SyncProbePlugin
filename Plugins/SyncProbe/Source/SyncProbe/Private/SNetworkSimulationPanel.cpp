#include "SNetworkSimulationPanel.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SNetworkSimulationPanel::Construct(const FArguments& InArgs)
{
    Controller = InArgs._Controller;
    ChildSlot
    [
        SNew(SScrollBox)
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
            ]
        ]
    ];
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
    if (Count == 0) return FText::FromString(TEXT("Simulation enabled. Start a multiplayer PIE session to apply these settings."));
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
