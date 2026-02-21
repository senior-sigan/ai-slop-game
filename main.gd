extends Node2D

var rega_scene: PackedScene = preload("res://rega.tscn")
var floating_text_script: Script = preload("res://floating_text.gd")

# Fonts
var font_pixel: Font
var font_body: Font

# Game state
var score: int = 0
var combo: int = 0
var lives: int = 3
var game_state: String = "start"  # "start", "playing", "game_over"
var spawn_timer: float = 0.0
var difficulty: float = 1.0
var game_time: float = 0.0
var screen_flash_alpha: float = 0.0
var screen_flash_color: Color = Color.WHITE
var shake_amount: float = 0.0

# Particles
var bg_particles: Array[Dictionary] = []
var effect_particles: Array[Dictionary] = []

# Node references
var rega_container: Node2D
var effects_container: Node2D
var ui_layer: CanvasLayer
var score_num_label: Label
var lives_label: Label
var combo_label: Label
var timer_bar: ColorRect
var start_screen: Control
var game_over_screen: Control
var final_score_label: Label


func _ready() -> void:
	RenderingServer.set_default_clear_color(Color("#0a0a0f"))

	# Load fonts
	font_pixel = _load_font("res://fonts/PressStart2P-Regular.ttf")
	font_body = _load_font("res://fonts/RussoOne-Regular.ttf")

	# Rega container
	rega_container = Node2D.new()
	rega_container.name = "RegaContainer"
	add_child(rega_container)

	# Effects container
	effects_container = Node2D.new()
	effects_container.name = "EffectsContainer"
	add_child(effects_container)

	# Init background particles
	var vp_size := get_viewport_rect().size
	for i in 50:
		bg_particles.append({
			"pos": Vector2(randf() * vp_size.x, randf() * vp_size.y),
			"size": randf_range(0.5, 2.5),
			"speed": randf_range(10.0, 25.0),
			"alpha": randf_range(0.1, 0.4)
		})

	# UI Layer
	ui_layer = CanvasLayer.new()
	ui_layer.name = "UILayer"
	ui_layer.layer = 10
	add_child(ui_layer)

	_create_hud()
	_create_start_screen()
	_create_game_over_screen()
	_set_hud_visible(false)


func _set_hud_visible(vis: bool) -> void:
	score_num_label.get_parent().visible = vis
	lives_label.visible = vis
	combo_label.visible = vis
	timer_bar.visible = vis


func _create_hud() -> void:
	# Score display - top center (use anchor offsets for centering)
	var score_container = VBoxContainer.new()
	score_container.name = "ScoreContainer"
	score_container.anchor_left = 0.5
	score_container.anchor_right = 0.5
	score_container.anchor_top = 0.0
	score_container.anchor_bottom = 0.0
	score_container.offset_left = -100
	score_container.offset_right = 100
	score_container.offset_top = 15
	score_container.offset_bottom = 75
	score_container.alignment = BoxContainer.ALIGNMENT_CENTER
	ui_layer.add_child(score_container)

	var score_title = Label.new()
	score_title.text = "РЕГИ ЗАКРЫТЫ"
	score_title.add_theme_font_override("font", font_pixel)
	score_title.add_theme_font_size_override("font_size", 10)
	score_title.add_theme_color_override("font_color", Color("#ff3333"))
	score_title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	score_container.add_child(score_title)

	score_num_label = Label.new()
	score_num_label.text = "0"
	score_num_label.add_theme_font_override("font", font_pixel)
	score_num_label.add_theme_font_size_override("font_size", 28)
	score_num_label.add_theme_color_override("font_color", Color("#ff3333"))
	score_num_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	score_container.add_child(score_num_label)

	# Lives display - top right
	lives_label = Label.new()
	lives_label.name = "LivesLabel"
	lives_label.text = "❤️❤️❤️"
	lives_label.add_theme_font_size_override("font_size", 28)
	lives_label.anchor_left = 1.0
	lives_label.anchor_right = 1.0
	lives_label.anchor_top = 0.0
	lives_label.anchor_bottom = 0.0
	lives_label.offset_left = -140
	lives_label.offset_right = -20
	lives_label.offset_top = 20
	lives_label.offset_bottom = 60
	lives_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	ui_layer.add_child(lives_label)

	# Combo display - top left
	combo_label = Label.new()
	combo_label.name = "ComboLabel"
	combo_label.text = ""
	combo_label.add_theme_font_override("font", font_pixel)
	combo_label.add_theme_font_size_override("font_size", 12)
	combo_label.add_theme_color_override("font_color", Color("#ffcc00"))
	combo_label.position = Vector2(20, 20)
	combo_label.size = Vector2(200, 30)
	combo_label.visible = false
	ui_layer.add_child(combo_label)

	# Timer bar - bottom
	timer_bar = ColorRect.new()
	timer_bar.name = "TimerBar"
	timer_bar.color = Color("#ff3333")
	timer_bar.anchor_left = 0.0
	timer_bar.anchor_right = 1.0
	timer_bar.anchor_top = 1.0
	timer_bar.anchor_bottom = 1.0
	timer_bar.offset_left = 0
	timer_bar.offset_right = 0
	timer_bar.offset_top = -6
	timer_bar.offset_bottom = 0
	ui_layer.add_child(timer_bar)


