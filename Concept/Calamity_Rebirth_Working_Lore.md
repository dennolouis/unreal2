# Calamity: Rebirth
## Story and Worldbuilding — Working Lore Document

**Project:** Calamity: Rebirth  
**Studio:** Declare Interactive  
**Status:** Early narrative concept. Section 0 lists locked decisions; everything else is provisional unless it says otherwise.

---

## 0. Locked decisions (2026-12-16)

These were settled in a design review and override anything that conflicts with them further down.

### Names (placeholders, but use them)
- **Protagonist:** Asha. Reads as "ash"; means "hope" in Sanskrit.
- **Older brother:** Corin.
- **Home settlement:** Lastlight.

### Backstory
- Asha and Corin's parents were killed by creatures when Asha was small. That is why Corin became Lastlight's protector, and why his protectiveness of Asha runs deep.
- Corin's resistance to corruption comes from Asha. Growing up beside a dormant god, he was slowly hardened by her latent essence. His fitness as a vessel exists *because of* their bond, and he has always half-sensed that something about her is different.
- In the present day, Aureon is still faintly worshipped as the god who "saved the world from Calamity." His black-and-gold obelisks are treated as holy wards. The traveler's lie leans on this common belief.

### The stones
- The stones are **sealed against gods**: that is how the original sealing worked. Aureon can carry a stone but cannot absorb it.
- In Sequence 4, Aureon was carrying a stone to Corin, his intended vessel. The beast was drawn to the stone's essence, not to Aureon. His "Wait, don't—" is real panic: the wrong person just took his vessel's power.
- There are **three stones**:
  1. **Lastlight and the Outskirts** (opening).
  2. **The Shattered Expanse**, guarded by a corrupted non-god boss.
  3. **The Forgotten Temple**, which is the time god's temple. The Temple and the "Domain of Time" are now one region.
- **Aureon's Domain** holds no stone. It is the finale.

### Aureon
- **Endgame:** once Asha has gathered all three stones, Aureon intends to pull the essence out of her, pour it into Corin, and control Corin as a puppet.
- **Knowledge of Asha:** he suspects her when she absorbs the first stone and becomes certain partway through the journey, at a moment the player can later identify. His questions to her grow sharper from then on.
- **Presence in play:** the traveler waits at checkpoints (`BP_Checkpoint`) rather than travelling beside Asha. Checkpoints carry his lore, his daughter stories, and his slips.
- **The daughter lie gives itself away through three slips:**
  1. He gives the daughter's age differently at two checkpoints.
  2. He describes her in the language of order and obedience ("she always kept her place").
  3. After the identity reveal he cannot remember the name he gave her. This lands right before he drops the disguise.
- **Draft checkpoint script:** `Concept/Dialogue/DT_TravelerDialogue.csv`. It uses the placeholder daughter name **Lysa** (unconfirmed) and imports as a DataTable for `UTravelerDialogueComponent`.

### Corin
- Asha never sees him leave. Sequence 2 shows only clues: he is distracted, he watches the tree line, he gives her something without explaining.
- Aureon's directed creatures catch him soon after he leaves, and he is held in Aureon's Domain.
- He breaks free once, because Aureon's control is incomplete, and leaves a trace mid-game (a letter or a mark). That is how the player learns he left on purpose.

### The time god
- During the original conflict it helped seal Calamity, because it believed Aureon. It has guarded the sealed memories ever since.
- It fights Asha to protect that history. Defeating it releases the memory of the betrayal.

### The reveals (stacked, end of Act 2)
1. **Identity:** after the time god falls, the betrayal memory plays from Calamity's point of view. Asha sees Aureon's true form and realizes the eyes she is looking through are her own.
2. **Aureon:** Asha returns to the checkpoint with stone 3. The traveler sees that the memory has broken through, drops the disguise, and takes her to his Domain. Act 3 begins.

