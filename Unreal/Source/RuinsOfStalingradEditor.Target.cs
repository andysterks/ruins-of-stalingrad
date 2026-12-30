using UnrealBuildTool;

public class RuinsOfStalingradEditorTarget : TargetRules
{
    public RuinsOfStalingradEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("RuinsOfStalingrad");
    }
}
