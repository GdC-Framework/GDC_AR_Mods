# Player loadout editor (GDC Mission Maker Tools)

English | [Français](GDC_LoadoutEditor.fr.md)

The **GDC Loadout Editor** is a World Editor tool to edit the loadout of a character prefab without opening its components one by one: clothing, weapons, equipment (binoculars, watch) and inventory. It is designed to quickly prepare the player roles of a mission. The tool:

- shows the whole loadout on a single panel, with slot and prefab names;
- shows each pocket, pouch or backpack with its real capacity (volume, slots, weight) and flags what will not fit in game;
- can automatically distribute a list of items (magazines, grenades, medical supplies...) into the worn gear;
- shows the total weight of the loadout and how full each piece of gear is;
- shows and sets the spare magazines of each weapon in one dialog;
- lists, like an arsenal, the gear of the loaded mods that fits each slot of the character (catalog);
- copies a loadout to several other prefabs at once;
- works with vanilla, RHS or GDC prefabs, as long as they are in an editable project.

The tool is provided by the **GDC Mission Maker Tools** addon. It adds nothing to the game: it only edits prefabs in the Workbench. There is no need to add this addon as a dependency of a mission: load it to edit, by ticking it in "Open With Addons" when starting the Workbench.

## Before you start

- The **GDC Mission Maker Tools** addon must be loaded in the Workbench, along with **every mod the character's gear comes from** (RHS for example). Without them, the tool cannot read the gear: it says so and refuses to apply changes.
- A **world must be open** in the World Editor (any world, a test world is enough).
- The prefab to edit must be **in one of your projects** (your mission mod for example). Prefabs of the base game and of packed mods (RHS, Workshop mods) are read-only.

> **Tip** — To edit an RHS or vanilla soldier, first create **your own prefab** from it in your mission mod (from the Resource Browser, by creating an inherited prefab or a copy), then edit this new prefab with the tool. Store it in a folder of your mission, for example `YourMissionMod/Prefabs/Characters/MyMission/`.

## Open the tool

In the World Editor, click the **suitcase** icon in the toolbar. The tool panel opens on the right.

## The 4 steps

1. **Choose the character**: in the **Character** section, select the prefab in the **Prefab** field, then click **Load**. The panel fills with the prefab's loadout. The console shows the file that will be modified, or that the prefab is read-only.
2. **Edit** the loadout in the **Worn**, **Weapons**, **Equipment** and **Inventory** sections (see below).
3. Click **Apply**: the changes are applied to the prefab. A progress bar is shown during the operation.
4. **Save**: the tool then offers **Save world** (saves the world and the prefab, like Ctrl+S) or **Later**. As long as the world is not saved, the prefab file is not modified on disk.

> **Important** — **Save world** also saves all other pending changes of the open world, exactly like Ctrl+S.

Until you click **Apply**, nothing is written: a new **Load** cancels all your changes.

## Panel sections

### Worn (clothing)

One entry per clothing slot of the character (`HAT`, `JACKET`, `PANTS`, `VEST`, `BACK`...), with the worn prefab. Change the prefab to change the clothing, clear it to remove the item. Slots are read from the prefab: slots added by mods (armband, glasses...) appear too, and an empty slot is listed anyway (`BACK` without a backpack, for example).

Do not add lines (**+** button) or remove any, here or in **Weapons**, **Equipment** or **Inventory**: each line stands for a slot or a storage of the prefab. To add a backpack, pick it in the `BACK` line; to remove it, clear that line.