### Asha's power
- **Memory:** she recovers Calamity's past in fragments that grow with each stone. They come as flashes during summons and near ancient sites, never as full recall. She chooses who to be as Asha, not as Calamity remembering who she was.
- **The mark:** the glowing ember cracks on her forearm spread with each stone (story progress) and pulse with the special gauge (combat state). Creatures react more strongly as the mark grows.
- **First summon:** the beast she kills to save the traveler in Sequence 4. It has a traversal use (leap boost or ledge pull), so the opening teaches both roles of the summon system.

### Structure and scope
- 3 stones, 4 regions, 2 god bosses (the time god, then Aureon). The other gods in Section 9 are lore only, or a stretch goal.
- **One authored ending.** The final choice is Asha's in the story, not a player menu.

### The opening (locked 2026-12-17)
- The game opens on a **prologue**, Sequence 0 in Section 7: the night Asha and Corin's parents were killed, years before the story. Lastlight burns. The player controls child Asha, who flees and hides but never fights. Teenage Corin rescues her. This shows that creatures are part of this world and why Corin became the protector, before Asha fights anyone.
- The present day then opens with Corin sparring with Asha. The spar is the combat tutorial and the in-world explanation of how she can fight: he taught her. No fight happens before it.
- The attack in Sequence 3 is deliberately a second fire. Asha relives that night, now old enough to fight back.
- What drew the creatures on the prologue night is left unsaid. The lean is child Asha's dormant essence, but ordinary monsters are also acceptable (Section 12). Nothing in the prologue may depend on the answer.

### Concept art
- The images in `Concept/` are mood references (tone, palette, how the ruins are built), not the style target. No AI-generated art ships in the game.

---

## 1. High-level premise

*Calamity: Rebirth* is a dark fantasy action-platformer with Soulslike boss encounters.

Long ago, the world was shaped by several gods. Two of the most influential were **Calamity**, a goddess associated with destruction, change, and rebirth, and **Aureon**, a god associated with control and order.

Aureon believed that the world should follow a fixed, predictable order. He eventually betrayed Calamity because he could not accept a force that represented change beyond his control. He manipulated the other gods into helping seal her away. Calamity's essence was scattered throughout the world.

In the present, Aureon is beginning to recover his own power. He seeks a suitable vessel through which he can control Calamity's power.

The protagonist is an ordinary young woman from a poor settlement. She has learned to fight because monsters and other dangerous creatures threaten her home. Her older brother is the settlement's primary protector. When creatures attack and her brother disappears, she meets a mysterious traveler who offers to help her find him.

The traveler is secretly Aureon. The protagonist does not know that she is the rebirth of Calamity, or that the journey he proposes will help restore the very power he intends to control.

## 2. The central themes

- **Control versus change:** Is a perfectly ordered world worth the loss of freedom and possibility?
- **Destruction and renewal:** Destruction can be terrible, but it can also make room for something new.
- **Identity:** Is the protagonist defined by the person she has been, the god she once was, or the choices she makes now?
- **Trust and manipulation:** The protagonist relies on someone who is deliberately giving her a false account of history.
- **Family and protection:** The journey begins with a personal desire to find her brother, not a desire to save the world.

The story should avoid presenting the conflict as a simple battle between good and evil. Aureon can sincerely believe that control prevents suffering, even though his solution denies others their agency.

## 3. The protagonist

### Before the story

The protagonist is an ordinary young woman from a poor, relatively isolated settlement. The surrounding wilderness is dangerous, and monsters sometimes threaten the people who live there.

She has learned to fight out of necessity rather than through formal military training. Her skills come from experience, practice, hunting, and helping defend the settlement.

She is capable, resourceful, and familiar with danger, but she is not initially a legendary warrior. Her ordinary combat skills should remain distinct from the supernatural abilities she discovers later.

### Her brother

Her older brother is the settlement's main protector. He is more experienced and capable than she is, and he has likely taken on a protective role in her life.

Their relationship provides the emotional foundation of the opening. She may admire him, resent his overprotectiveness at times, or want to prove that she can stand on her own.

### Her supernatural connection

The protagonist is the rebirth of Calamity. She does not know this at the beginning of the game.

Her connection explains why she can absorb Calamity's essence and why the remnants of creatures she defeats can enter her as mist. She can eventually manifest defeated creatures as temporary summons.

