using UnrealBuildTool;

public class GroverFightEditorTarget : TargetRules
{
    public GroverFightEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("GroverFight");
    }
}