func _create_start_screen() -> void:
	start_screen = Control.new()
	start_screen.name = "StartScreen"
	start_screen.set_anchors_preset(Control.PRESET_FULL_RECT)
	ui_layer.add_child(start_screen)

	# Dark background
	var bg = ColorRect.new()
	bg.color = Color(0.1, 0.04, 0.04, 0.95)
	bg.set_anchors_preset(Control.PRESET_FULL_RECT)
	start_screen.add_child(bg)

	# Center container
	var vbox = VBoxContainer.new()
	vbox.alignment = BoxContainer.ALIGNMENT_CENTER
	vbox.anchor_left = 0.5
	vbox.anchor_right = 0.5
	vbox.anchor_top = 0.5
	vbox.anchor_bottom = 0.5
	vbox.offset_left = -200
	vbox.offset_right = 200
	vbox.offset_top = -180
	vbox.offset_bottom = 180
	vbox.grow_horizontal = Control.GROW_DIRECTION_BOTH
	vbox.grow_vertical = Control.GROW_DIRECTION_BOTH
	start_screen.add_child(vbox)

	var title = Label.new()
	title.text = "ЗАКРОЙ\nРЕГУ! 🔥"
	title.add_theme_font_override("font", font_pixel)
	title.add_theme_font_size_override("font_size", 36)
	title.add_theme_color_override("font_color", Color("#ff3333"))
	title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	vbox.add_child(title)

	var spacer1 = Control.new()
	spacer1.custom_minimum_size = Vector2(0, 20)
	vbox.add_child(spacer1)

	var subtitle = Label.new()
	subtitle.text = "Реги открываются! Кликай по ним, чтобы закрыть!\nНе дай регам заполнить экран!"
	subtitle.add_theme_font_override("font", font_body)
	subtitle.add_theme_font_size_override("font_size", 16)
	subtitle.add_theme_color_override("font_color", Color("#ff9966"))
	subtitle.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	subtitle.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	vbox.add_child(subtitle)

	var spacer2 = Control.new()
	spacer2.custom_minimum_size = Vector2(0, 15)
	vbox.add_child(spacer2)

	var howto = Label.new()
	howto.text = "🖱️ КЛИК = ЗАКРЫТЬ РЕГУ\n❌ ПРОПУСТИЛ = ПОТЕРЯЛ ЖИЗНЬ\n🔥 КОМБО = БОЛЬШЕ ОЧКОВ"
	howto.add_theme_font_override("font", font_pixel)
	howto.add_theme_font_size_override("font_size", 8)
	howto.add_theme_color_override("font_color", Color("#888888"))
	howto.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	vbox.add_child(howto)

	var spacer = Control.new()
	spacer.custom_minimum_size = Vector2(0, 20)
	vbox.add_child(spacer)

	var start_btn = Button.new()
	start_btn.text = "ЗАКРЫВАТЬ!"
	start_btn.add_theme_font_override("font", font_pixel)
	start_btn.add_theme_font_size_override("font_size", 14)
	start_btn.add_theme_color_override("font_color", Color.WHITE)
	start_btn.custom_minimum_size = Vector2(250, 50)
	start_btn.add_theme_stylebox_override("normal", _make_button_style(Color("#ff3333")))
	start_btn.add_theme_stylebox_override("hover", _make_button_style(Color("#ff5555")))
	start_btn.add_theme_stylebox_override("pressed", _make_button_style(Color("#cc2222")))
	start_btn.pressed.connect(start_game)
	vbox.add_child(start_btn)


