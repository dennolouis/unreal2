# Automated tests

The game code has Unreal Automation tests (Automation Specs) in `Source/Unreal/Private/Tests/`.
They are compiled into Development and Debug builds only (`WITH_DEV_AUTOMATION_TESTS`), never into Shipping,
and run in the editor only.

All tests start with `Calamity.`, so that prefix runs the whole suite.

| Test group | File | Covers |
|---|---|---|
| `Calamity.Progress` | CalamityProgressTests.cpp | Stones, summons and heard dialogue in `UCalamityProgressSubsystem`; reset |
| `Calamity.Essence` | CalamityEssenceTests.cpp | Absorbing stones, mark spread and pulse, essence that waits for the first stone, progress surviving a respawn |
| `Calamity.Stone` | CalamityStoneTests.cpp | `ACalamityStone` fusing, id fallback, removing itself once absorbed |
| `Calamity.EssenceDrop` | CalamityStoneTests.cpp | `UEssenceDropComponent` release rules (needs a stone, once only, on zero health) |
| `Calamity.Dialogue.Traveler` | TravelerDialogueTests.cpp | Story beat order, stone ranges, `RequiredSeenRow`, idle chatter |
| `Calamity.Dialogue.Content` | TravelerDialogueTests.cpp | The real traveler table: row struct, valid ranges, `RequiredSeenRow` names, every story beat reachable |
| `Calamity.Combat.Stats` | StatsComponentTests.cpp | Health, stamina and special gauge clamping; percentages |
| `Calamity.Combat.Block` | BlockComponentTests.cpp | Blocking, timed parry window, mashing, hits from behind, stamina |
| `Calamity.AI.LineOfSight` | AILineOfSightTests.cpp | `CalamityAI::HasLineOfSight` with and without a wall |

## Running them

**In the editor:** Tools > Session Frontend > Automation, filter on `Calamity`, tick the tests and press Start Tests.

**From the command line** (close the editor first, then build the editor target):

```powershell
& "C:\Program Files\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" UnrealEditor Win64 Development "-Project=D:\UE-Projects\Calamity-Rebirth\Unreal.uproject" -WaitMutex
```

```powershell
& "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\UE-Projects\Calamity-Rebirth\Unreal.uproject" -ExecCmds="Automation RunTests Calamity;Quit" -unattended -nullrhi -nop4 -nosplash -log -ReportExportPath="D:\UE-Projects\Calamity-Rebirth\Saved\TestReport"
```

Do not load new test code with Live Coding and run it in the open editor: Live Coding can't swap in changed
UCLASSes (such as `UCalamityProgressSubsystem`), and setting up the test world then crashes the editor.
Close the editor and build normally first.

The log ends with a line per test (`Test Completed. Result={Success}` or `{Fail}`), and the report folder has an `index.json` with the details.

## Writing a test

- Add a `.cpp` file in `Source/Unreal/Private/Tests/`, wrap it in `#if WITH_DEV_AUTOMATION_TESTS`, and use
  `BEGIN_DEFINE_SPEC(FMySpec, "Calamity.Area.Thing", CalamityTestFlags)`.
- `FCalamityTestWorld` (`Tests/CalamityTestWorld.h`) makes a throwaway game world with its own GameInstance, already in play.
  Use `SpawnMarker`, `Spawn<T>`, `AddComponent<T>` (runs the component's BeginPlay) and `SpawnPlayerPawn` (found by `GetPlayerPawn(0)`).
  Create it in `BeforeEach` and reset it in `AfterEach`.
- While it exists, Calamity saving is off: tests never read or write the player's save slot.
- Code that logs a warning or error on purpose needs `AddExpectedMessage(...)` / `AddExpectedError(...)` in the test,
  or the test fails on the unexpected log line.
