extends Node
## Non-violent 1-5 Star "Polite Heat" citation & comedic HOA pursuit system.

signal polite_heat_changed(stars: int, responder_label: String)
signal citation_progress_changed(progress: float)
signal pappy_cited(fine_amount: int)
signal heat_cleared_at_pay_n_patina()
signal shoutout_triggered(speaker: String, line: String)

const MAX_STARS := 5
const CITATION_FINE_DOLLARS := 150

const STAR_RESPONDERS: Dictionary = {
	0: "All Clear — Respectable Senior Citizen",
	1: "Clipboard Estate Sale Monitor",
	2: "Flea Market Segway Patrol",
	3: "Gated-Community HOA Golf Cart Roadblock",
	4: "Municipal Parking Enforcement & Tow Trucks",
	5: "The Heritage Preservation Task Force Helicopter",
}

var current_stars: int = 0
var cooldown_timer: float = 0.0
var seconds_per_star_decay: float = 28.0
var citation_progress: float = 0.0
var _citation_active_this_frame: bool = false


func _process(delta: float) -> void:
	if current_stars > 0:
		if not _citation_active_this_frame:
			citation_progress = maxf(citation_progress - delta * 0.35, 0.0)
			citation_progress_changed.emit(citation_progress)
			cooldown_timer += delta
			if cooldown_timer >= seconds_per_star_decay:
				cooldown_timer = 0.0
				set_heat(current_stars - 1)
	else:
		if citation_progress > 0.0:
			citation_progress = 0.0
			citation_progress_changed.emit(0.0)
	_citation_active_this_frame = false


func add_etiquette_violation(stars_added: int = 1, reason: String = "Cut the early-bird estate sale line") -> void:
	cooldown_timer = 0.0
	var next_stars := clampi(current_stars + stars_added, 0, MAX_STARS)
	if next_stars > current_stars:
		SoundFX.play_hoa_chirp()
	set_heat(next_stars)
	shoutout_triggered.emit("HOA Dispatch", "%s (+%d★ Polite Heat!)" % [reason, stars_added])


func add_citation_pressure(amount: float) -> void:
	if current_stars <= 0:
		return
	_citation_active_this_frame = true
	cooldown_timer = 0.0
	citation_progress = clampf(citation_progress + amount, 0.0, 1.0)
	citation_progress_changed.emit(citation_progress)
	if citation_progress >= 1.0:
		issue_hoa_citation()


func attempt_dad_charm_talkdown(dad_charm_level: int) -> bool:
	if current_stars > 0 and current_stars <= (1 + dad_charm_level):
		set_heat(0)
		citation_progress = 0.0
		citation_progress_changed.emit(0.0)
		shoutout_triggered.emit("Pappy (Dad Charm)", "Now hold on, neighbor—I was just checking the dovetail joinery! Have a good one!")
		SoundFX.play_pickup_chime()
		return true
	shoutout_triggered.emit("HOA Guard", "Nice try, sir! Upgrade your Dad Charm at Pappy's Shop first!")
	return false


func visit_pay_n_patina() -> void:
	current_stars = 0
	cooldown_timer = 0.0
	citation_progress = 0.0
	citation_progress_changed.emit(0.0)
	polite_heat_changed.emit(0, STAR_RESPONDERS[0])
	heat_cleared_at_pay_n_patina.emit()
	SoundFX.play_respray_whoosh()


func issue_hoa_citation() -> void:
	current_stars = 0
	cooldown_timer = 0.0
	citation_progress = 0.0
	citation_progress_changed.emit(0.0)
	polite_heat_changed.emit(0, STAR_RESPONDERS[0])
	pappy_cited.emit(CITATION_FINE_DOLLARS)


func set_heat(stars: int) -> void:
	current_stars = clampi(stars, 0, MAX_STARS)
	polite_heat_changed.emit(current_stars, STAR_RESPONDERS[current_stars])


func broadcast_shoutout(speaker: String, line: String) -> void:
	shoutout_triggered.emit(speaker, line)
