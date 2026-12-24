extends SceneTree

func _initialize() -> void:
	var catalog_path := "res://assets/equipment/catalog.json"
	var file := FileAccess.open(catalog_path, FileAccess.READ)
	if file == null:
		push_error("Equipment catalog is missing")
		quit(1)
		return
	var catalog = JSON.parse_string(file.get_as_text())
	if not catalog is Dictionary or not catalog.has("items"):
		push_error("Invalid equipment catalog")
		quit(1)
		return
	var gen = ClassDB.instantiate("NPCGenerator")
	var profile: Dictionary = gen.create_default_profile(1, 12345)
	var slots := ["shirt", "pants", "armor", "boots"]
	var directions := ["south", "north", "east", "west"]
	var count := 0
	for item in catalog.items:
		var slot := slots.find(item.slot)
		for direction in directions.size():
			var path: String = "res://assets/equipment/" + item.worn_sprites[directions[direction]]
			var saved := Image.load_from_file(path)
			var generated: Image = gen.render_equipment_asset(profile, slot, item.style, 0, direction, 0.0)
			if saved == null or generated == null or saved.get_data() != generated.get_data():
				push_error("Saved sprite differs from generator: " + path)
				quit(1)
				return
			count += 1
	if count != 96:
		push_error("Expected 96 sprites, got " + str(count))
		quit(1)
		return
	print("Verified ", count, " equipment sprite files against generator")
	quit(0)
