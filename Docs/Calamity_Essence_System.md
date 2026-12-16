# Calamity essence system

Stones, reclaimed summons, the forearm mark, and the checkpoint traveler. The design comes from Section 0 of `Concept/Calamity_Rebirth_Working_Lore.md`. The code is in `Source/Unreal/{Public,Private}/Calamity/`.

## Pieces

| Class | Goes on | Does |
|---|---|---|
| `UCalamityProgressSubsystem` | GameInstance (automatic) | Stores stones absorbed, summons unlocked and traveler lines heard. Survives death and level reloads, and autosaves to the `CalamityProgress` slot. |
| `UCalamityEssenceComponent` | Player (BP_MainCharacter) | `AbsorbStone`, `UnlockSummon`, and the mark. Events: `OnStoneAbsorbed`, `OnSummonUnlocked`, `OnMarkChanged`. |
| `ACalamityStone` | Placed in levels | Fuses on overlap, or through `FuseWith` if `bFuseOnOverlap` is off. Removes itself once absorbed. Blueprint event: `OnFused`. |
| `UEssenceDropComponent` | Enemies that become summons | When the owner dies, unlocks `SummonId` and spawns `MistEffect`. |
| `UTravelerDialogueComponent` | BP_Checkpoint | `Speak()` returns the next traveler line. Event: `OnTravelerSpeaks`. Rows can wait for a story flag (`RequiredFlag`). |

Story flags, NPC conversations, story triggers and encounters are described in `Docs/Act1_Opening.md`.

## Editor setup (after restarting the editor so it loads the new classes)

1. **Player:** add `CalamityEssenceComponent` to the player Blueprint.
2. **The mark:** in the player's material, add two scalar parameters: `CalamityMarkSpread` (0 to 1, how far the cracks reach up the arm) and `CalamityMarkPulse` (0 to 1, glow strength, follows the special gauge). The component finds any material slot that has `CalamityMarkSpread` and drives both parameters. Slots without it are untouched. Tune per-stone spread in `MarkSpreadByStoneCount`.
3. **Stones:** make a `BP_CalamityStone` child of `CalamityStone`, then set a mesh and `FuseEffect`. Give each placed stone a unique `StoneId`: `Stone_Lastlight`, `Stone_ShatteredExpanse`, `Stone_ForgottenTemple`.
4. **First summon:** add `EssenceDropComponent` to the opening beast with `SummonId = Grux`. If it dies before Asha touches the stone, its essence waits and enters her when the stone fuses (lore Sequence 5).
5. **Gate the summon:** when the opening is in place, tick `bRequireEssenceUnlock` on the player's `SummonComponent`. It stays off until then, so current test levels still allow summoning.
6. **Multi-phase bosses:** untick `bReleaseOnZeroHealth` and call `ReleaseEssence` at the real death. Otherwise the essence releases at the end of phase one.
7. **Traveler:** drag `Concept/Dialogue/DT_TravelerDialogue.csv` into the Content Browser and import it with row type `TravelerDialogueRow`. Add `TravelerDialogueComponent` to BP_Checkpoint, set `DialogueTable`, call `Speak` when the player rests, and show `Text` in a widget.
8. **New game:** call `ResetProgress` on the subsystem from the main menu's New Game.

## Placeholders (replace when there is budget for art)

Everything temporary has `Placeholder` in its name, so searching the Content Browser or the Outliner for `Placeholder` lists all of it. The assets are in `Content/Placeholders/Calamity/`.

| Placeholder | Stands in for | What to do with it |
|---|---|---|
| `BP_CalamityStone_Placeholder` + `M_CalamityStone_Placeholder` | The stone model (a glowing cone) | Make a real stone Blueprint from `CalamityStone`, then swap the placed actors. |
| `NS_StoneFuse_Placeholder` | Fuse effect (copy of the engine RadialBurst) | Replace with the real fuse VFX. |
| `NS_EssenceMist_Placeholder` | Creature mist (copy of the engine DirectionalBurst) | Replace with the real mist VFX. |
| `M_CalamityMark_Placeholder` + `CalamityMark_Placeholder` component on BP_MainCharacter | The ember mark: a glowing band on the left forearm, revealed from the wrist up with each stone and pulsing with the special gauge | Put `CalamityMarkSpread` / `CalamityMarkPulse` in the real arm material. Then delete the component and the attach node marked PLACEHOLDER in BP_MainCharacter's construction script. |
| `BP_OpeningBeast_Placeholder` | The opening beast (a BP_BasicSkeleton child with `EssenceDropComponent`, SummonId Grux) | Move the `EssenceDropComponent` onto the real opening creature. |
| `BP_TravelerNPC_Placeholder` + `WBP_TravelerDialogue_Placeholder` | The traveler (a cylinder) and his dialogue box. He speaks when you walk up; the real one should speak when you rest. | Put `TravelerDialogueComponent` on the real traveler or on BP_Checkpoint. |
| `DT_TravelerDialogue_Placeholder` | Draft script imported from `Concept/Dialogue/DT_TravelerDialogue.csv` | Re-import once the lines are final. |
| `BP_CalamityDebugHUD_Placeholder` + `WBP_CalamityDebug_Placeholder` | Debug readout (top left): stones, Grux state, mark spread and pulse bars | Delete once the real HUD shows the mark. |

ArenaSandbox has one of each in the Outliner folder `Placeholders`: `Stone_Lastlight_Placeholder`, `Traveler_Placeholder` (next to the checkpoint), `OpeningBeast_Placeholder` and `CalamityDebugHUD_Placeholder`.

## Testing without assets (console, non-Shipping builds)

- `Calamity.GiveStone [Id]` absorbs a stone.
- `Calamity.UnlockSummon Grux` unlocks a summon.
- `Calamity.Dump` logs stones, summons and the mark values.
- `Calamity.ResetProgress` clears everything (reload the level to respawn stones). It deletes the save file only when saving is on (`Calamity.SaveInPIE 1` in the editor).
- `Calamity.SaveInPIE 1` turns on saving to disk in the editor. It's off by default, so each PIE run starts fresh.
