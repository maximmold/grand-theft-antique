using UnrealBuildTool;
using System.Collections.Generic;

public class GrandTheftAntiqueEditorTarget : TargetRules
{
	public GrandTheftAntiqueEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GrandTheftAntique");
	}
}
