using UnrealBuildTool;

public class KORONAEditorTarget : TargetRules
{
	public KORONAEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "KoronaSim", "KORONA" });
	}
}
