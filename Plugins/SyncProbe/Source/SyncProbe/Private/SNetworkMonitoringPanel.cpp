#include "SNetworkMonitoringPanel.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Styling/AppStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SNetworkMonitoringPanel::Construct(const FArguments& InArgs)
{
    ChildSlot
    [
        SNew(SScrollBox)
        + SScrollBox::Slot()
        [
            SNew(SBorder).Padding(FMargin(18.0f))
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
                [
                    SNew(STextBlock).Text(FText::FromString(TEXT("Network Monitoring"))).Font(FAppStyle::GetFontStyle("HeadingFont"))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
                [
                    SAssignNew(SessionStatus, STextBlock).Text(FText::FromString(TEXT("Start a multiplayer PIE session to monitor players."))).AutoWrapText(true)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 12.0f, 0.0f)
                    [
                        SNew(STextBlock).Text(FText::FromString(TEXT("Player")))
                    ]
                    + SHorizontalBox::Slot().FillWidth(1.0f)
                    [
                        SAssignNew(PlayerComboBox, SComboBox<TSharedPtr<FPlayerOption>>).OptionsSource(&PlayerOptions).OnGenerateWidget(this, &SNetworkMonitoringPanel::MakePlayerOption).OnSelectionChanged(this, &SNetworkMonitoringPanel::OnPlayerSelected)
                        .IsEnabled_Lambda([this]() { return PlayerOptions.Num() > 0; })
                        [
                            SNew(STextBlock).Text(this, &SNetworkMonitoringPanel::GetSelectedPlayerText)
                        ]
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
                [
                    SNew(SSeparator)
                ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SAssignNew(StatRows, SVerticalBox)
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 16.0f, 0.0f, 0.0f)
                [
                    SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Colors follow the current Performance Targets. Measurements use the same network statistics as the in-game overlay.")))
                ]
            ]
        ]
    ];
}

void SNetworkMonitoringPanel::SetMonitoringActive(bool bActive)
{
    bMonitoringActive = bActive;
    if (!bMonitoringActive) return;
    RefreshMonitoring();
    if (bTimerRegistered) return;
    bTimerRegistered = true;
    RegisterActiveTimer(USyncProbeSubsystem::GetStatsUpdateInterval(), FWidgetActiveTimerDelegate::CreateSP(this, &SNetworkMonitoringPanel::RefreshTimer));
}

EActiveTimerReturnType SNetworkMonitoringPanel::RefreshTimer(double CurrentTime, float DeltaTime)
{
    if (!bMonitoringActive)
    {
        bTimerRegistered = false;
        return EActiveTimerReturnType::Stop;
    }
    RefreshMonitoring();
    return EActiveTimerReturnType::Continue;
}

void SNetworkMonitoringPanel::RefreshMonitoring()
{
    USyncProbeSubsystem* Source = USyncProbeSubsystem::FindMonitoringSource();
    CurrentSource = Source;
    TArray<TSharedPtr<FPlayerOption>> NewOptions;
    FString NewSessionStatus = TEXT("Start a multiplayer PIE session to monitor players.");
    if (IsValid(Source))
    {
        Source->RefreshNetworkStatsIfNeeded();
        UWorld* World = Source->GetWorld();
        AGameStateBase* GameState = IsValid(World) ? World->GetGameState() : nullptr;
        if (IsValid(GameState))
        {
            for (APlayerState* PlayerState : GameState->PlayerArray)
            {
                if (!IsValid(PlayerState)) continue;
                const TSharedPtr<FPlayerOption>* Existing = PlayerOptions.FindByPredicate([PlayerState](const TSharedPtr<FPlayerOption>& Option) { return Option.IsValid() && Option->Player.Get() == PlayerState; });
                TSharedPtr<FPlayerOption> Option = Existing ? *Existing : MakeShared<FPlayerOption>();
                Option->Player = PlayerState;
                Option->Label = FString::Printf(TEXT("%s (ID: %d)"), *PlayerState->GetPlayerName(), PlayerState->GetPlayerId());
                NewOptions.Add(Option);
            }
        }
        NewSessionStatus = FString::Printf(TEXT("%d player(s) | Refresh: %.2f s"), NewOptions.Num(), USyncProbeSubsystem::GetStatsUpdateInterval());
    }
    if (SessionStatus->GetText().ToString() != NewSessionStatus) SessionStatus->SetText(FText::FromString(NewSessionStatus));
    if (NewOptions != PlayerOptions)
    {
        PlayerOptions = MoveTemp(NewOptions);
        PlayerComboBox->RefreshOptions();
        if (!PlayerOptions.Contains(SelectedPlayer))
        {
            SelectedPlayer.Reset();
            if (PlayerOptions.Num() > 0) SelectedPlayer = PlayerOptions[0];
        }
        if (SelectedPlayer.IsValid()) PlayerComboBox->SetSelectedItem(SelectedPlayer);
        else PlayerComboBox->ClearSelection();
    }
    RefreshSelectedStats();
}

void SNetworkMonitoringPanel::OnPlayerSelected(TSharedPtr<FPlayerOption> Option, ESelectInfo::Type SelectInfo)
{
    SelectedPlayer = Option;
    RefreshSelectedStats();
}

TSharedRef<SWidget> SNetworkMonitoringPanel::MakePlayerOption(TSharedPtr<FPlayerOption> Option) const
{
    return SNew(STextBlock).Text_Lambda([Option]() { return Option.IsValid() ? FText::FromString(Option->Label) : FText::GetEmpty(); });
}

FText SNetworkMonitoringPanel::GetSelectedPlayerText() const
{
    return SelectedPlayer.IsValid() && SelectedPlayer->Player.IsValid() ? FText::FromString(SelectedPlayer->Label) : FText::FromString(TEXT("No player available"));
}

void SNetworkMonitoringPanel::RefreshSelectedStats()
{
    TArray<FSyncProbeStatLine> Lines;
    if (USyncProbeSubsystem* Source = CurrentSource.Get())
    {
        if (SelectedPlayer.IsValid() && SelectedPlayer->Player.IsValid()) Source->GetPlayerStatLines(SelectedPlayer->Player.Get(), Lines);
    }
    bool bRebuild = Lines.Num() != StatRowWidgets.Num();
    if (!bRebuild)
    {
        for (int32 Index = 0; Index < Lines.Num(); ++Index)
        {
            FString Label, Value;
            const bool bSplit = Index >= 2 && Lines[Index].Text.Split(TEXT(": "), &Label, &Value);
            if (bSplit != StatRowWidgets[Index].Value.IsValid())
            {
                bRebuild = true;
                break;
            }
        }
    }
    if (bRebuild)
    {
        StatRows->ClearChildren();
        StatRowWidgets.Reset();
        LastLines.Reset();
        for (int32 Index = 0; Index < Lines.Num(); ++Index)
        {
            FStatRowWidgets& Row = StatRowWidgets.AddDefaulted_GetRef();
            FString Label, Value;
            if (Index >= 2 && Lines[Index].Text.Split(TEXT(": "), &Label, &Value))
            {
                StatRows->AddSlot().AutoHeight().Padding(0.0f, 4.0f)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(0.35f).VAlign(VAlign_Center)
                    [
                        SAssignNew(Row.Label, STextBlock)
                    ]
                    + SHorizontalBox::Slot().FillWidth(0.65f).VAlign(VAlign_Center)
                    [
                        SAssignNew(Row.Value, STextBlock).Justification(ETextJustify::Right)
                    ]
                ];
            }
            else
            {
                StatRows->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
                [
                    SAssignNew(Row.Label, STextBlock).Font(Index == 0 ? FAppStyle::GetFontStyle("HeadingFont") : FAppStyle::GetFontStyle("NormalFont"))
                ];
            }
        }
    }
    for (int32 Index = 0; Index < Lines.Num(); ++Index)
    {
        const FSyncProbeStatLine& Line = Lines[Index];
        const FStatRowWidgets& Row = StatRowWidgets[Index];
        const bool bHasPrevious = LastLines.IsValidIndex(Index);
        if (!bHasPrevious || Line.Text != LastLines[Index].Text)
        {
            FString Label = Line.Text, Value;
            if (Row.Value.IsValid()) Line.Text.Split(TEXT(": "), &Label, &Value);
            if (Row.Label->GetText().ToString() != Label) Row.Label->SetText(FText::FromString(Label));
            if (Row.Value.IsValid() && Row.Value->GetText().ToString() != Value) Row.Value->SetText(FText::FromString(Value));
        }
        if (!bHasPrevious || Line.Color != LastLines[Index].Color)
        {
            Row.Label->SetColorAndOpacity(FSlateColor(Line.Color));
            if (Row.Value.IsValid()) Row.Value->SetColorAndOpacity(FSlateColor(Line.Color));
        }
    }
    LastLines = MoveTemp(Lines);
}
