extends Node2D

var text: String = ""
var color: Color = Color.WHITE
var velocity_y: float = -80.0
var life: float = 1.0
var max_life: float = 1.0

func _process(delta: float) -> void:
	position.y += velocity_y * delta
	life -= delta * 1.5
	if life <= 0.0:
		queue_free()
		return
	queue_redraw()

func _draw() -> void:
	var alpha = clampf(life / max_life, 0.0, 1.0)
	var font = ThemeDB.fallback_font
	var font_size = int(16.0 + (1.0 - life / max_life) * 10.0)
	var draw_color = Color(color.r, color.g, color.b, alpha)
	draw_string(font, Vector2(0, 0), text, HORIZONTAL_ALIGNMENT_CENTER, -1, font_size, draw_color)