func _create_game_over_screen() -> void:
	game_over_screen = Control.new()
	game_over_screen.name = "GameOverScreen"
	game_over_screen.set_anchors_preset(Control.PRESET_FULL_RECT)
	game_over_screen.visible = false
	ui_layer.add_child(game_over_screen)

	# Dark background
	var bg = ColorRect.new()
	bg.color = Color(0.1, 0.04, 0.04, 0.95)
	bg.set_anchors_preset(Control.PRESET_FULL_RECT)
	game_over_screen.add_child(bg)

	# Center container
	var vbox = VBoxContainer.new()
	vbox.alignment = BoxContainer.ALIGNMENT_CENTER
	vbox.anchor_left = 0.5
	vbox.anchor_right = 0.5
	vbox.anchor_top = 0.5
	vbox.anchor_bottom = 0.5
	vbox.offset_left = -200
	vbox.offset_right = 200
	vbox.offset_top = -150
	vbox.offset_bottom = 150
	vbox.grow_horizontal = Control.GROW_DIRECTION_BOTH
	vbox.grow_vertical = Control.GROW_DIRECTION_BOTH
	game_over_screen.add_child(vbox)

	var title = Label.new()
	title.text = "РЕГА\nОТКРЫТА!"
	title.add_theme_font_override("font", font_pixel)
	title.add_theme_font_size_override("font_size", 28)
	title.add_theme_color_override("font_color", Color("#ff3333"))
	title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	vbox.add_child(title)

	final_score_label = Label.new()
	final_score_label.text = "0"
	final_score_label.add_theme_font_override("font", font_pixel)
	final_score_label.add_theme_font_size_override("font_size", 20)
	final_score_label.add_theme_color_override("font_color", Color("#ffcc00"))
	final_score_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	vbox.add_child(final_score_label)

	var team_name = Label.new()
	team_name.text = "САНЯ НАДО РЕГУ ЗАКРЫТЬ"
	team_name.add_theme_font_override("font", font_body)
	team_name.add_theme_font_size_override("font_size", 14)
	team_name.add_theme_color_override("font_color", Color("#ff6644"))
	team_name.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	team_name.modulate.a = 0.6
	vbox.add_child(team_name)

	var spacer = Control.new()
	spacer.custom_minimum_size = Vector2(0, 20)
	vbox.add_child(spacer)

	var restart_btn = Button.new()
	restart_btn.text = "ЕЩЁ РАЗ!"
	restart_btn.add_theme_font_override("font", font_pixel)
	restart_btn.add_theme_font_size_override("font_size", 14)
	restart_btn.add_theme_color_override("font_color", Color.WHITE)
	restart_btn.custom_minimum_size = Vector2(250, 50)
	restart_btn.add_theme_stylebox_override("normal", _make_button_style(Color("#ff3333")))
	restart_btn.add_theme_stylebox_override("hover", _make_button_style(Color("#ff5555")))
	restart_btn.add_theme_stylebox_override("pressed", _make_button_style(Color("#cc2222")))
	restart_btn.pressed.connect(start_game)
	vbox.add_child(restart_btn)


func _load_font(path: String) -> Font:
	var font = FontFile.new()
	font.data = FileAccess.get_file_as_bytes(path)
	return font


func _make_button_style(color: Color) -> StyleBoxFlat:
	var style = StyleBoxFlat.new()
	style.bg_color = color
	style.corner_radius_top_left = 4
	style.corner_radius_top_right = 4
	style.corner_radius_bottom_left = 4
	style.corner_radius_bottom_right = 4
	style.content_margin_left = 20
	style.content_margin_right = 20
	style.content_margin_top = 10
	style.content_margin_bottom = 10
	return style


func start_game() -> void:
	score = 0
	combo = 0
	lives = 3
	game_time = 0.0
	difficulty = 1.0
	spawn_timer = 0.0
	screen_flash_alpha = 0.0
	shake_amount = 0.0
	game_state = "playing"

	# Clear existing regas
	for child in rega_container.get_children():
		child.queue_free()
	for child in effects_container.get_children():
		child.queue_free()
	effect_particles.clear()

	update_score_display()
	update_lives_display()
	update_combo_display()

	start_screen.visible = false
	game_over_screen.visible = false
	_set_hud_visible(true)


func game_over() -> void:
	game_state = "game_over"
	game_over_screen.visible = true
	_set_hud_visible(false)
	final_score_label.text = "ЗАКРЫТО РЕГ: %d" % score


