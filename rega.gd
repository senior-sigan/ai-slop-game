extends Node2D

signal closed
signal missed

const PHRASES: Array[String] = [
	"РЕГА ОТКРЫТА!", "ЗАКРОЙ МЕНЯ!", "САНЯЯЯ!", "ААААА!",
	"БЛИНБ!", "РЕГА!!!", "ПОМОГИТЕ!", "ОНА ОТКРЫТА!",
	"НЕ УСПЕЕШЬ!", "Я РЕГА!", "ЗАКРОЙ!", "OPEN REG",
	"РЕГААА!", "САНЯ ГДЕ?!", "АААААААА!", "БЫСТРЕЕ!",
	"РЕГА x999", "НЕ ЗАКРОЕШЬ!", "КАРАУЛ!", "РЕГА LIVE"
]

const COLORS = [
	{ "bg": Color("#ff2222"), "border": Color("#ff6644"), "text": Color.WHITE },
	{ "bg": Color("#ff6600"), "border": Color("#ffaa33"), "text": Color.WHITE },
	{ "bg": Color("#cc00ff"), "border": Color("#ee66ff"), "text": Color.WHITE },
	{ "bg": Color("#ff0066"), "border": Color("#ff4499"), "text": Color.WHITE },
	{ "bg": Color("#ff4400"), "border": Color("#ff7733"), "text": Color("#ffffee") },
]

var rega_width: float = 160.0
var rega_height: float = 90.0
var life: float = 3.0
var max_life: float = 3.0
var phrase: String = ""
var color_bg: Color = Color.RED
var color_border: Color = Color.ORANGE
var color_text: Color = Color.WHITE
var current_scale: float = 0.0
var rotation_amount: float = 0.0
var shake_offset: Vector2 = Vector2.ZERO
var is_dead: bool = false
var close_anim: float = 0.0
var base_position: Vector2 = Vector2.ZERO
var font_pixel: Font = null
var font_body: Font = null


func init_rega(screen_size: Vector2, difficulty: float) -> void:
	font_pixel = _load_font("res://fonts/PressStart2P-Regular.ttf")
	font_body = _load_font("res://fonts/RussoOne-Regular.ttf")

	rega_width = randf_range(120.0, 200.0)
	rega_height = randf_range(70.0, 110.0)

	var x = randf_range(rega_width / 2.0 + 20.0, screen_size.x - rega_width / 2.0 - 20.0)
	var y = randf_range(rega_height / 2.0 + 60.0, screen_size.y - rega_height / 2.0 - 40.0)
	position = Vector2(x, y)
	base_position = position

	life = clampf(3.0 + randf() * 2.0 - difficulty * 0.2, 1.2, 5.0)
	max_life = life

	phrase = PHRASES[randi() % PHRASES.size()]

	var color_set = COLORS[randi() % COLORS.size()]
	color_bg = color_set["bg"]
	color_border = color_set["border"]
	color_text = color_set["text"]

	rotation_amount = randf_range(-0.05, 0.05)

	var shape = RectangleShape2D.new()
	shape.size = Vector2(rega_width, rega_height)
	$ClickArea/CollisionShape.shape = shape

	$ClickArea.input_event.connect(_on_click_area_input_event)


func _process(delta: float) -> void:
	if is_dead:
		close_anim += delta * 5.0
		current_scale = maxf(0.0, 1.0 - close_anim)
		if close_anim >= 1.0:
			queue_free()
			return
		queue_redraw()
		return

	# Scale in animation
	current_scale = minf(1.0, current_scale + delta * 6.0)

	# Decrease life
	life -= delta

	# Urgency
	var urgency = 1.0 - (life / max_life)
	if urgency > 0.7:
		shake_offset = Vector2(randf_range(-1.0, 1.0), randf_range(-1.0, 1.0)) * urgency * 8.0
	else:
		shake_offset = Vector2.ZERO

	# Apply shake to position
	position = base_position + shake_offset

	# Check death
	if life <= 0.0:
		missed.emit()
		queue_free()
		return

	queue_redraw()


func _draw() -> void:
	if current_scale <= 0.0:
		return

	draw_set_transform(Vector2.ZERO, rotation_amount, Vector2(current_scale, current_scale))

	var x0 = -rega_width / 2.0
	var y0 = -rega_height / 2.0
	var title_font = font_pixel if font_pixel else ThemeDB.fallback_font
	var body_font = font_body if font_body else ThemeDB.fallback_font

	# Window body
	draw_rect(Rect2(x0, y0, rega_width, rega_height), color_bg)

	# Window border
	draw_rect(Rect2(x0, y0, rega_width, rega_height), color_border, false, 2.0)

	# Title bar
	draw_rect(Rect2(x0, y0, rega_width, 24.0), color_border)

	# Close button background
	var btn_size = 18.0
	var btn_margin = 3.0
	var btn_x = x0 + rega_width - btn_size - btn_margin
	var btn_y = y0 + btn_margin
	draw_rect(Rect2(btn_x, btn_y, btn_size, btn_size), Color("#cc0000"))

	# Close button X
	var x_margin = 4.0
	draw_line(
		Vector2(btn_x + x_margin, btn_y + x_margin),
		Vector2(btn_x + btn_size - x_margin, btn_y + btn_size - x_margin),
		Color.WHITE, 2.0
	)
	draw_line(
		Vector2(btn_x + btn_size - x_margin, btn_y + x_margin),
		Vector2(btn_x + x_margin, btn_y + btn_size - x_margin),
		Color.WHITE, 2.0
	)

	# Title text
	draw_string(title_font, Vector2(x0 + 6.0, y0 + 16.0), "rega.exe", HORIZONTAL_ALIGNMENT_LEFT, -1, 7, Color.WHITE)

	# Phrase text (centered in body area below title bar)
	var body_center_y = y0 + 24.0 + (rega_height - 24.0 - 12.0) / 2.0 + 5.0
	draw_string(body_font, Vector2(x0 + 4.0, body_center_y), phrase, HORIZONTAL_ALIGNMENT_CENTER, int(rega_width - 8.0), 13, color_text)

	# Life bar background
	var bar_height = 6.0
	var bar_margin = 6.0
	var bar_y = y0 + rega_height - bar_height - bar_margin
	var bar_width = rega_width - bar_margin * 2.0
	draw_rect(Rect2(x0 + bar_margin, bar_y, bar_width, bar_height), Color(0.0, 0.0, 0.0, 0.5))

	# Life bar fill
	var life_ratio = life / max_life
	var bar_color: Color
	if life_ratio > 0.5:
		bar_color = Color.GREEN
	elif life_ratio > 0.25:
		bar_color = Color.YELLOW
	else:
		bar_color = Color.RED
	draw_rect(Rect2(x0 + bar_margin, bar_y, bar_width * life_ratio, bar_height), bar_color)

	# Flashing border when urgent
	var urgency = 1.0 - (life / max_life)
	if urgency > 0.7 and sin(Time.get_ticks_msec() * 0.02) > 0.0:
		draw_rect(Rect2(x0 - 2.0, y0 - 2.0, rega_width + 4.0, rega_height + 4.0), Color.WHITE, false, 2.0)


func _load_font(path: String) -> Font:
	var font = FontFile.new()
	font.data = FileAccess.get_file_as_bytes(path)
	return font


func _on_click_area_input_event(_viewport: Node, event: InputEvent, _shape_idx: int) -> void:
	if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		if not is_dead:
			is_dead = true
			closed.emit()
			get_viewport().set_input_as_handled()
