# GroverFight

A single-player Unreal Engine 5.8 C++ arena fighter. Circle a CPU rival, launch them into a flurry and close out the round with a throw. The HUD draws animated placeholder fighters over a two-dimensional arena. No imported art or Blueprint setup is required.

See [local AI setup and practice drills](LOCAL_AI.md). This experimental branch targets UE 5.8. The original UE 5.5 project remains on main.

## Open and play

1. Clone the repo or extract the GitHub ZIP. Install UE 5.8 and a compatible C++ toolchain. On Windows, use a Visual Studio version supported by your engine installation with Game development with C++ and a Windows SDK.
2. Open GroverFight.uproject and accept the module rebuild. If that fails, generate project files and build GroverFightEditor in Development Editor / Win64. Check the first compiler error.
3. Press Play in Selected Viewport and click inside it. The editor map is intentionally empty until Play. Use Game Mode Override = None or RingMode if testing another map. Use Play, not Simulate.

## Controls

| Input | Effect |
|---|---|
| T | Toggle practice and reset. Practice KOs never score. |
| F | In practice, reset in range with the dummy at 20 HP. |
| WASD | Move across the floor. Facing tracks the opponent between attacks. |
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

This prototype uses distance and facing checks, scripted airborne time, direct keyboard polling and timed hit windows. Skeletal animation, montage notifies, physics sweeps, audio, controller input and networking are outside this build.

## Verification

Run from the repository root with assertions enabled.

```sh
g++ -std=c++17 -Wall -Wextra -Werror Tests/rules.cpp -o /tmp/rules && /tmp/rules
```

The standalone tests exercise the same rules used by the component. Unreal compilation and playtesting are still pending. In Play, verify both fighters appear, J chains, launcher into flurry hits three times, guard stops strikes, L beats guard, KO scores once and R restores both health bars.
