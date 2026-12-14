using UnrealBuildTool;

public class AshenWardEditorTarget : TargetRules
{
    public AshenWardEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("AshenWard");
    }
}
