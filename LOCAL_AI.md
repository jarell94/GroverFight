# Connect local Codex to GroverFight

Use a fresh checkout on the machine running Unreal Editor. Install UE 5.8, a compatible C++ toolchain and the [Codex CLI](https://developers.openai.com/codex/cli/). Keep your UE 5.5 checkout separate.

```sh
git clone --branch ue58-ai-practice https://github.com/jarell94/GroverFight.git GroverFight58
cd GroverFight58
```

1. Open GroverFight.uproject, rebuild the editor module and confirm Edit > Plugins shows Unreal MCP and All Toolsets enabled. These experimental plugins are selected for the editor target only.
2. In Editor Preferences > General > Model Context Protocol disable Auto Start Server if you prefer on-demand sessions. Keep the default loopback address. Do not expose or forward the port.
3. In the editor Output Log console run `ModelContextProtocol.StartServer` if needed, then `ModelContextProtocol.GenerateClientConfig Codex`. If a Codex config exists, inspect it and merge the endpoint manually. Keep local configuration out of Git.
4. Start `codex` from this checkout, sign in and trust the project after review. Check /mcp for the Unreal server. Ask it to list available editor tools and identify the active project and map without making changes. Verify the checkout before allowing edits. Close other editor sessions if the port is occupied.
5. Run `ModelContextProtocol.StopServer` when done. The connection belongs to the local Codex session.

## First playtest

Press Play and focus the viewport. T resets to practice with a passive dummy at 128 cm. Tab shows impact count and distance. The dummy can still be pushed. R restores both fighters.

- Tap J near each contact for jab, cross, palm. Expect 79 HP remaining.
- Reset. Hold A and tap K, release A, then hold D and tap K near launcher impact. Expect three airborne hits and 79 HP remaining.
- Press F, then L. Expect a KO with no score change. T restores the CPU duel.

## First development prompt

“Read AGENTS.md and verify the practice drills. Then prototype a 3D arena in a new project map with a floor, lights, camera and two visible fighter proxies. Keep the score and health HUD, hide its opaque backdrop and drawn fighters in 3D mode, and preserve the original arena as a fallback. Show a Play screenshot and report any unverified steps.”

[Epic setup reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-mcp-in-unreal-editor?application_version=5.8) · [Unreal Sensei tutorial](https://www.youtube.com/watch?v=R_HFCPd5eAw)