func _process(delta: float) -> void:
	var viewport_size = get_viewport_rect().size

	# Update background particles
	for p in bg_particles:
		p["pos"].y -= p["speed"] * delta
		if p["pos"].y < 0:
			p["pos"].y = viewport_size.y
			p["pos"].x = randf() * viewport_size.x

	# Update effect particles
	var i = effect_particles.size() - 1
	while i >= 0:
		var p = effect_particles[i]
		p["pos"] += p["vel"] * delta
		p["vel"].y += 400.0 * delta
		p["life"] -= delta
		if p["life"] <= 0.0:
			effect_particles.remove_at(i)
		i -= 1

	queue_redraw()

	if game_state != "playing":
		return

	game_time += delta
	difficulty = 1.0 + game_time / 15.0

	# Spawn timer
	spawn_timer += delta
	var interval = maxf(0.4, 2.0 - difficulty * 0.12)
	if spawn_timer >= interval:
		spawn_timer = 0.0
		spawn_rega()
		if difficulty > 3.0 and randf() < 0.3:
			spawn_rega()
		if difficulty > 6.0 and randf() < 0.2:
			spawn_rega()

	# Screen flash fade
	if screen_flash_alpha > 0.0:
		screen_flash_alpha = maxf(0.0, screen_flash_alpha - delta * 2.0)

	# Screen shake
	if shake_amount > 0.0:
		rega_container.position = Vector2(randf_range(-shake_amount, shake_amount), randf_range(-shake_amount, shake_amount))
		shake_amount = maxf(0.0, shake_amount - delta * 30.0)
	else:
		rega_container.position = Vector2.ZERO

	# Timer bar - adjust right offset to show difficulty
	var bar_pct = maxf(0.0, 100.0 - (difficulty - 1.0) * 8.0) / 100.0
	timer_bar.anchor_right = bar_pct


func spawn_rega() -> void:
	var rega = rega_scene.instantiate()
	rega_container.add_child(rega)
	rega.init_rega(get_viewport_rect().size, difficulty)
	rega.closed.connect(_on_rega_closed.bind(rega))
	rega.missed.connect(_on_rega_missed.bind(rega))


func _on_rega_closed(rega: Node) -> void:
	combo += 1
	var points = 10 * combo
	score += points
	update_score_display()
	update_combo_display()

	# Screen flash white
	screen_flash_alpha = 0.15
	screen_flash_color = Color.WHITE

	# Particle explosion
	spawn_particles(rega.global_position, 15, rega.color_bg)

	# Floating score text
	spawn_floating_text(rega.global_position, "+%d" % points, combo > 3)

	# Screen shake
	shake_amount = 4.0


func _on_rega_missed(rega: Node) -> void:
	lives -= 1
	combo = 0
	update_lives_display()
	update_combo_display()

	screen_flash_alpha = 0.3
	screen_flash_color = Color.RED

	spawn_particles(rega.global_position, 20, Color.RED)
	spawn_floating_text(rega.global_position, "ПРОПУЩЕНА!", false)

	if lives <= 0:
		game_over()


func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		if game_state == "playing":
			# Click on empty space - reset combo
			combo = 0
			update_combo_display()


func spawn_particles(pos: Vector2, count: int, color: Color) -> void:
	for i in count:
		var particle_life = 0.5 + randf() * 0.5
		effect_particles.append({
			"pos": Vector2(pos),
			"vel": Vector2(randf_range(-150, 150), randf_range(-150, 150)),
			"life": particle_life,
			"max_life": particle_life,
			"size": randf_range(2, 8),
			"color": color
		})


func spawn_floating_text(pos: Vector2, text: String, is_gold: bool) -> void:
	var ft = Node2D.new()
	ft.set_script(floating_text_script)
	ft.position = pos
	ft.set("text", text)
	ft.set("color", Color("#ffcc00") if is_gold else Color.WHITE)
	effects_container.add_child(ft)


func update_score_display() -> void:
	score_num_label.text = str(score)


func update_lives_display() -> void:
	var hearts = ""
	for j in maxi(0, lives):
		hearts += "❤️"
	lives_label.text = hearts


func update_combo_display() -> void:
	if combo > 1:
		combo_label.text = "COMBO x%d 🔥" % combo
		combo_label.visible = true
		combo_label.add_theme_font_size_override("font_size", mini(20, 11 + combo))
	else:
		combo_label.visible = false


func _draw() -> void:
	# Draw background particles
	for p in bg_particles:
		var col = Color(1.0, 0.2, 0.2, p["alpha"])
		draw_circle(p["pos"], p["size"], col)

	# Draw effect particles
	for p in effect_particles:
		var alpha = p["life"] / p["max_life"]
		var col = Color(p["color"].r, p["color"].g, p["color"].b, alpha)
		var s = p["size"]
		draw_rect(Rect2(p["pos"].x - s / 2.0, p["pos"].y - s / 2.0, s, s), col)

	# Draw screen flash
	if screen_flash_alpha > 0.0:
		var viewport_size = get_viewport_rect().size
		var flash_col = Color(screen_flash_color.r, screen_flash_color.g, screen_flash_color.b, screen_flash_alpha)
		draw_rect(Rect2(0, 0, viewport_size.x, viewport_size.y), flash_col)