> **Important** — After changing the jacket, backpack, pants or vest, click **Refresh Containers** to update the list of inventory containers (see [Changing clothing](#changing-clothing)).

### Weapons

One entry per weapon slot of the character, for example `WEAPON SLOT 0 (PRIMARY)`, `WEAPON SLOT 2 (SECONDARY)`, `GRENADE SLOT 3 (GRENADE)`. Choose the weapon or grenade of each slot, or clear it.

The tool does not handle weapon attachments (scope, suppressor...): choose a **weapon variant** that already has them.

### Equipment

The character's equipment slots, such as `BINOCULARSLOT` (binoculars) and `WRISTWATCHSLOT` (watch).

### Inventory

One **container** per storage of the worn gear: the jacket, the pants, the backpack, and each pouch of the vest. Expand a container to see and edit its items (**Items**): one prefab and one quantity per line. Setting the quantity to 0 removes the item.

The title of each container reads as follows:

```
VEST > m67_2 (Pouch_Filbe_M67_Base)  ·  1 item, 1 / 1 slots
```

- on the left, the storage: the worn gear (in capitals), the pouch and its prefab;
- after the dot, the content and the capacity.

Under the title, the **Fill** line shows how full the container is, for the fullest of its limits (volume, slots or weight):

```
██████████░░░░░░░░░░  54 %  volume
❗ ████████████████████  115 %  volume
```

`❗` marks the bar when the container is in alert, as in its title. In a slot-based pouch, only the items the slots accept count. The bar cannot be edited: it is updated by every button of the tool. After editing the items by hand, click **Refresh Containers**. Automatic placement, storages not on the current gear and storages of unknown capacity show `no fill` and the reason.

There are two kinds of storage:

| Type | Examples | Capacity shown | What matters in game |
|---|---|---|---|
| **Volume-based** | jacket, pants, backpack, one-piece vest, some pouches | `860 / 1600` (used volume / max volume) and, if set, `1.2 / 10.0 kg` | volume, max weight and max size of an item |
| **Slot-based** | most RHS vest pouches | `2 / 2 slots` | one item per slot, and **only the accepted item types** (for example an M67 pouch only accepts a fragmentation grenade) |

Many vests hold nothing themselves: they only carry their pouches. This is the case of the ALICE belt, the Soviet harness, and RHS or Pattern 69 vests. In game, the inventory shows them as one storage grouping their pouches; the tool only shows the pouches. An item aimed at the vest itself is not created in game: its container shows the `NOT SPAWNED: HOLDS NOTHING ITSELF` alert. **Fix Overflow** places these items elsewhere, **Refresh Containers** moves them to **Items To Distribute**. ALICE and Pattern 69 backpacks have a real compartment besides their pouches: they stay volume-based storages.

The last containers of the list are special:

- **AUTOMATIC PLACEMENT**: items placed here have no precise destination; the game stores them wherever it finds room. It is always last in the list.
- Containers whose title is a path (for example `Vest/Vest_PCGen_III_rifleman_filbe.et/nerd/Pouch_PCGEN3_ifak.et`) target a pouch **that is not on the current gear**. Their items will not be created there in game.

### Alerts

| Icon | Message | Meaning |
|---|---|---|
| ❗ | `OVER CAPACITY +240 (+15 %)`, `OVER CAPACITY +2 items` | Too many items for the volume or number of slots, by how much: the excess will not be created. |
| ❗ | `OVERWEIGHT +1.2 kg` | The storage's max weight is exceeded, by how much (the content of attached pouches counts). |
| ❗ | `NOT ACCEPTED: <item>` | This item type is not accepted by this pouch (a magazine in a grenade pouch for example). |
| ❗ | `TOO LARGE: <item>` | The item is larger than what the storage accepts. |
| ❗ | `NOT SPAWNED: HOLDS NOTHING ITSELF` | The items are aimed at a vest that holds nothing itself (ALICE belt for example): the game does not create them. |
| ⚠ | `NOT ON CURRENT GEAR` | The targeted storage does not exist on the worn gear. |
| 🟡 | `AUTOMATIC PLACEMENT` | Items are in automatic placement: the game will decide where they go. |

The icon is placed at the start of the line, to spot problems at a glance. Each alert is also detailed in the Workbench console.

The primary weapon (weapon slot 0) shows its spare magazines in the inventory, for example `WEAPON SLOT 0 (PRIMARY) · 6 SPARE MAGAZINES`, or `⚠ NO SPARE MAGAZINE`. A magazine counts when it fits the weapon (same magazine well); the one loaded in the weapon does not count.

Check Mission (Ctrl+Alt+C) runs the same checks on every playable slot of the mission: overflowing loadouts (rule 3.5), primary weapons without a spare magazine (rule 3.6) and prefabs not found (rule 3.7). The Loadout Editor then shows the details.

## Changing clothing

When you change a clothing item in **Worn**, click **Refresh Containers**. The tool then adapts the inventory to the new gear:

1. each container is attached to the equivalent storage of the new gear: same slot name (`radio` → `radio`), or failing that **same pouch model** if there is only one;
2. items that find no equivalent storage are moved to **Items To Distribute** (**Automatic Distribution** section), and the console lists what was moved.

You can then distribute them with **Distribute Items** (see below) or place them by hand.

> **Warning** — Items left in **Items To Distribute** are not part of the loadout: if you click **Apply** without distributing them, they are removed from the character.

## Distributing items automatically

The **Automatic Distribution** section stores a list of items without choosing each pouch by hand.

1. (Optional) **Clear Inventory** empties the whole inventory of the panel, after confirmation. Nothing is written before **Apply**.
2. Add the items to **Items To Distribute** (**+** button, then one prefab and one quantity per line).
3. If needed, set **Distribution Order**: the order in which the gear is filled, as slot names separated by commas. Default: `Vest,ArmoredVest,Jacket,Pants,Back`.
4. Click **Distribute Items**.

For each item, the tool first looks for a free **slot-based pouch** that accepts this item type (a grenade goes into a grenade pouch), then for a **volume-based storage** that still has room, respecting max volume, weight and size. What fits nowhere goes to **AUTOMATIC PLACEMENT** and is reported in the console. The **Items To Distribute** list is emptied once the distribution is done.

Check the result in **Inventory**, then click **Apply**.

## Fixing overfull storages

When containers show `❗` (over capacity, overweight, item not accepted or too large), click **Fix Overflow**:

1. in each storage over its limits, the tool keeps the items in their order as long as they fit, and takes out the rest (the last items of the list first). Items refused whatever the room (type not accepted, too large) are taken out too, as are all those aimed at a vest that holds nothing itself;
2. the items taken out are placed in the storages with room, following **Distribution Order**, like **Distribute Items** (matching pouches first). Put `Back` first in **Distribution Order** to fill the backpack first;
3. items that fit nowhere are moved to **Items To Distribute**: remove some, or change the gear and click **Distribute Items**.

When gear is over its weight limit because of the pouches attached to it, the pouches give way first; the items of the gear itself only move when they exceed the limit by themselves. Storages within their limits are not touched. The console lists each move, for example `2 x Mag_STANAG: VEST > pouch -> BACK`.

> **Note** — **Fix Overflow** fixes overfull storages, not an overweight character: moving items does not lower the total weight. When the total is over the character's limit, the console says so: remove items.

## Summary

The **Summary** section shows the weight and fill of the loadout, updated by every button:

```
TOTAL  ·  22.9 / 80.0 kg
PARTS  ·  worn 10.8, weapons 3.9, equip. 1.6, inv. 6.6 kg
VEST  ·  Vest_ALICE_rifleman
  └ 2.0 + 2.5 kg  ·  volume 26 %
```

- the first line compares the total weight with the limit of the character's inventory; `❗ ... OVERWEIGHT +4.0 kg` when it is exceeded;
- then two lines per worn gear with storage room: the gear and its prefab, then its own weight + the weight of what it carries, and how full it is (volume, or slots for slot-based pouches). `❗` marks gear with a container in alert;
- a last line counts the containers in alert, detailed in **Inventory**.

The pouches attached to the gear count in the weight of the gear, not separately. After editing the panel by hand (quantities, prefabs), click **Refresh Containers** to update the summary.

## Managing magazines

Click **Manage Magazines**. A dialog asks how many spare magazines each weapon should have. Its fields open with the spare magazines carried now:

| Field | Weapons | Opens with |
|---|---|---|
| **Primary** | primary weapon (weapon slot 0) | its spare magazines in the inventory |
| **Handgun** | handgun (secondary slot) | its spare magazines in the inventory |
| **Others** | other weapons, launchers for example (rockets) | the most carried by one of these weapons |

Above the fields, the dialog names the weapon of each field, for example `Primary: Rifle_M16A2  ·  3 spare magazines`. A field without a weapon shows `no weapon`, a weapon without magazines (single-shot launcher) `takes no magazine`. A magazine counts when it fits the weapon (same magazine well); the one loaded in the weapon does not count.

Change a count, then click **OK**. A number typed on the keyboard is taken only once the field is left: press **Tab** or click another field before **OK**. Otherwise Workbench keeps the count the field opened with, and the console says that no count changed.

- **raised**: the tool adds the missing magazines, with **the magazine the weapon is loaded with**. With 3 carried and the field raised to 6, 3 are added. They are placed like **Distribute Items** (magazine pouches first).
- **lowered**: the tool removes the extra magazines fitting the weapon, from the last container of the panel first, and in each container from its last items. With 6 carried and the field lowered to 4, 2 are removed.
- **left as it opened**: nothing changes, even for a weapon of **Others** carrying another count than the field shows.

The console lists what was added or removed; press **Apply** to write it into the prefab. A weapon without a default magazine is reported in the console: pick its magazines with the catalog (**MAGAZINES** view).

## Catalog

The **Catalog** section lists, like an arsenal, the prefabs of the loaded mods that fit the slots of the loaded character:

| View | Lists | Fits when |
|---|---|---|
| **WORN** | clothing, for each worn slot | same body area as the slot (vest for `VEST`, helmet for `HAT`...) |
| **WEAPONS** | weapons and throwables, for each weapon slot | same slot type (primary, secondary, grenade) |
| **EQUIPMENT** | items for each equipment slot | item type accepted by the slot (binoculars, watch) |
| **MAGAZINES** | magazines, for each weapon of the panel | same magazine well as the weapon; the one loaded in the weapon is marked `loaded in the weapon` |
| **ITEMS** | every other item (medical supplies, radios, tools...) | always |

1. Choose the **Catalog View**, and if needed type words in **Catalog Filter** (for example `alice`, `m16 tracer`): only prefabs whose path contains every word are listed.
2. Click **Search Catalog**. The first search scans the mods (from a few seconds to a minute with large mods), then the scan is kept until the Workbench is closed. Results show the slot, the prefab and its weight; the current prefab of a slot is marked `current`. At most 150 results are listed: the console gives the total, add words to the filter to narrow it.
3. Tick **Use** on the wanted results (a `✔` appears in the title), and set **Count** for magazines and items.
4. Click **Use Picked**:
   - clothing, weapons and equipment replace the current one of their slot. When a clothing item is replaced, the items it carried are placed in the new gear, as with **Refresh Containers** followed by **Distribute Items**;
   - magazines and items are added to the inventory, like **Distribute Items**.

Check the result, then click **Apply**.

**Catalog Folders** sets the folders scanned in each mod (default `Prefabs/Characters,Prefabs/Weapons,Prefabs/Items`). Tick **Catalog Rescan** to scan again at the next search, after loading a mod or creating prefabs. Characters are not listed, nor base and preview prefabs, recognised by their file name only (ending in `_base`, or containing `preview`): a base prefab named otherwise is listed. When **Use Picked** replaces a weapon, the magazines of the previous one stay in the inventory: the console lists those that do not fit the new weapon.

## Copying a loadout to other prefabs

The **Copy** section writes the loadout of the panel into other character prefabs, for example to give the same gear to every rifleman of a mission.

1. Add the target prefabs in **Copy Targets** (**+** button). They must be editable, like the loaded prefab.
2. Tick the parts to copy: **Copy Worn**, **Copy Weapons**, **Copy Equipment**, **Copy Inventory**.
3. Click **Copy To Targets**, check the list in the confirmation, then **Copy**.

How each part is copied:

- clothing, weapons and equipment: slot by slot, by slot name. A slot the target does not have is reported in the console;
- inventory: the inventory of the target is replaced by the one of the panel, container by container. Items whose pouch is not on the target gear are placed again, like **Distribute Items**, even when the target keeps an entry aimed at that pouch (left by gear it no longer wears, often inherited): that entry stays empty;
- without **Copy Inventory**, the targets keep their items; those whose storage disappears with the new gear are placed in it.

The panel is copied **as shown**, with its changes not applied yet: click **Apply** too to write them into the loaded prefab. Prefabs inheriting from a target (child prefabs, such as the roles made from a base soldier) change with it, unless they set their own loadout: the confirmation reminds it. Targets that already have the loadout are not modified, and the console lists them apart. The whole copy is a single **Ctrl+Z**. As with **Apply**, the tool then offers to save the world.

## Buttons

| Button | Role |
|---|---|
| **Load** | Loads the prefab chosen in **Character**. Also cancels all changes not applied. |
| **Refresh Containers** | Adapts the inventory after a clothing change. |
| **Clear Inventory** | Empties the whole inventory of the panel, after confirmation. |
| **Distribute Items** | Distributes the items of **Items To Distribute** into the gear. |
| **Fix Overflow** | Moves the items of the storages over their limits to storages with room; those that fit nowhere go to **Items To Distribute**. |
| **Manage Magazines** | Shows the spare magazines of each weapon and asks how many it should have, then adds the missing ones or removes the extra ones. |
| **Apply** | Applies the changes to the prefab, then offers to save the world. |
| **Search Catalog** | Lists the prefabs fitting the character for the chosen view. |
| **Use Picked** | Puts the ticked catalog results on the loadout. |
| **Copy To Targets** | Writes the loadout of the panel into the prefabs of **Copy Targets**. |

## Safeguards

The tool refuses or asks for confirmation in the following cases:

- **Read-only prefab** (base game or packed mod): Apply shows an error and writes nothing.
- **Prefab not found**: if prefabs of the loadout cannot be loaded, the console lists them at Load. Either their mod is not loaded (RHS for example), or the reference is broken (file removed or renamed in a mod, the parent prefab included). While **worn clothing** cannot be loaded, **Apply is blocked**: its storages cannot be read. Load the mod, or replace that clothing in the panel. A weapon, equipment or inventory item that cannot be loaded does not block: Apply writes it back as it is and says so in the console. Replace it in the panel if its reference is broken.
- **Unusual write**: if Apply would lose more than half of the inventory, empty several clothing slots or put the same item in several slots, a confirmation is asked (**Cancel** by default).
- **Prefab modified elsewhere**: if the prefab changed since the Load (edited by hand for example), Apply refuses to write; click **Load** and start again.
- **Lines added or removed** in **Worn**, **Weapons**, **Equipment** or **Inventory**: every button but **Load** refuses to act, and a window explains what to do at the first refusal (see the [FAQ](#faq)).
- **Copy**: read-only targets, the loaded prefab itself and targets that keep worn clothing that cannot be loaded are skipped and listed in the console; the others are still written. The copy is refused in Edit Prefab mode: open a world.

All tool messages in the console start with `[GDC LoadoutEditor]`.

## FAQ

**Nothing happens when I choose a prefab.**
Click **Load**: the Workbench does not notify the tool when the field changes.

**Right-click Copy/Paste does not work to paste items.**
It is a Workbench limitation: **Paste** is disabled in the tool panel. Type the items by hand, or use automatic distribution.

**I added or removed a backpack, and no button answers anymore except Load.**
The backpack was added with a new line (**+** button), or removed by deleting its line. Each line of **Worn**, **Weapons**, **Equipment** and **Inventory** stands for a slot or a storage of the prefab: when lines are added or deleted, the tool no longer knows where to write and refuses everything but **Load**. A window explains it at the first refusal, then the console.
Click **Load** to restore the panel (changes not applied yet are lost), then:
- to add a backpack, pick it in the `BACK` line, empty when the character has none;
- to remove it, clear the prefab of that line;
- then click **Refresh Containers**: the inventory gains or loses the backpack's containers.

The same goes for other clothing, weapons and equipment. To add items, use the **Items** of a container or **Items To Distribute**.

**I applied but my file did not change.**
The tool edits the prefab in memory: save the world (**Save world** in the offered window, or Ctrl+S).

**A pouch shows `0 / 0`, or a vest shows `NOT SPAWNED: HOLDS NOTHING ITSELF`.**
Some gear has no storage room of its own: a plate carrier alone, or a vest that only carries its pouches (ALICE belt, RHS vests). Any item placed in it will not be created in game. Press **Fix Overflow** to place it elsewhere.

**The game shows fewer storages than the editor, and items of the vest are gone.**
The game inventory groups a vest and its pouches into one storage: this is expected. The missing items were probably aimed at the vest itself, which holds nothing (earlier versions of the tool offered it as a storage). Press **Load**: their container shows the `NOT SPAWNED: HOLDS NOTHING ITSELF` alert. Press **Fix Overflow**, then **Apply**.

**Items stay in `NOT ON CURRENT GEAR` after a Load.**
The prefab targets pouches that are not on the current gear. Click **Refresh Containers**: the items are attached to an equivalent pouch, or moved to **Items To Distribute**.

Special case: the prefab targets a storage through an old file path, because its mod moved the file (for example `Prefabs/Characters/Rhodesia/Backpacks/Pattern69_Medium_Pack_Green.et` in Project Dingo, while the worn backpack is in `Prefabs/Characters/Backpacks/P69_MediumPack/`). The console says so at Load. **Refresh Containers** then puts the items back in the worn storage with the same file name, and **Apply** writes the right path.

**Apply refuses to write: prefabs cannot be loaded.**
Only worn clothing that cannot be loaded blocks. Load the mod that provides it and **Load** again, or replace the clothing in the panel. If no mod provides the prefab (reference broken in a mod, such as `FieldDressing_RSF` in Project Dingo), replace it in the panel: an inventory item that cannot be loaded does not block Apply, but it will not be created in game.
