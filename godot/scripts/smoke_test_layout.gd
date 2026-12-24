extends SceneTree

func _initialize() -> void:
	call_deferred("_check")

func _check() -> void:
	var ui = load("res://scenes/preview.tscn").instantiate()
	root.add_child(ui)
	await process_frame
	var tabs: TabContainer = ui.get_node("RightTabs")
	var left: Control = ui.get_node("Controls")
	var preview: Control = ui.get_node("PreviewArea")
	if tabs.get_tab_count() != 2 or left.get_global_rect().intersects(preview.get_global_rect()) or tabs.get_global_rect().intersects(preview.get_global_rect()):
		push_error("Preview columns overlap or tabs are missing")
		quit(1)
		return
	for index in 2:
		tabs.current_tab = index
		await process_frame
		await process_frame
		var scroll: ScrollContainer = tabs.get_current_tab_control()
		if not scroll.visible or scroll.size.x <= 0 or scroll.size.y <= 0:
			push_error("Tab is not visible")
			quit(1)
			return
		var content: Control = scroll.get_child(0)
		if content.size.x > scroll.size.x:
			push_error("Tab content extends beyond available width")
			quit(1)
			return
		var previous_end := 0.0
		for row in content.get_children():
			if row is Control and row.visible:
				if row.position.y < previous_end - 0.1 or row.position.x + row.size.x > content.size.x + 0.1:
					push_error("Overlapping or clipped control in " + scroll.name)
					quit(1)
					return
				previous_end = row.position.y + row.size.y
	print("Preview columns and both scrollable tabs fit without overlap")
	quit()
