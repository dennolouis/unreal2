# Act 1: The opening (Lastlight and the Outskirts)

Act 1 covers lore Sequences 0 to 6 (`Concept/Calamity_Rebirth_Working_Lore.md`, Section 7): the prologue on the night Asha and Corin's parents died, ordinary life in Lastlight, the signs, the attack, the traveler and the beast, the awakening, and the traveler's offer. It ends when Asha agrees to walk east with him.

The prologue (Sequence 0) is its own small level. Sequences 1 to 6 share the Lastlight level. **The prologue and the spar are planned but not built yet:** their rows below are marked *(planned)*, and their flags are not yet in the CSV or the `Act1Content` test.

The act is driven by **story flags**: named milestones such as `Act1.CorinLeft`, stored in `UCalamityProgressSubsystem` and saved with the rest of Calamity progress. Conversations, triggers and fights set flags. Characters, props and other fights appear, disappear or start when the flags they wait for are set. One level can therefore hold the whole act.

## Building blocks

All of these are in `Source/Unreal/{Public,Private}/Calamity/`.

| Class | What it is | Use it for |
|---|---|---|
| `FStoryCondition` | Required flags, blocking flags, and a stone range | Every story check below uses one |
| `UNPCDialogueComponent` | Conversations from a DataTable of `NPCConversationRow` | Corin, Maren, and the traveler's Act 1 scenes |
| `UStoryPresenceComponent` | Shows its actor only while a condition is met. Otherwise the actor is hidden with no collision, and a pawn's movement and AI are paused | Corin until he leaves, the traveler after the attack, the stone after the beast dies, the road east after the offer |
| `AStoryTrigger` | A box that sets flags when Asha walks in (while its condition is met) | Going home at dusk, reaching the outskirts |
| `UStoryEventComponent` | Fires a Blueprint event when chosen flags are set (and once at load if they already are) | Dusk lighting and attack music on `Act1.AttackBegan`, fires going out on `Act1.AttackRepelled` |
| `AEncounterDirector` | Spawns waves of enemies, waits until each wave is dead, then sets a flag | The ridge hunt, the attack on Lastlight, the opening beast |
| `AStoryNPC` | A standing NPC: body mesh, name tag, `Dialogue` (NPCDialogueComponent) and `Presence` (StoryPresenceComponent) | Simple NPCs. Characters that walk can take the same two components instead |
| `UTalkComponent` | The player's side of conversations: talks to the nearest NPC, steps lines, ends the conversation when she walks away | On BP_MainCharacter, with one input bound to `Interact` |
| `UTravelerDialogueComponent` | The checkpoint traveler (unchanged) | Rows can now also wait for a story flag (`RequiredFlag`) |

### Conversations

The draft script is `Concept/Dialogue/DT_Act1Conversations.csv`. Import it as a DataTable with row type `NPCConversationRow`. One row is one conversation:

- **NPC**: who says it (`Corin`, `Villager`, `Traveler`). Set the same `NPCId` on that NPC's `UNPCDialogueComponent`, and point every NPC at the same table.
- **Lines**: the whole exchange, one line per spoken line, written as `Speaker: text`. A line with no `Speaker:` is said by the component's `SpeakerName`.
- **RequiredFlags / BlockedByFlags / MinStones / MaxStones**: when it can play. Arrays are written `(Act1.HuntDone,Act1.MetCorin)`.
- **SetsFlag**: set when the conversation ends (or is skipped).
- **bPlayOnce**: story beats play once, in table order. Repeatable rows are idle chatter, used only when no story beat is ready.

Blueprint flow: add `UTalkComponent` to the player and bind one input to `Interact`. The first press talks to the nearest NPC within `TalkRadius` that has something to say, and each later press shows the next line. Walking away (past `TalkRadius` x `WalkAwayFactor`) ends the conversation without counting it, so it replays next time and its flag is not set. One dialogue widget listens to the talk component's `OnTalkLine` (speaker and text) and `OnTalkEnded`. `GetTalkTarget` can drive a "Talk" prompt, and the NPC's `HasStoryConversationWaiting` can drive a "!" marker over it.

Without the talk component, call `StartConversation`, `AdvanceConversation` and `AbandonConversation` on the NPC directly and listen to its `OnLine`.

## The act, beat by beat

"Level" flags are set by actors placed in the level. "Talk" flags are set by finishing a conversation.

