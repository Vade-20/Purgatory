using UnrealBuildTool;

public class PurgatoryEditorTarget : TargetRules
{
	public PurgatoryEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Purgatory");
	}
}
