# GroverFight

A single-player Unreal Engine 5.7 C++ arena fighter. Circle a CPU rival, launch them into a flurry and close out the round with a throw. You play in third person: the camera follows behind your fighter and keeps the rival in view. Fighters are built from Unreal's built-in shapes (blocky placeholder bodies), and the arena floor, rails and lights are created when you press Play. The HUD only draws health bars and text. No imported art or Blueprint setup is required.

## Open and play

1. Clone the repo or extract the GitHub ZIP. Install UE 5.7 and a compatible C++ toolchain. On Windows, use Visual Studio 2022 with Game development with C++, the MSVC v143 build tools (14.44) and a Windows SDK. Visual Studio 2026 is only experimental in 5.7. Follow Epic's Visual Studio setup guide for 5.7 for the exact components.
2. Open GroverFight.uproject and accept the module rebuild. If you are coming from an older engine version, delete Binaries, Intermediate and DerivedDataCache first. If the rebuild fails, generate project files and build GroverFightEditor in Development Editor / Win64. Check the first compiler error.
3. Press Play in Selected Viewport and click inside it. The editor map is intentionally empty until Play. Use Game Mode Override = None or RingMode if testing another map. Use Play, not Simulate.

## Controls

| Input | Effect |
|---|---|
| W / S | Walk toward / away from the rival. |
| A / D | Circle the rival. Movement is relative to the camera, and facing tracks the opponent between attacks. |
| J | Jab. Tap again near contact for cross, then palm. |
| K | Hook kick. After cross, chains into flurry. |
| Away + K | Launcher. Tap toward + K as it connects to juggle. |
| Toward + K | Three-hit flurry. |
| L | Throw within 170 cm. Finishes grounded opponents at 20 HP or less within 35 degrees of facing. |
| Left Shift | Guard while idle. Throws beat guard. |
| Space | Dodge in the held direction, or back by default. Can cancel after impact. |
| R | Reset the round. Scores persist until leaving Play. |
| Tab | Show move age, impact count, queued input, airborne time, distance and reach. |

## Combat implementation

Rules.h owns move timings in seconds, the 180 ms buffer, priority, damage, guard, hit stun and juggle limits. Dodge takes priority over grab, then strikes. RingMode.cpp steps both fighters from one tick, pauses the simulation briefly on contact, and applies the approach step once per attack. Contact correction is bounded and iterative. Simultaneous strikes resolve player first.

ARingFighter creates UCombatComponent in its constructor. It is visible in Blueprints and exposes LightAttack and GetHealth. Do not add a second component to a derived fighter. A component attached elsewhere needs a simulation driver. If reflection changes do not appear, close the editor and rebuild the editor target.

This prototype uses distance and facing checks, scripted airborne time, direct keyboard polling and timed hit windows. The 3D bodies are posed in code each frame (ARingFighter::UpdateVisual) from the same combat state the rules use. Skeletal animation, montage notifies, physics sweeps, audio, controller input and networking are outside this build. To use real character art later, replace the shape parts in ARingFighter with a skeletal mesh and animation blueprint.

## Verification

Run from the repository root with assertions enabled.

```sh
g++ -std=c++17 -Wall -Wextra -Werror Tests/rules.cpp -o /tmp/rules && /tmp/rules
```

The standalone tests exercise the same rules used by the component. Unreal compilation and playtesting are still pending. In Play, verify both fighters appear, J chains, launcher into flurry hits three times, guard stops strikes, L beats guard, KO scores once and R restores both health bars.