| Seq | What happens | Place in the level | Flags set |
|---|---|---|---|
| 0 *(planned)* | Prologue, years ago: Lastlight burns. Child Asha flees and hides (the movement tutorial, no combat). Her parents die half-seen. A creature finds her, hesitates and backs off. Teenage Corin carries her out, and the title drops. | Separate level `L_Prologue`, copied from the Lastlight layout and burned and aged. Child Asha is her own simple pawn: movement only, no combat, lock-on or summon components. Creatures follow scripted paths. Close calls are triggered by her position, and hiding is a short scene. No fail state and no stealth system. Target length 3 to 5 minutes. On completion, set the flag and load the Lastlight level. | Level: `Act1.PrologueDone` |
| 1 *(planned)* | Dawn in rebuilt Lastlight. Corin wakes Asha for the morning spar: the combat tutorial, and how she learned to fight. She lands one clean hit, then he puts her down ("Not yet."). | A spar opponent for Corin (to design). Gate the Corin conversation below on the spar's flag. | Level: `Act1.SparDone` |
| 1 | Morning in Lastlight. Corin sends Asha to check the snares on the east ridge. | Corin NPC (`NPCId` Corin, StoryPresence BlockedBy `Act1.CorinLeft`). Maren (`NPCId` Villager). | Talk: `Act1.MetCorin` |
| 1 | The ridge hunt: a small fight that shows Asha can handle herself. | EncounterDirector, StartCondition requires `Act1.MetCorin`, one small wave. | Level: `Act1.HuntDone` |
| 2 | Signs: Maren saw tracks by the well (optional). Corin, at the tree line, gives Asha something without explaining. | Nothing new: the conversations unlock themselves. | Talk: `Act1.HeardTracks` (optional), `Act1.CorinGaveGift` |
| 2 to 3 | Asha goes home. Corin leaves off-screen. Night falls and the attack begins. | StoryTrigger at Asha's door: Condition requires `Act1.CorinGaveGift`; SetsFlags `Act1.CorinLeft`, `Act1.AttackBegan`. Put a `UStoryEventComponent` on the sky or lighting actor, listening for `Act1.AttackBegan`, to turn to dusk. | Level: `Act1.CorinLeft`, `Act1.AttackBegan` |
| 3 | The attack: waves of creatures at the gate. This is a second fire that echoes the prologue: Asha holds the gate alone. When she first sees the flames, a one-second flicker of Calamity's ancient fire cuts in. | EncounterDirector, StartCondition requires `Act1.AttackBegan`, CompletesFlag `Act1.AttackRepelled`. Barricades and fires get StoryPresence. | Level: `Act1.AttackRepelled` |
| 3 | After the attack: nobody has seen Corin. Maren heard something dragged toward the outskirts. | Nothing new. | Talk: `Act1.CorinMissing` |
| 4 | At the outskirts, the traveler is cornered by the beast. | StoryTrigger (requires `Act1.CorinMissing`, sets `Act1.TravelerFound`). Traveler NPC (`NPCId` Traveler, StoryPresence requires `Act1.TravelerFound`). EncounterDirector with the opening beast (requires `Act1.TravelerFound`, CompletesFlag `Act1.BeastSlain`). | Level: `Act1.TravelerFound`, `Act1.BeastSlain` |
| 4 | The traveler thanks her and asks for "his" stone. | The stone (`Stone_Lastlight`) with StoryPresence requiring `Act1.BeastSlain`. | Talk: `Act1.TravelerThanked` |
| 5 | Asha picks up the stone and it fuses: "Wait, don't--". The beast's mist enters her (Grux). | Set the stone's `ConversationOnFuse` to the traveler: `Traveler_Awakening` (waits for 1 stone) starts the moment it fuses. The beast keeps its `EssenceDropComponent` (SummonId Grux). | Talk: `Act1.Awakened` |
| 6 | The traveler's version of history, and the offer. | Nothing new. | Talk: `Act1.OfferAccepted` |
| End | The road east opens, across a gap only the Grux leap clears. This teaches the summon's second role. | The exit (or a blocker) with StoryPresence on `Act1.OfferAccepted`. A gap a normal jump can't cross. The first checkpoint's traveler line (`Rest_First`) picks up from here. | |

`Calamity.Dialogue.Act1Content` (an automation test) imports the CSV and plays this table in order: every story conversation must be reachable, and the act must end with `Act1.OfferAccepted`. If you add a flag that a level actor sets, add it to `Act1LevelFlags` in `Source/Unreal/Private/Tests/NPCDialogueTests.cpp`.