A possible interpretation is that she is not simply collecting new powers: she is unknowingly reclaiming pieces of herself. This connection should be foreshadowed through creature reactions, environmental responses, memories, and unusual events.

## 4. The older brother

The brother is the village's primary protector and a capable fighter in his own right.

### Why Aureon wants him

Aureon believes the brother could serve as a suitable vessel for Calamity's power. The exact reason for this compatibility is not yet established.

One possibility is that the brother has an unusual natural resistance to corruption. This makes him valuable to Aureon, who wants a body capable of containing a power he cannot yet control.

The brother's compatibility should remain distinct from the protagonist's true identity: he may be able to contain Calamity's essence, while she is Calamity reborn.

### Why he disappears

A possible version of events is that the brother notices that the creatures appearing around the settlement are not behaving like ordinary monsters. He realizes they are searching for him.

To protect the settlement and his sister, he deliberately leaves and draws the creatures away. He does not tell his sister because he expects she would try to follow him.

The protagonist initially interprets his disappearance as a consequence of the attack. The truth—that he left to protect her—is discovered later.

**Locked (see Section 0):** he left on purpose, was caught by Aureon's creatures soon after, and is held in Aureon's Domain.

## 5. Aureon — God of Control and Order

Aureon was once one of the most influential gods. He believed that suffering came from unpredictability, conflict, and uncontrolled change.

At first, his influence may have brought stability. Over time, however, his desire for order became an obsession with control. He no longer wanted to guide the world; he wanted to dictate how it functioned.

He eventually betrayed Calamity. He manipulated the other gods into believing that Calamity had to be stopped, and helped bring about her sealing. His deeper ambition was to remove a force he could not control and eventually claim its power.

### His present condition

Aureon has begun recovering his power, but he is not yet restored to his former strength.

He can influence, attract, or direct some corrupted creatures, but he cannot reliably command them. Their instincts and the influence of Calamity's essence can overwhelm his weakened control.

This explains why a creature he has directed toward the brother can break free and attack Aureon himself. The failure is thematically appropriate: the god of control cannot fully control the creatures he is using.

### His disguise and lie

Aureon appears to the protagonist as an elderly traveler. He claims that he came to the settlement searching for his daughter.

There is no daughter. The story is a calculated lie that gives him a sympathetic, understandable reason to be in the area. He may use fabricated stories about his daughter to create an emotional connection with the protagonist, who is herself worried about her brother.

### His plan

Aureon originally seeks the brother as a vessel. After the protagonist absorbs a stone containing Calamity's essence, he recognizes that she is unusually important.

He decides to guide her toward the remaining stones. He tells her that collecting them will help her find her brother and stop the returning threat.

The truth is that gathering the stones restores Calamity's essence. Aureon intends to use the restored power for his own purposes.

**Locked endgame (see Section 0):** once all three stones are gathered, he pulls the essence out of her and pours it into the brother, then controls the brother as a puppet.

## 6. Calamity — Goddess of Destruction and Rebirth

Calamity represents endings, transformation, and the possibility of renewal. Her power is destructive, but destruction is not necessarily equivalent to evil.

Her existence is tied to a natural cycle: old things end, new things emerge, and the world changes.

Aureon cannot accept a world in which change is inevitable and beyond his authority. He betrays her and helps arrange her sealing.

The historical account the protagonist receives should describe Calamity as a terrible destructive deity whose essence threatens the world. This account is incomplete and shaped by Aureon's interests.

The fuller truth should be more complicated. Calamity may have caused genuine destruction, but the player should eventually learn that the history of the conflict was manipulated.

The protagonist's ultimate question is not simply whether she is good or evil. It is what she chooses to do with the power and identity she has inherited.

## 7. The opening sequence

The opening should first establish the protagonist's ordinary life and her relationship with her brother. The player should understand what she stands to lose before the supernatural plot takes over.

It begins with destruction anyway, in the past: the prologue shows the night the siblings lost their parents. The game never shows Asha fighting before it has explained how she can.

### Sequence 0: Prologue, the night their parents died

