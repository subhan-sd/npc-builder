extends Control

@onready var sprite: TextureRect = $PreviewArea/TextureRect
@onready var seed_spin: SpinBox = $Controls/Content/SeedRow/SpinBox
@onready var age_spin: SpinBox = $Controls/Content/AgeRow/SpinBox
@onready var age_stage: Label = $Controls/Content/Stage
@onready var gender_option: OptionButton = $Controls/Content/GenderRow/OptionButton
@onready var preset_option: OptionButton = $Controls/Content/PresetRow/OptionButton
@onready var chest_slider: HSlider = $Controls/Content/ChestRow/HSlider
@onready var height_slider: HSlider = $Controls/Content/HeightRow/HSlider
@onready var torso_ratio_slider: HSlider = $Controls/Content/TorsoRatioRow/HSlider
@onready var mass_slider: HSlider = $Controls/Content/MassRow/HSlider
@onready var musc_slider: HSlider = $Controls/Content/MuscRow/HSlider
@onready var post_slider: HSlider = $Controls/Content/PostRow/HSlider
@onready var anim_option: OptionButton = $Controls/Content/AnimRow/OptionButton
@onready var dir_option: OptionButton = $Controls/Content/DirRow/OptionButton
@onready var amp_arm_box: CheckBox = $Controls/Content/Amputations/LeftArm
@onready var amp_leg_box: CheckBox = $Controls/Content/Amputations/LeftLeg

@onready var shirt_box: OptionButton = $RightTabs/Equipment/Livery/ShirtRow/Shirt
@onready var pants_box: OptionButton = $Controls/Content/Equipment/Pants
@onready var armor_box: OptionButton = $RightTabs/Equipment/Livery/ArmorRow/Armor
@onready var boots_box: OptionButton = $Controls/Content/Equipment/Boots

var saved_faces := {}
var current_profile: Dictionary = {}
var anim_time: float = 0.0
var _active_texture: ImageTexture = null

func _ready() -> void:
	_setup_ui()
	_setup_face()
	_on_seed_changed(seed_spin.value)

func _setup_ui() -> void:
	gender_option.clear()
	gender_option.add_item("Male", 0)
	gender_option.add_item("Female", 1)

	preset_option.clear()
	preset_option.add_item("Custom", 0)
	preset_option.add_item("Slim", 1)
	preset_option.add_item("Average", 2)
	preset_option.add_item("Heavy", 3)
	preset_option.add_item("Muscular", 4)

	anim_option.clear()
	anim_option.add_item("Idle", 0)
	anim_option.add_item("Walk", 1)
	anim_option.add_item("Run", 2)
	anim_option.add_item("Attack", 3)
	anim_option.add_item("Fall", 4)
	anim_option.add_item("Swim", 5)

	dir_option.clear()
	dir_option.add_item("South (Front)", 0)
	dir_option.add_item("North (Back)", 1)
	dir_option.add_item("East (Right)", 2)
	dir_option.add_item("West (Left)", 3)

	seed_spin.value_changed.connect(_on_seed_changed)
	age_spin.value_changed.connect(func(_v): _update_display())
	gender_option.item_selected.connect(_on_gender_changed)
	preset_option.item_selected.connect(_on_preset_changed)

	chest_slider.value_changed.connect(func(_v): _update_params())
	height_slider.value_changed.connect(func(_v): _update_params())
	torso_ratio_slider.value_changed.connect(func(_v): _update_params())
	mass_slider.value_changed.connect(func(_v): _update_params())
	musc_slider.value_changed.connect(func(_v): _update_params())
	post_slider.value_changed.connect(func(_v): _update_params())

	anim_option.item_selected.connect(func(_i):
		anim_time = 0.0
		_update_display()
	)
	dir_option.item_selected.connect(func(_i): _update_display())
	amp_arm_box.toggled.connect(func(_b): _update_display())
	amp_leg_box.toggled.connect(func(_b): _update_display())
	var designs = [
		["None", "Tunic", "Short sleeves", "Long coat", "Peasant tunic", "Linen chemise", "Heraldic surcoat"],
		["None", "Trousers", "Shorts", "Work pants", "Laced hose", "Breeches", "Split hose"],
		["None", "Leather vest", "Cuirass", "Plate armor", "Chainmail", "Gambeson", "Brigandine"],
		["None", "Ankle boots", "Riding boots", "Greaves", "Turnshoes", "Wrapped boots", "Sabatons"],
	]
	var selectors = [shirt_box, pants_box, armor_box, boots_box]
	for i in selectors.size():
		for label in designs[i]:
			selectors[i].add_item(label)
		selectors[i].item_selected.connect(func(_index): _update_display())

