using UnrealBuildTool;

public class GroverFightEditorTarget : TargetRules
{
    public GroverFightEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
        ExtraModuleNames.Add("GroverFight");
    }
}