- Years before the story, creatures attack Lastlight at night and the village burns.
- The player controls **child Asha**. She flees, climbs and hides, but never fights. This is the movement tutorial.
- Her mother hides her and tells her to stay quiet. The parents' deaths are half-seen through a child's eyes (shadows, a scream, an aftermath the camera does not linger on), never shown graphically.
- A creature finds Asha in her hiding place, sniffs, hesitates and backs away. Nothing explains it. (Creatures react to her: Section 11.)
- Teenage **Corin** fights his way to her and carries her out (cutscene). The title drops over the burning village.
- Cut to years later: the rebuilt Lastlight at dawn.
- What drew the creatures stays unsaid (Section 12).

### Sequence 1: Life in the settlement

- Corin wakes Asha for their morning spar. The spar is the combat tutorial and the in-world explanation: he taught her to fight, reluctantly, because he could not always be there. She lands one clean hit, then he puts her down ("Not yet."). This plants her need to prove she can stand on her own.
- Introduce the poor, isolated settlement and the dangers surrounding it. Present-day Lastlight is rebuilt over the ruins the player saw burn.
- Show the brother as the community's primary protector.
- Her first real fight follows the spar: a small hunt.
- Give the siblings time to interact so their relationship feels real.

### Sequence 2: Signs of danger

- Strange creatures begin appearing more frequently.
- The player sees only clues: the brother is distracted, watches the tree line, and gives his sister something without explaining.
- (Off-screen, revealed later: he has realized the creatures are following him and leaves to draw them away from the settlement.)
- He does not explain his decision to his sister.

### Sequence 3: The attack

