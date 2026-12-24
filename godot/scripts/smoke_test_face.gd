extends SceneTree

func _initialize() -> void:
	call_deferred("_check")

func _check() -> void:
	var studio = load("res://scenes/preview.tscn").instantiate()
	root.add_child(studio)
	await process_frame
	var gen = ClassDB.instantiate("NPCGenerator")
	var fields: Dictionary = studio.face_fields
	var original: Dictionary = studio.current_profile.appearance.duplicate()
	for key in ["Cut", "Fringe", "Beard", "expression"]:
		fields[key].select(fields[key].item_count - 1)
		fields[key].item_selected.emit(fields[key].selected)
	fields.hair_color.color = Color("#965534")
	fields.hair_color.color_changed.emit(fields.hair_color.color)
	var saved = gen.deserialize_profile(gen.serialize_profile(studio.current_profile))
	if not saved.success or saved.profile.appearance.hair_style != 95 or saved.profile.appearance.expression != 5 or saved.profile.appearance.hair_color.to_html(false) != "965534":
		push_error("Face controls did not survive serialization")
		quit(1)
		return
	if studio.get_node("RightTabs/Face & Hair").get_rect().end.y > studio.size.y:
		push_error("Face panel extends past the viewport")
		quit(1)
		return
	studio.get_node("RightTabs/Face & Hair/Content/Reset").pressed.emit()
	if studio.current_profile.appearance != original:
		push_error("Failed to restore seed appearance")
		quit(1)
		return
	studio.gender_option.select(1)
	studio.gender_option.item_selected.emit(1)
	studio.seed_spin.value = 12346
	if fields.Cut.item_count != 12 or fields.Beard.selected != 0 or studio.gender_option.selected != 1:
		push_error("Female preset lost on seed change")
		quit(1)
		return
	fields.Cut.select(11)
	fields.Cut.item_selected.emit(11)
	var loaded = gen.deserialize_profile(gen.serialize_profile(studio.current_profile))
	if not loaded.success or loaded.profile.geometry_override.chest_curve != 2 or loaded.profile.appearance != studio.current_profile.appearance:
		push_error("Female preset changed after loading")
		quit(1)
		return
	studio.chest_slider.value = 0
	studio.gender_option.select(0)
	studio.gender_option.item_selected.emit(0)
	studio.gender_option.select(1)
	studio.gender_option.item_selected.emit(1)
	if fields.Cut.selected != 11 or studio.current_profile.generation.generator_version != 4:
		push_error("Female hairstyle lost when switching presets")
		quit(1)
		return
	print("Face preview controls, serialization and reset passed")
	quit()
