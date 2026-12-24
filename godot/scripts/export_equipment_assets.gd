extends SceneTree

# Export reference-pose item sprites. Item IDs and directional file names are
# stable; profiles and poses can also be rendered on demand through the API.
const ITEMS := [
	["tunic", "short_sleeve_shirt", "long_coat", "peasant_tunic", "linen_chemise", "heraldic_surcoat"],
	["trousers", "shorts", "work_pants", "laced_hose", "breeches", "split_hose"],
	["leather_vest", "cuirass", "plate_armor", "chainmail", "gambeson", "brigandine"],
	["ankle_boots", "riding_boots", "greaves", "turnshoes", "wrapped_boots", "sabatons"],
]
const DIRECTIONS := ["south", "north", "east", "west"]

func _initialize() -> void:
	if not ClassDB.class_exists("NPCGenerator"):
		push_error("Build and import the NPCGenerator GDExtension first.")
		quit(1)
		return
	var generator = ClassDB.instantiate("NPCGenerator")
	var profile: Dictionary = generator.create_default_profile(1, 12345)
	var output_dir := ProjectSettings.globalize_path("res://assets/equipment")
	if DirAccess.make_dir_recursive_absolute(output_dir) != OK:
		push_error("Could not create equipment asset directory.")
		quit(1)
		return
	var count := 0
	for slot in ITEMS.size():
		for item in ITEMS[slot].size():
			for direction in DIRECTIONS.size():
				var img: Image = generator.render_equipment_asset(profile, slot, item + 1, 0, direction, 0.0)
				if img == null:
					push_error("Could not generate " + ITEMS[slot][item])
					quit(1)
					return
				var path: String = output_dir.path_join(ITEMS[slot][item] + "_" + DIRECTIONS[direction] + ".png")
				if img.save_png(path) != OK:
					push_error("Could not write " + path)
					quit(1)
					return
				count += 1
	print("Exported ", count, " transparent equipment sprites to ", output_dir)
	quit(0)
