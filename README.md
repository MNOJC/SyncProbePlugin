# SyncProbe

SyncProbe is a C++ plugin for Unreal Engine designed to simplify network simulation, monitoring, and debugging during multiplayer development. Primarily aimed at **solo and independent developers**, it provides accessible, easy-to-use tools to test network conditions, identify performance issues, and improve multiplayer experiences without requiring advanced networking expertise.

## Download

The precompiled plugin is available in the **Releases** section of this repository.

[Download SyncProbe](../../releases)

No source code compilation is required when using a compatible Unreal Engine build.

## Features

### Network Simulation

- Latency, jitter and packet loss simulation.
- Global or individual client simulation.
- Presets: Ideal, Stable, Unstable and Custom.
- Real-time network condition adjustments.
- Automatic restoration of original network settings.

### Network Monitoring

- Individual player monitoring.
- Ping, jitter and packet loss statistics.
- Upload and download bandwidth monitoring.
- Total network data usage.
- In-game statistics overlay.

### Performance Targets

- Customizable network performance thresholds.
- Presets: Competitive, Balanced, Casual and Custom.
- Customizable bandwidth budgets.
- Color-coded performance indicators.

## Installation

1. Download the ZIP archive from the Releases section.
2. Extract the `SyncProbe` folder into your project's `Plugins` directory.
3. Open your Unreal Engine project.
4. Enable SyncProbe from `Edit > Plugins`.
5. Restart Unreal Editor if required.
6. Open SyncProbe from the toolbar or the `Window` menu.

## Quick Start

1. Set the number of players to at least 2.
2. Select `Play As Listen Server` or `Play As Client`.
3. Enable `Run Under One Process`.
4. Start a multiplayer PIE session.
5. Open SyncProbe and enable network simulation.
6. Select a simulation preset or customize your network conditions.
7. Open the Monitoring tab to analyze player network statistics.

## Compatibility

- **Unreal Engine:** 5.8
- **Platform:** Windows 64-bit
- **Plugin version:** 0.1.0
- **Language:** C++
- **Environment:** Unreal Editor

## Known Limitations

- Only supports Play In Editor (PIE) sessions.
- Requires `Run Under One Process` for full functionality.
- Some network statistics may be unavailable depending on the connection type.
- Settings are not saved between editor restarts.
- Other Unreal Engine versions and platforms have not been validated.