func _process(delta: float) -> void:
	anim_time += delta
	_update_display()

func _seed_profile(seed_val: int) -> Dictionary:
	if gender_option.selected == 1:
		return NpcBridge.generate_female_profile(seed_val)
	return NpcBridge.generate_profile(seed_val)

func _on_seed_changed(val: float) -> void:
	saved_faces.clear()
	current_profile = _seed_profile(int(val))
	if current_profile.is_empty():
		current_profile = NpcBridge.create_default_profile(1, int(val))

	if current_profile.has("anatomy"):
		var a = current_profile["anatomy"]
		height_slider.set_value_no_signal(a.get("height", 0.5))
		torso_ratio_slider.set_value_no_signal(a.get("torso_ratio", 0.5))
		mass_slider.set_value_no_signal(a.get("body_mass", 0.5))
		musc_slider.set_value_no_signal(a.get("muscularity", 0.5))
		post_slider.set_value_no_signal(a.get("posture", 0.0))

	if current_profile.has("geometry_override"):
		var ovr = current_profile["geometry_override"]
		chest_slider.set_value_no_signal(ovr.get("chest_curve", 0))
		gender_option.select(1 if ovr.get("chest_curve", 0) > 0 else 0)
	else:
		chest_slider.set_value_no_signal(0)
		gender_option.select(0)

	_sync_face()
	preset_option.select(0) # Custom
	_update_display()

func _on_gender_changed(idx: int) -> void:
	if not current_profile.has("appearance"):
		return
	var preset := _seed_profile(int(seed_spin.value))
	saved_faces[1 - idx] = current_profile.appearance
	current_profile.generation = preset.generation
	current_profile.appearance = saved_faces.get(idx, preset.appearance)
	chest_slider.set_value_no_signal(2.0 if idx == 1 else 0.0)
	_sync_face()
	_update_params()

func _on_preset_changed(idx: int) -> void:
	match idx:
		1: # Slim
			mass_slider.set_value_no_signal(0.2)
			musc_slider.set_value_no_signal(0.2)
		2: # Average
			mass_slider.set_value_no_signal(0.5)
			musc_slider.set_value_no_signal(0.5)
		3: # Heavy
			mass_slider.set_value_no_signal(0.85)
			musc_slider.set_value_no_signal(0.35)
		4: # Muscular
			mass_slider.set_value_no_signal(0.45)
			musc_slider.set_value_no_signal(0.85)
	if idx > 0:
		_update_params()

func _update_params() -> void:
	if !current_profile.has("anatomy"):
		current_profile["anatomy"] = {}
	var a = current_profile["anatomy"]
	a["height"] = height_slider.value
	a["torso_ratio"] = torso_ratio_slider.value
	a["body_mass"] = mass_slider.value
	a["muscularity"] = musc_slider.value
	a["posture"] = post_slider.value

	if !current_profile.has("geometry_override"):
		current_profile["geometry_override"] = {}
	var ovr = current_profile["geometry_override"]
	ovr["chest_curve"] = int(chest_slider.value)

	var female := gender_option.selected == 1
	ovr["shoulder_w"] = -1 if female else 0
	ovr["waist_w"] = -1 if female else 0
	ovr["hips_w"] = 1 if female else 0

	_update_display()

func _update_display() -> void:
	var age := int(age_spin.value)
	current_profile["age_years"] = age
	age_stage.text = "Toddler" if age < 5 else "Child" if age < 13 else "Teen" if age < 18 else "Adult" if age < 60 else "Elder"
	current_profile["equipment"] = {
		"shirt": shirt_box.selected,
		"pants": pants_box.selected,
		"armor": armor_box.selected,
		"boots": boots_box.selected,
	}
	var colors: Dictionary = $RightTabs/Equipment/Livery.palette()
	if not colors.is_empty():
		current_profile.equipment.livery = colors
	if !current_profile.has("physical"):
		current_profile["physical"] = {}
	var amps := []
	if amp_arm_box.button_pressed:
		amps.append(2) # LeftArm
		amps.append(4) # LeftHand
	if amp_leg_box.button_pressed:
		amps.append(6) # LeftLeg
		amps.append(8) # LeftFoot
	current_profile["physical"]["amputations"] = amps

	var img = NpcBridge.render_profile_image(
		current_profile,
		anim_option.selected,
		dir_option.selected,
		anim_time
	)

	if img == null:
		return
	if _active_texture == null:
		_active_texture = ImageTexture.create_from_image(img)
		sprite.texture = _active_texture
		portrait_crop.atlas = _active_texture
	else:
		_active_texture.update(img)
	portrait_crop.region = Rect2(7, clampi(img.get_used_rect().position.y - 1, 0, 32), 19, 16)

