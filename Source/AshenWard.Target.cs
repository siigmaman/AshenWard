using UnrealBuildTool;

public class AshenWardTarget : TargetRules
{
    public AshenWardTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("AshenWard");
    }
}
