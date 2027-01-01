using UnrealBuildTool;

public class KORONATarget : TargetRules
{
	public KORONATarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "KoronaSim", "KORONA" });
	}
}
