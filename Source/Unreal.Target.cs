// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;
using System.Collections.Generic;

public class UnrealTarget : TargetRules
{
	public UnrealTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		bOverrideBuildEnvironment = true;

        ExtraModuleNames.AddRange( new string[] { "Unreal" } );
	}
}
