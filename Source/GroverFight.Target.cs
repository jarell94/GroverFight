using UnrealBuildTool;

public class GroverFightTarget : TargetRules
{
    public GroverFightTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("GroverFight");
    }
}
