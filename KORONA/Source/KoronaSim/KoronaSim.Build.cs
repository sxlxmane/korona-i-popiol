using UnrealBuildTool;

// Zasady gry. Celowo tylko Core: bez aktorów, zasobów i obrazu.
public class KoronaSim : ModuleRules
{
	public KoronaSim(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.Add("Core");
	}
}
