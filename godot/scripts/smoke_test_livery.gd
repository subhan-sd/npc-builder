extends SceneTree

func _initialize() -> void:
	call_deferred("_check")

func _check() -> void:
	var studio = load("res://scenes/preview.tscn").instantiate()
	root.add_child(studio)
	await process_frame
	var panel = studio.get_node("RightTabs/Equipment/Livery")
	var gen = ClassDB.instantiate("NPCGenerator")
	var sheet := Image.create(96, 96, false, Image.FORMAT_RGBA8)
	sheet.fill(Color("#242631"))
	var seen := []
	studio.shirt_box.select(6)
	studio.pants_box.select(1)
	studio.boots_box.select(3)
	for i in 4:
		panel.house.select(i + 1)
		panel.house.item_selected.emit(i + 1)
		for row in 2:
			studio.armor_box.select(3 * row)
			studio._update_display()
			var profile: Dictionary = studio.current_profile
			var worn: Image = gen.render_profile(profile, 0, 0, 0.0)
			var combined: Image = gen.render_profile(gen.generate_profile(12345, 1), 0, 0, 0.0)
			for slot in 4:
				var style: int = [6, 1, 3 * row, 3][slot]
				if style:
					var asset: Image = gen.render_equipment_asset(profile, slot, style, 0, 0, 0.0)
					combined.blend_rect(asset, Rect2i(0, 0, 32, 48), Vector2i.ZERO)
			if combined.get_data() != worn.get_data() or seen.has(worn.get_data()):
				push_error("Palette missing or exported layers differ from worn items")
				quit(1)
				return
			seen.append(worn.get_data())
			sheet.blend_rect(worn, Rect2i(4, 0, 24, 48), Vector2i(i*24, row*48))
	if "--sheet" in OS.get_cmdline_user_args():
		sheet.resize(768,768,Image.INTERPOLATE_NEAREST)
		sheet.save_png("user://livery.png")
		print(ProjectSettings.globalize_path("user://livery.png"))
	print("Verified four liveries with and without armor")
	quit()