- The settlement is attacked by monsters: a second fire, echoing the prologue.
- The protagonist fights to protect the people and searches for her brother. She holds the gate alone, the payoff of the spar.
- When she first sees the flames, a one-second flicker of an ancient, god-scale fire (Calamity's memory) cuts in. Nothing explains it.
- By the end of the attack, her brother is missing.
- The protagonist has no clear explanation for what happened to him.

### Sequence 4: The traveler

- During or after the attack, the protagonist encounters a strange traveler who is about to be killed by a powerful beast.
- She intervenes and defeats the creature.
- She notices an unusual stone on the ground.
- The traveler recognizes it and says that it belongs to him.

### Sequence 5: The awakening

The protagonist picks up the stone to return it.

The traveler realizes what is about to happen and tries to stop her:

> "Wait, don't—"

The stone reacts and fuses with the protagonist. The remains of the defeated beast dissolve into mist and are drawn into her.

She is frightened and confused. The traveler calms her and gives her an explanation—one that is carefully shaped to serve his purposes.

### Sequence 6: The offer

The traveler tells her a version of the history of Calamity and explains that the stones contain fragments of the deity's power.

He claims that the creatures involved in the attack are connected to the returning essence. He suggests that finding the remaining stones may help her track the threat and find her brother.

He offers to guide her. She accepts because she needs answers and has little reason to believe she can find her brother alone.

The journey begins with her personal goal: finding her brother.

## 8. The stones, essence, and summons

These three concepts should be related but not interchangeable.

### Stones

Physical manifestations or containers of concentrated fragments of Calamity's scattered essence. They are rare and important to the central plot.

The protagonist's first contact with one causes it to fuse with her.

### Essence

Calamity's power has spread throughout the world. It can corrupt creatures and affect environments. Aureon can influence some of these creatures, but his control is incomplete.

### Summons

When the protagonist defeats certain creatures, their remaining essence dissolves into mist and enters her. She can later manifest those creatures as temporary summons.

A possible underlying truth is that her ability works because she is Calamity reborn. The creatures are not merely being collected; she is reclaiming or absorbing remnants of the world connected to her original power.

Summons can also have traversal uses. Some creatures may help her cross gaps, reach elevated areas, break obstacles, or interact with ancient mechanisms.

## 9. The other gods and potential boss encounters

The existence of other gods creates opportunities for major boss encounters, distinct regions, and competing versions of history.

A god should not be a boss merely because the protagonist reaches its temple. Each encounter should have a reason rooted in that god's beliefs, interests, or relationship to the original sealing.

The following are proposals, not established canon.

### Aureon — Control and Order

**Role:** Main antagonist and betrayer of Calamity.

**Potential encounter motivation:** He eventually reveals his identity and attempts to take control of the power the protagonist has reclaimed. The confrontation is personal: he has manipulated her journey from the beginning.

**Visual language:** Symmetry, rigid geometry, chains, black and dark gold materials, imposing ordered architecture.

### A God of Time — Time, Memory, and Consequence

**Locked (see Section 0):** helped seal Calamity, guards the sealed memories, lives in the Forgotten Temple, and holds stone 3. The options below are kept for reference.

**Proposed role:** A god who preserves or governs the flow of time, memories, and historical events.

**Possible motivation for fighting the protagonist:** The god knows that restoring Calamity could disrupt the timeline or release events that were deliberately sealed away. It may initially oppose the protagonist to prevent a catastrophe. Alternatively, it could be protecting a version of history that conceals the gods' betrayal.

**Possible boss mechanics:** Rewinding portions of an arena, repeating attack patterns, creating delayed versions of attacks, temporarily accelerating or slowing hazards, and revisiting earlier phases of the encounter.

**Narrative opportunity:** The time god could show the protagonist fragmented memories of the original betrayal. These memories may contradict Aureon's account.

**Visual language:** Ancient clocks, celestial instruments, rotating rings, suspended mechanisms, hourglass motifs, and architecture that appears to repeat or overlap.

### Additional possible gods

These concepts can be developed if they serve the story and gameplay.

| Proposed deity | Domain | Possible conflict |
|---|---|---|
| God of Death | Death, passage, and the boundary between life and death | May believe Calamity's return will disrupt the passage of souls or awaken things that should remain dead. |
| Goddess of Nature | Growth, life, and the wilderness | Her lands may have been devastated by Calamity's essence; she may see the protagonist as a threat even before learning the truth. |
| God of War | Conflict, strength, and conquest | May have supported Aureon's original campaign and now seeks to test or eliminate the returning Calamity. |
| God of Knowledge | Secrets, memory, and forbidden understanding | May possess evidence of Aureon's betrayal but refuse to surrender it without a price. |

### Principles for designing god boss encounters

For each god, answer:

1. What did this god believe during the original conflict?
2. Did it support Aureon, oppose him, or remain neutral?
3. What does it know about the protagonist?
4. Why does it fight her now?
5. What changes in the world or story when it is defeated?
6. Does the encounter reveal a new piece of history, or force the protagonist to make a choice?

Not every god needs to be an enemy. Some could be neutral, imprisoned, weakened, or willing to help—but each should have its own interests.

## 10. Platforming and the logic of the world

The game is a side-scrolling action-platformer. The protagonist has meaningful air movement, so verticality, gaps, elevated routes, and traversal challenges should feel like natural parts of the setting.

The world should not contain arbitrary floating platforms simply because the player needs somewhere to jump.

A useful guiding principle:

**The player should be able to understand why a platform or traversal route exists, even if its origin is mysterious.**

### Environmental explanations for platforms

**Ancient architecture**

Civilizations built vertically into cliffs, mountains, ravines, and enormous structures. Bridges, balconies, stairways, scaffolds, towers, and broken walkways provide natural platforming routes.

**Ruined infrastructure**

Collapsed cities and temples leave behind broken floors, suspended walkways, exposed beams, and disconnected structures. The player navigates what remains of an ancient built environment.

**Magical structures**

The gods created mechanisms and structures that defy ordinary physics. These can include suspended stone slabs, rotating platforms, gravity-altering rooms, and bridges that appear or disappear.

**Calamity's influence**

Areas affected by Calamity may undergo transformation. Stone can fracture and rise, roots can grow through structures, and old architecture can be reshaped by powerful energy. These environments should feel like the world is changing, not like unrelated floating objects have been placed in the air.

**Creature-assisted traversal**

Some summons can help the protagonist traverse the world. A creature might create a temporary foothold, pull down a structure, propel the protagonist upward, or carry her across a dangerous gap.

This makes summons part of the world's physical logic as well as its combat system.

### Possible region concepts

| Region | Visual identity | Platforming opportunities |
|---|---|---|
| The Settlement and Outskirts | Poor village, forest paths, defensive walls | Rooftops, ladders, watchtowers, cliffs, bridges |
| The Shattered Expanse | Ruined civilization affected by Calamity | Collapsed buildings, broken bridges, fractured terrain |
| The Forgotten Temple (the time god's temple) | Ancient religious architecture, repeating architecture and suspended celestial machinery | Tall columns, balconies, vertical chambers; platforms that shift, rewind, appear, or change position |
| Aureon's Domain | Monumental symmetrical architecture | Moving walls, ordered mechanisms, controlled hazards, vertical structures |

### Traversal design rule

Use a mixture of ordinary, architectural, and supernatural platforming. If every region uses floating magical platforms, the world may begin to feel artificial. Reserve the most unusual traversal elements for places where the lore supports them.

## 11. Story mysteries and foreshadowing

The following details could be planted early and explained later:

- Some creatures hesitate, recognize, or react unusually to the protagonist.
- The protagonist experiences memories or impressions that do not belong to her.
- The traveler knows more about the stones than he initially admits.
- His stories about his supposed daughter contain inconsistencies.
- The brother's disappearance was a deliberate attempt to protect the settlement.
- The brother's unusual resistance to corruption makes him valuable to Aureon.
- Ancient records portray Calamity differently from the traveler's account.
- The other gods remember the original conflict differently.
- The protagonist's summons may behave differently when near certain ancient places or deities.

The goal is to make the eventual revelations feel earned. Players should be able to look back and recognize clues that were present all along.

## 12. Major unresolved decisions

These questions should be answered before the plot is treated as finalized.

Questions answered in Section 0 have been removed from this list.

### Protagonist and brother
- How old are the siblings, and what is their relationship like day to day?
- What does Corin give Asha before he leaves, and what does it turn out to mean?
- What drew the creatures on the night their parents died (Sequence 0)? Lean: child Asha's dormant essence, a truth she learns late. Ordinary monsters are also acceptable. Aureon sending them is ruled out: it would make him too far-sighted.
- What does Corin's mid-game trace look like (letter, mark, something else), and where is it found?

### Aureon
- How did he begin recovering his power?
- At which exact moment does he become certain Asha is Calamity?
- What does he ultimately want the world to become?

### Calamity and the gods
- What exactly happened during Aureon's betrayal? (The time god's memory has to show it.)
- Which other gods helped seal Calamity, and why? Which opposed Aureon?
- What happened to the gods after the sealing?
- Was Calamity's original destruction intentional, accidental, or a consequence of her nature?

### The journey
- What is required to find or activate each stone?
- Who is the corrupted non-god boss guarding stone 2?
- Which further summons does Asha gain, and what traversal does each one unlock?
- **The ending:** what choice does Asha make in the finale?
- **Corin's fate:** does he survive the finale, and in what state?

---

## 13. Current narrative direction in one paragraph

Asha, a young woman from the poor settlement of Lastlight, has spent her life helping protect her home from dangerous creatures, while relying on her older brother Corin, the village's protector since creatures killed their parents. When strange monsters attack and Corin disappears, she encounters a mysterious traveler and saves him from a powerful beast. She accidentally absorbs the ancient stone he was carrying, which holds the essence of Calamity, along with the remnants of the creature she defeated. The traveler tells her a history of an ancient goddess whose power was scattered throughout the world and offers to help her find her brother by collecting the remaining stones. Unbeknownst to her, the traveler is Aureon, the god of control and order, who betrayed Calamity long ago. He means to have Asha gather all three stones, then tear the restored essence out of her and pour it into Corin, whom he holds captive, to make Corin his puppet. The greatest secret is that Asha is not merely compatible with Calamity's essence: she is Calamity reborn.

---

**Document note:** This is a working foundation, not a finalized script or canon. Keep confirmed ideas separate from proposals as the story develops. The names, domains, motivations, and boss concepts for the additional gods are placeholders until they are deliberately chosen. Sections 1–11 still say "the protagonist" and "the brother"; they mean Asha and Corin.
