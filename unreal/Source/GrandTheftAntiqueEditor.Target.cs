using UnrealBuildTool;
using System.Collections.Generic;

public class GrandTheftAntiqueEditorTarget : TargetRules
{
	public GrandTheftAntiqueEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.Add("GrandTheftAntique");
	}
}
