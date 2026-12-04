using UnrealBuildTool;

public class GroverFightTarget : TargetRules
{
    public GroverFightTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
        ExtraModuleNames.Add("GroverFight");
    }
}
