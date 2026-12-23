extends Node
## Non-violent 1-5 Star "Polite Heat" citation & comedic HOA pursuit system.

signal polite_heat_changed(stars: int, ResponderLabel: String)
signal pappy_cited(fine_amount: int)
signal heat_cleared_at_pay_n_patina()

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
var seconds_per_star_decay: float = 20.0


func _process(delta: float) -> void:
	if current_stars > 0:
		cooldown_timer += delta
		if cooldown_timer >= seconds_per_star_decay:
			cooldown_timer = 0.0
			set_heat(current_stars - 1)


func add_etiquette_violation(stars_added: int = 1, reason: String = "Cut the early-bird estate sale line") -> void:
	cooldown_timer = 0.0
	var next_stars := clampi(current_stars + stars_added, 0, MAX_STARS)
	print("[Polite Heat] Violation: %s -> %d Star(s)" % [reason, next_stars])
	set_heat(next_stars)


func attempt_dad_charm_talkdown(dad_charm_level: int) -> bool:
	# Pappy can talk his way out of 1-2 star HOA citations with sheer dad charm.
	if current_stars > 0 and current_stars <= 2 and dad_charm_level >= current_stars:
		set_heat(0)
		return true
	return false


func visit_pay_n_patina() -> void:
	current_stars = 0
	cooldown_timer = 0.0
	polite_heat_changed.emit(0, STAR_RESPONDERS[0])
	heat_cleared_at_pay_n_patina.emit()


func issue_hoa_citation() -> void:
	current_stars = 0
	cooldown_timer = 0.0
	polite_heat_changed.emit(0, STAR_RESPONDERS[0])
	pappy_cited.emit(CITATION_FINE_DOLLARS)


func set_heat(stars: int) -> void:
	current_stars = clampi(stars, 0, MAX_STARS)
	polite_heat_changed.emit(current_stars, STAR_RESPONDERS[current_stars])