### The Grux leap (traversal)

Lore Section 0 locks a traversal use for the first summon ("leap boost or ledge pull"), so the opening teaches both roles of the summon system. This is the leap boost: `USummonComponent::TrySummonGruxLeap` throws Asha up (`GruxLeapUpSpeed`, 1100) and forward (`GruxLeapForwardSpeed`, 350). It works on the ground or in the air, once until she lands (`MaxGruxLeapsBeforeLanding`), and costs 15 special gauge. It follows the same unlock rule as the charge (`bRequireEssenceUnlock`).

To hook it up in BP_MainCharacter, bind an input (for example summon + jump) to `TrySummonGruxLeap`, and play the animation and sound from `OnGruxLeap`. `GruxLeapVFX` is the burst at her feet.

### GDC booth slice

The booth build does not follow story order. It starts at the Sequence 3 attack ("Lastlight, tonight") and runs through the outskirts beast, the stone fusing, the Grux mist and the first Grux leap across the gap: 8 to 10 minutes. It skips the prologue and the morning. `Calamity.Act1.JumpTo 3` already sets up its starting state for testing.

### Still open (lore Section 12)

- What Corin gives Asha. `Corin_Gift` deliberately never names it.
- What drew the creatures on the prologue night. Lean: Asha's dormant essence; ordinary monsters are acceptable. The prologue must work either way.
- How the spar is built: a Corin opponent that can't be beaten, or a scripted fight that ends after her first hit.
- Maren is a placeholder name.
- The hunt's enemy, the attack's waves, and the beast's look are placeholders until there is art.

## Placeholders (replace when there is budget for art)

Everything temporary has `Placeholder` in its name. The assets are in `Content/Placeholders/Act1/`.

| Placeholder | Stands in for | What to do with it |
|---|---|---|
| `DT_Act1Conversations_Placeholder` | The Act 1 script, imported from `Concept/Dialogue/DT_Act1Conversations.csv` | Re-import once the lines are final |
| `BP_Corin_Placeholder` | Corin: an `AStoryNPC` cylinder, hidden once `Act1.CorinLeft` is set | Give the real Corin the same `NPCId` (Corin), table and presence |
| `BP_Maren_Placeholder` | Maren, the villager (`NPCId` Villager) | Same for the real villager |
| `BP_TravelerAct1_Placeholder` | The traveler during the Act 1 scenes, present from `Act1.TravelerFound` | Merge with the real traveler (`NPCId` Traveler) |
| `UTalkComponent::bShowLinesOnScreen` and `Calamity.Talk` | The dialogue widget and the Talk input | Build a dialogue widget on `OnTalkLine` / `OnTalkEnded` and bind an input to `Interact` |

ArenaSandbox has a rough Act 1 run in the Outliner folder `Placeholders/Act1`, along the PlayerStart's facing:
- `Corin_Placeholder` (400) and `Maren_Placeholder` (700).
- `AshasDoor_Trigger_Placeholder` (1000), which needs `Act1.CorinGaveGift`.
- `LastlightAttack_Encounter_Placeholder` (1400): two waves of BP_BasicSkeleton on `Act1.AttackBegan`, ending with `Act1.AttackRepelled`.
- `TravelerAct1_Placeholder` next to `Stone_Lastlight_Placeholder`. The stone's `ConversationOnFuse` points at him.

To try it in PIE: walk up to Corin and run `Calamity.Talk` repeatedly. Run `Calamity.Act1.JumpTo 3` to start the attack, or `Calamity.Act1.JumpTo 5` and then walk into the stone for the awakening scene.

## Testing (console, non-Shipping builds)

- `Calamity.Act1.JumpTo <1-6>` sets the flags as they are at the start of that sequence. 6 also gives the first stone and the Grux. It only adds progress, so run `Calamity.ResetProgress` first to go back.
- `Calamity.SetFlag <Flag> [Flag...]` and `Calamity.ClearFlag <Flag>` change single flags.
- `Calamity.Talk` talks to the nearest NPC, or shows the next line, with the lines printed on screen. It stands in for a Talk input.
- `Calamity.Dump` lists the story flags along with stones and summons.
- Automation tests: `Calamity.Story.*`, `Calamity.Dialogue.NPC` and `Calamity.Dialogue.Act1Content`. See `Docs/Testing.md`.
