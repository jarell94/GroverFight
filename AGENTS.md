# GroverFight development

Read README.md and LOCAL_AI.md. Keep changes on a feature branch. Never edit /Engine/Maps/Entry. Save new maps under /Game. The arena is drawn by RingHUD.cpp at runtime. An empty editor viewport is expected.

Keep Rules.h independent of Unreal. Preserve the 180 ms input buffer, one step per attack, single damage authority, three juggle hits and grounded finisher checks. RingMode drives both components. Do not add a second tick or duplicate hit events when adding animation.

Run the standalone tests, build GroverFightEditor and run the practice drills when available. Report each check separately. Keep local configuration and unlicensed assets out of commits.
