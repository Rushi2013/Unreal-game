using UnrealBuildTool;
using System.Collections.Generic;
public class CarDemoTarget : TargetRules
{
    public CarDemoTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        ExtraModuleNames.Add("CarDemo");
    }
}
