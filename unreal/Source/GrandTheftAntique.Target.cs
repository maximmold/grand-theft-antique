using UnrealBuildTool;
using System.Collections.Generic;

public class GrandTheftAntiqueTarget : TargetRules
{
	public GrandTheftAntiqueTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GrandTheftAntique");
	}
}