const FACE_OPTIONS := {
	"Cut": ["Bald", "Crop", "Bob", "Long", "Curls", "Bun", "Ponytail", "Twin braids"],
	"Fringe": ["Open", "Swept", "Straight", "Parted"],
	"Beard": ["Clean", "Moustache", "Full beard"],
	"eye_shape": ["Round", "Wide", "Tall"],
	"eye_spacing": ["Close", "Spaced"],
	"nose_shape": ["Small", "Defined"],
	"mouth_shape": ["Small", "Wide"],
	"expression": ["Neutral", "Happy", "Sad", "Angry", "In pain", "Surprised"],
}
var face_fields := {}
var portrait := TextureRect.new()
var portrait_crop := AtlasTexture.new()

func _setup_face() -> void:
	var scroll := ScrollContainer.new()
	scroll.name = "Face & Hair"
	$RightTabs.add_child(scroll)
	scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	var panel := VBoxContainer.new()
	panel.name = "Content"
	scroll.add_child(panel)
	panel.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	panel.add_theme_constant_override("separation", 9)
	var title := Label.new()
	title.text = "Face & hair"
	title.add_theme_font_size_override("font_size", 21)
	panel.add_child(title)
	portrait.size_flags_horizontal = Control.SIZE_SHRINK_CENTER
	portrait.custom_minimum_size = Vector2(280, 220)
	portrait.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	portrait.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	portrait.texture = portrait_crop
	panel.add_child(portrait)
	for key in FACE_OPTIONS.keys() + ["hair_color", "eye_color", "skin_color"]:
		var row := HBoxContainer.new()
		panel.add_child(row)
		var label := Label.new()
		label.text = key.capitalize()
		label.custom_minimum_size.x = 120
		row.add_child(label)
		if key in FACE_OPTIONS:
			var menu := OptionButton.new()
			for option in FACE_OPTIONS[key]:
				menu.add_item(option)
			menu.item_selected.connect(_apply_face)
			face_fields[key] = menu
		else:
			var picker := ColorPickerButton.new()
			picker.edit_alpha = false
			picker.color_changed.connect(_apply_face)
			face_fields[key] = picker
		face_fields[key].size_flags_horizontal = Control.SIZE_EXPAND_FILL
		row.add_child(face_fields[key])
	var reset := Button.new()
	reset.name = "Reset"
	reset.text = "Restore face from seed"
	reset.pressed.connect(func():
		var original := _seed_profile(int(seed_spin.value))
		if original.has("appearance"):
			current_profile.appearance = original.appearance
			_sync_face()
			_update_display())
	panel.add_child(reset)

func _sync_face() -> void:
	if not current_profile.has("appearance"):
		return
	var a: Dictionary = current_profile.appearance
	var cuts: OptionButton = face_fields.Cut
	cuts.clear()
	for label in FACE_OPTIONS.Cut:
		cuts.add_item(label)
	if current_profile.generation.generator_version == 4:
		for label in ["Long waves", "Crown braid", "Single plait", "Pearl fillet"]:
			cuts.add_item(label)
	cuts.select(a.hair_style % cuts.item_count)
	var details := int(a.hair_style / cuts.item_count)
	face_fields.Fringe.select(details % 4)
	face_fields.Beard.select(details >> 2)
	face_fields.Fringe.disabled = face_fields.Cut.selected == 0
	for key in face_fields:
		if key in a:
			if key in FACE_OPTIONS:
				face_fields[key].select(a[key] - int(key == "eye_spacing"))
			else:
				face_fields[key].color = a[key]

func _apply_face(_value) -> void:
	if not current_profile.has("appearance"):
		return
	var a: Dictionary = current_profile.appearance
	face_fields.Fringe.disabled = face_fields.Cut.selected == 0
	if face_fields.Fringe.disabled:
		face_fields.Fringe.select(0)
	a.hair_style = face_fields.Cut.selected + face_fields.Cut.item_count * (face_fields.Fringe.selected + 4 * face_fields.Beard.selected)
	for key in face_fields:
		if key in a:
			if key in FACE_OPTIONS:
				a[key] = face_fields[key].selected + int(key == "eye_spacing")
			else:
				a[key] = face_fields[key].color
	_update_display()
