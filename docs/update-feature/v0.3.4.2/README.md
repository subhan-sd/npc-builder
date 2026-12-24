# Procedural equipment assets

The equipment catalog lives in `godot/assets/equipment/catalog.json`. It assigns
stable item IDs, slots and style IDs to 24 designs. Each item has four transparent
PNG files for south, north, east and west: 96 files in total. These are worn,
intact reference sprites generated for the default character in idle pose. Their
32×48 canvas uses the same origin as the character, so they can be layered on
that exact reference character without manual offsets. They are not cropped icons
or floor, damaged or broken-state artwork.

The equipment preview generates the same sprites dynamically to fit the current
character, direction and animation frame. Separate transparent layers are drawn in
order: shirt, pants, armor, boots, then physical conditions. The reference PNGs are
not used by the preview and do not automatically fit other bodies or poses.

To regenerate all reference PNGs after building the extension, run:

```sh
godot --headless --path godot --script res://scripts/export_equipment_assets.gd
```

The command overwrites the 96 reference PNGs. To verify them against the current
generator, run `godot --headless --path godot --script res://scripts/smoke_test_equipment_assets.gd`.
Use the actual Godot executable path if it is not on PATH.

For custom characters or animation frames, the Godot `NPCGenerator` method
`render_equipment_asset(profile, slot, style, anim_state, direction, anim_time)`
returns an isolated `Image`. Slots are 0=shirt, 1=pants, 2=armor, 3=boots;
styles range from 1 through 6. Use `Image.save_png()` to persist the result.
C++ callers can use `CharacterGenerator::render_equipment_sprite` with a loadout.
The regular `render_profile` method accepts an optional runtime `equipment`
dictionary whose slot values are 0 (none) or 1–6.

The generated PNGs and item IDs provide an asset foundation, but dropping,
inventory, damage, durability and broken-item variants are not implemented.
Loadouts are runtime-only and are not persisted by CharacterProfile serialization
or exposed through the C API. Coverage and occlusion are approximate for some
poses, particularly side views, overlapping limbs and the fall animation.

The added medieval designs are peasant tunic, linen chemise, heraldic surcoat,
laced hose, breeches, split hose, chainmail, gambeson, brigandine, turnshoes,
wrapped boots and sabatons. The existing IDs and designs remain available.

## Kingdom livery

Choose a shirt or armor in the right panel, then select a kingdom or customize
the colors. Original colors restores the item palette. The pattern applies to
cloth. Badges appear on the front and back. Armor uses a metal finish, colored
trim and a cloth panel under the badge.

![Four palettes with and without plate armor](../../references/kingdom_livery.png)

Assign a reusable Dictionary to `profile.equipment.livery` for both
`render_profile` and `render_equipment_asset`. In C++ use `EquipmentLoadout::livery`.
The preview's four example palettes are defined in `godot/scripts/livery.gd`.
This setting belongs to the runtime loadout and is not saved by serialize_profile.

```gdscript
var colors = {
    "shirt": true, "armor": true,
    "cloth": Color("#a42637"), "trim": Color("#ffce63"), "metal": Color("#657694"),
    "pattern": 1, # 0 plain, 1 halved, 2 quartered, 3 chevron
    "badge": 3,   # 0 none, 1 cross, 2 diamond, 3 crown
}
profile.equipment = {"shirt": 6, "armor": 3, "livery": colors}
```
