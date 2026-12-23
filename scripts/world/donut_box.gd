extends Node3D
class_name DonutBoxDistraction
## Non-violent estate sale gadget: a fresh box of glazed donuts that irresistibly
## lures nearby HOA security golf carts and guards for 10 seconds.

@export var lifetime_seconds: float = 10.5
@export var lure_radius: float = 24.0

var _elapsed: float = 0.0


func _ready() -> void:
	add_to_group("donut_distractions")
	add_child(MeshFactory.build_donut_box())
	SoundFX.play_donut_drop()


func _process(delta: float) -> void:
	_elapsed += delta
	rotation.y += delta * 0.6
	if _elapsed >= lifetime_seconds:
		queue_free()
