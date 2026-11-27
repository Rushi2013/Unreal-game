using UnrealBuildTool;
using System.Collections.Generic;
public class CarDemoEditorTarget : TargetRules
{
    public CarDemoEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        ExtraModuleNames.Add("CarDemo");
    }
}
