extends VBoxContainer

# Palette values are shared by any number of equipment dictionaries.
const HOUSES := {
	"Ember Crown": ["a42637", "ffce63", "657694", 1, 3],
	"Frostwatch": ["264d96", "e4f6ff", "7793ad", 3, 2],
	"Thornvale": ["17604b", "efd280", "98744f", 2, 1],
	"Violet Keep": ["62377d", "ffd291", "544a68", 0, 2],
}
var house := OptionButton.new()
var pattern := OptionButton.new()
var badge := OptionButton.new()
var apply_to := OptionButton.new()
var dyes: Array[ColorPickerButton] = []

func _row(title: String, field: Control) -> void:
	var row := HBoxContainer.new()
	add_child(row)
	var label := Label.new()
	label.text = title
	label.custom_minimum_size.x = 105
	row.add_child(label)
	field.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	row.add_child(field)

func _ready() -> void:
	add_theme_constant_override("separation", 12)
	var heading := Label.new()
	heading.text = "Kingdom livery"
	heading.add_theme_font_size_override("font_size", 21)
	add_child(heading)
	move_child(heading, 0)
	house.add_item("Original colors")
	for kingdom in HOUSES:
		house.add_item(kingdom)
	house.add_item("Custom")
	_row("Kingdom", house)
	for label in ["Shirt & armor", "Shirt only", "Armor only"]:
		apply_to.add_item(label)
	_row("Apply to", apply_to)
	for label in ["Cloth", "Trim", "Metal"]:
		var dye := ColorPickerButton.new()
		dye.edit_alpha = false
		dyes.append(dye)
		_row(label, dye)
		dye.color_changed.connect(_custom)
	for label in ["Plain", "Halved", "Quartered", "Chevron"]:
		pattern.add_item(label)
	for label in ["None", "Cross", "Diamond", "Crown"]:
		badge.add_item(label)
	_row("Pattern", pattern)
	_row("Badge", badge)
	_select_house(1)
	house.select(0)
	house.item_selected.connect(_select_house)
	pattern.item_selected.connect(_custom)
	badge.item_selected.connect(_custom)

func _custom(_value) -> void:
	house.select(house.item_count - 1)

func _select_house(index: int) -> void:
	if index == 0 or index > HOUSES.size():
		return
	var values: Array = HOUSES[house.get_item_text(index)]
	for i in dyes.size():
		dyes[i].color = Color(values[i])
	pattern.select(values[3])
	badge.select(values[4])

func palette() -> Dictionary:
	if house.selected == 0:
		return {}
	return {
		"shirt": apply_to.selected != 2, "armor": apply_to.selected != 1,
		"cloth": dyes[0].color, "trim": dyes[1].color, "metal": dyes[2].color,
		"pattern": pattern.selected, "badge": badge.selected,
	}
