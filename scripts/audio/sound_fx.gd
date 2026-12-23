extends Node
## Lightweight procedural sound effect synthesizer (zero external audio files required).
## Runs natively on macOS, Windows, and Linux via Godot 4 AudioStreamGenerator.

const MIX_RATE := 22050.0


func play_tone(freq_start: float, freq_end: float, duration: float, volume_db: float = -10.0, square_mix: float = 0.25) -> void:
	var player := AudioStreamPlayer.new()
	var stream := AudioStreamGenerator.new()
	stream.mix_rate = MIX_RATE
	stream.buffer_length = maxf(duration + 0.08, 0.15)
	player.stream = stream
	player.volume_db = volume_db
	add_child(player)
	player.play()

	var playback := player.get_stream_playback() as AudioStreamGeneratorPlayback
	if playback == null:
		player.queue_free()
		return

	var total_frames := int(MIX_RATE * duration)
	var phase := 0.0
	for i in range(total_frames):
		var t := float(i) / maxf(float(total_frames), 1.0)
		var freq := lerpf(freq_start, freq_end, t)
		phase += TAU * freq / MIX_RATE
		var sine_val := sin(phase)
		var sq_val := 1.0 if sine_val >= 0.0 else -1.0
		var env := sin(t * PI)
		var sample := lerpf(sine_val, sq_val, square_mix) * env * 0.45
		playback.push_frame(Vector2(sample, sample))

	get_tree().create_timer(duration + 0.12).timeout.connect(player.queue_free)


func play_vw_horn() -> void:
	play_tone(415.0, 410.0, 0.18, -8.0, 0.55)
	get_tree().create_timer(0.11).timeout.connect(func() -> void:
		play_tone(520.0, 515.0, 0.20, -9.0, 0.50)
	)


func play_pickup_chime() -> void:
	play_tone(523.25, 659.25, 0.12, -8.0, 0.15)
	get_tree().create_timer(0.09).timeout.connect(func() -> void:
		play_tone(783.99, 1046.5, 0.20, -8.0, 0.15)
	)


func play_cash_register() -> void:
	play_tone(880.0, 1320.0, 0.10, -8.0, 0.2)
	get_tree().create_timer(0.08).timeout.connect(func() -> void:
		play_tone(1320.0, 1760.0, 0.22, -7.0, 0.1)
	)


func play_hoa_chirp() -> void:
	play_tone(720.0, 980.0, 0.14, -10.0, 0.45)


func play_respray_whoosh() -> void:
	play_tone(320.0, 880.0, 0.32, -8.0, 0.2)


func play_donut_drop() -> void:
	play_tone(380.0, 210.0, 0.14, -9.0, 0.25)
