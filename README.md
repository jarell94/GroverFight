# Homestead

Homestead is a single-player Unreal Engine 5.8 C++ prototype in the GroverFight project. The first mission starts in an unpowered stronghold. Bring a regulator and scrap home from the salvage yard, restore the lights, and put the workbench to use.

## Open and play on Mac

1. Install UE 5.8 and select your full Xcode installation. Check `xcode-select -p`, `xcodebuild -version`, and `xcrun --sdk macosx metal --version`. If Metal is missing, run `xcodebuild -downloadComponent metalToolchain`.
2. Build the editor target from the project root, substituting your engine location if needed.

   ```sh
   UE="/Users/Shared/Epic Games/UE_5.8"
   "$UE/Engine/Build/BatchFiles/Mac/Build.sh" GroverFightEditor Mac Development -Project="$PWD/GroverFight.uproject" -WaitMutex
   open GroverFight.uproject
   ```

3. Press Play in Selected Viewport and focus the viewport. The C++ game mode spawns the graybox during Play. For a saved project level, enable the Python Editor Script Plugin and use **File > Execute Python Script** to run `Scripts/create_homestead_map.py`. This creates `/Game/Maps/Homestead`. Open that level and press Play. The existing default map also supports Play before you generate the project level.

## Mission

- Use **WASD** to move and the **mouse** to look. Press **E** near a station when its prompt appears.
- Talk to Morgan or inspect the generator. The first workbench interaction should report that it needs power.
- Follow the road out of the gate to the salvage yard. Defeat the guard, then collect the regulator and three scrap.
- Deposit the supplies in stronghold storage. Interact with the generator to install the regulator, then talk to Morgan to assign the workbench. Interact with the workbench to craft a dressing.
- Walk outside the gate and press **Q** to heal missing health. If you are at full health, walk over the marked live cable across the road.
- Press **R** after defeat to recover at home with your supplies. Restart Play to check the save. For a fresh mission, back up and move `Saved/SaveGames/HomesteadFirstPlayable.sav` while the game is closed.

## Combat and practice

| Input | Effect |
|---|---|
| J | Jab. Tap again near contact for cross and then palm. |
| K | Hook kick. After cross, chains into flurry. |
| Away + K | Launcher. |
| Toward + K | Three-hit flurry. Tap near launcher impact to juggle. |
| L | Throw, or finish a grounded opponent at 20 HP or less within 170 cm and 35 degrees. |
| Left Shift | Guard while idle. |
| Space | Dodge in the held direction, or back by default. |
| T | Enter or leave score-free practice. |
| V | Switch between flat and 3D views in practice. |
| F | Set up the grounded 20 HP practice dummy. |
| R | Reset the drill or CPU duel. |
| H | Switch between the mission and the scored CPU duel. |
| Tab | Toggle combat debug information. |

In flat practice, tap J near each impact for 79 HP remaining. Reset, hold A and tap K, then hold D and tap K near launcher impact for three airborne hits and 79 HP remaining. F then L should knock out the dummy without changing the score. Switch sides and repeat directional attacks, then use H from the mission to verify a CPU knockout scores exactly once.

## Verification

```sh
g++ -std=c++17 -Wall -Wextra -Werror Tests/rules.cpp -o /tmp/groverfight-rules && /tmp/groverfight-rules
g++ -std=c++17 -Wall -Wextra -Werror Tests/homestead.cpp -o /tmp/groverfight-homestead && /tmp/groverfight-homestead
```

The standalone suites exercise the combat rules and mission inventory transitions. Unreal Play is needed to verify input, rendering, audio, and save/load. See [LOCAL_AI.md](LOCAL_AI.md) for the local Unreal MCP setup.
