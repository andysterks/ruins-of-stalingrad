using UnrealBuildTool;

public class RuinsOfStalingradTarget : TargetRules
{
    public RuinsOfStalingradTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("RuinsOfStalingrad");
    }
}
