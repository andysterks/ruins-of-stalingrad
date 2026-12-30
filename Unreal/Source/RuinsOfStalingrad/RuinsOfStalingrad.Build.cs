using UnrealBuildTool;

public class RuinsOfStalingrad : ModuleRules
{
    public RuinsOfStalingrad(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        if (Target.bBuildEditor) PrivateDependencyModuleNames.Add("AudioMixer");
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "ProceduralMeshComponent", "MeshDescription", "StaticMeshDescription", "SlateCore", "ApplicationCore", "ImageWrapper", "WebSockets", "Voice", "SignalProcessing", "RenderCore", "RHI" });
    }
}
