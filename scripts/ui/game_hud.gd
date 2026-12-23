extends CanvasLayer
class_name GameHUD
## GTA-inspired HUD, Title Screen Overlay (with Pappy & VW cover art),
## Polite Heat 5-star tracker, Vintage VW Speedometer / Radio bar,
## and Pappy's Antiques, Restoration Workbench & Living Museum Menu ([M]).

signal respawn_estate_sale_requested()

var _title_overlay: Control
var _shop_modal: PanelContainer
var _shop_items_box: VBoxContainer
var _museum_box: VBoxContainer
var _stats_box: VBoxContainer

var _cash_label: Label
var _museum_income_label: Label
var _stars_label: Label
var _responder_label: Label
var _citation_bar: ProgressBar
var _citation_box: VBoxContainer

var _mission_label: Label
var _prompt_panel: PanelContainer
var _prompt_label: Label
var _vehicle_hud_panel: PanelContainer
var _vehicle_name_label: Label
var _speed_cargo_label: Label
var _radio_label: Label
var _subtitle_label: Label
var _toast_panel: PanelContainer
var _toast_title: Label
var _toast_body: Label

var _toast_timer: float = 0.0
var _subtitle_timer: float = 0.0


func _ready() -> void:
	_build_hud_layout()
	_build_shop_modal()
	_build_title_overlay()

	EconomyManager.balance_changed.connect(func(_b: int) -> void: _refresh_top_right(); _refresh_shop_modal())
	EconomyManager.inventory_changed.connect(func() -> void: _refresh_top_right(); _refresh_shop_modal())
	HomesteadManager.homestead_changed.connect(func() -> void: _refresh_top_right(); _refresh_shop_modal())
	CavernManager.mystery_updated.connect(func() -> void: _refresh_top_right(); _refresh_shop_modal())
	GameManager.stat_upgraded.connect(func(_s: String, _l: int) -> void: _refresh_shop_modal())
	GameManager.toast_message.connect(_show_toast)
	HeatManager.polite_heat_changed.connect(_on_heat_changed)
	HeatManager.citation_progress_changed.connect(_on_citation_changed)
	HeatManager.shoutout_triggered.connect(_on_shoutout)

	_refresh_top_right()
	_on_heat_changed(HeatManager.current_stars, HeatManager.STAR_RESPONDERS[HeatManager.current_stars])


func _process(delta: float) -> void:
	if _title_overlay.visible and (Input.is_action_just_pressed("ui_accept") or Input.is_action_just_pressed("interact")):
		_dismiss_title_overlay()
		return

	if Input.is_action_just_pressed("toggle_shop") and not _title_overlay.visible:
		_toggle_shop_modal()

	if _toast_timer > 0.0:
		_toast_timer -= delta
		if _toast_timer <= 0.0:
			_toast_panel.visible = false

	if _subtitle_timer > 0.0:
		_subtitle_timer -= delta
		if _subtitle_timer <= 0.0:
			_subtitle_label.text = ""


func update_runtime_telemetry(pappy: PappyController, active_vehicle: VintageVWController) -> void:
	# Mission objective tracker (Homestead + Secret Cavern Mystery + Town Estate Sale loop)
	var lines: Array[String] = []
	lines.append("[1] Homestead Chores, Garden & Trailer ([E]) — %d Pts" % HomesteadManager.homestead_points)
	lines.append("[2] Secret Cave North of Homestead: Clues %d/4 — %s" % [
		CavernManager.decoded_clue_ids.size(),
		CavernManager.get_latest_hint(),
	])
	lines.append("[3] Drive Vintage VW EAST to San Patina Estate Sale (NE) -> Shop (SW)")
	lines.append("[4] Press [M] for Clue Journal, Farm Stand, Shop & Upgrades  |  [T] Chill Tea (%d)" % HomesteadManager.chill_tea_charges)
	_mission_label.text = "\n".join(lines)

	# Context prompt
	if active_vehicle != null:
		_prompt_label.text = "[WASD] Drive  |  [E] Exit VW  |  [H/Space] Horn  |  [Tab] Radio  |  [Q] Donuts  |  [T] Chill Tea  |  [M] Menu"
		_prompt_panel.visible = true
		_vehicle_hud_panel.visible = true
		_vehicle_name_label.text = active_vehicle.get_vehicle_display_name()
		var loot_cnt := GameManager.unbanked_loot.size()
		var cond_pct := int(round(GameManager.get_average_loot_condition() * 100.0))
		_speed_cargo_label.text = "%d MPH   •   Roof Rack Loot: %d   •   Mint Condition: %d%%" % [
			active_vehicle.get_speed_mph(),
			loot_cnt,
			cond_pct,
		]
		var radio := GameManager.get_current_radio_info()
		_radio_label.text = "📻 %s  ([Tab] Switch)" % radio["name"]
	else:
		_vehicle_hud_panel.visible = false
		var prompt := pappy.get_nearby_prompt() if pappy != null else ""
		if prompt.is_empty():
			prompt = "[WASD] Walk  |  [E] Interact  |  [Q] Donuts  |  [R] Dad Story  |  [T] Chill Tea  |  [M] Homestead & Shop  |  Drag: Camera"
		_prompt_label.text = prompt
		_prompt_panel.visible = true


func _build_hud_layout() -> void:
	# Top-Left: Pappy Portrait Badge + Mission Objectives
	var tl_panel := _make_dark_panel()
	tl_panel.position = Vector2(20, 20)
	tl_panel.custom_minimum_size = Vector2(460, 0)
	add_child(tl_panel)

	var tl_hbox := HBoxContainer.new()
	tl_hbox.add_theme_constant_override("separation", 14)
	tl_panel.add_child(tl_hbox)

	var portrait := TextureRect.new()
	portrait.custom_minimum_size = Vector2(88, 88)
	portrait.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	portrait.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED
	var portrait_tex := _load_texture_safe("res://assets/art/pappy_portrait.jpg")
	if portrait_tex != null:
		portrait.texture = portrait_tex
	tl_hbox.add_child(portrait)

	var tl_vbox := VBoxContainer.new()
	tl_vbox.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	tl_hbox.add_child(tl_vbox)

	var header := Label.new()
	header.text = "GRAND THEFT ANTIQUE — PAPPY"
	header.add_theme_font_size_override("font_size", 17)
	header.add_theme_color_override("font_color", Color(1.0, 0.84, 0.30))
	tl_vbox.add_child(header)

	_mission_label = Label.new()
	_mission_label.add_theme_font_size_override("font_size", 13)
	_mission_label.autowrap_mode = TextServer.AUTOWRAP_WORD
	tl_vbox.add_child(_mission_label)

	# Top-Right: Cash, Museum Revenue, & 5-Star Polite Heat
	var tr_panel := _make_dark_panel()
	tr_panel.anchor_left = 1.0
	tr_panel.anchor_right = 1.0
	tr_panel.offset_left = -350
	tr_panel.offset_right = -20
	tr_panel.offset_top = 20
	add_child(tr_panel)

	var tr_vbox := VBoxContainer.new()
	tr_vbox.add_theme_constant_override("separation", 4)
	tr_panel.add_child(tr_vbox)

	_cash_label = Label.new()
	_cash_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	_cash_label.add_theme_font_size_override("font_size", 28)
	_cash_label.add_theme_color_override("font_color", Color(0.42, 0.92, 0.46))
	tr_vbox.add_child(_cash_label)

	_museum_income_label = Label.new()
	_museum_income_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	_museum_income_label.add_theme_font_size_override("font_size", 13)
	_museum_income_label.add_theme_color_override("font_color", Color(0.86, 0.84, 0.72))
	tr_vbox.add_child(_museum_income_label)

	_stars_label = Label.new()
	_stars_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	_stars_label.add_theme_font_size_override("font_size", 24)
	tr_vbox.add_child(_stars_label)

	_responder_label = Label.new()
	_responder_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	_responder_label.add_theme_font_size_override("font_size", 12)
	_responder_label.add_theme_color_override("font_color", Color(1.0, 0.78, 0.34))
	tr_vbox.add_child(_responder_label)

	_citation_box = VBoxContainer.new()
	_citation_box.visible = false
	var cite_lbl := Label.new()
	cite_lbl.text = "HOA CITATION METER — DRIVE AWAY!"
	cite_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	cite_lbl.add_theme_font_size_override("font_size", 12)
	cite_lbl.add_theme_color_override("font_color", Color(1.0, 0.42, 0.28))
	_citation_box.add_child(cite_lbl)

	_citation_bar = ProgressBar.new()
	_citation_bar.max_value = 100.0
	_citation_bar.custom_minimum_size = Vector2(260, 18)
	_citation_box.add_child(_citation_bar)
	tr_vbox.add_child(_citation_box)

	# Center-Top Toast Banner
	_toast_panel = _make_dark_panel(Color(0.14, 0.11, 0.08, 0.92), Color(1.0, 0.80, 0.25))
	_toast_panel.anchor_left = 0.5
	_toast_panel.anchor_right = 0.5
	_toast_panel.offset_left = -280
	_toast_panel.offset_right = 280
	_toast_panel.offset_top = 24
	_toast_panel.visible = false
	add_child(_toast_panel)

	var toast_vbox := VBoxContainer.new()
	_toast_panel.add_child(toast_vbox)
	_toast_title = Label.new()
	_toast_title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_toast_title.add_theme_font_size_override("font_size", 17)
	_toast_title.add_theme_color_override("font_color", Color(1.0, 0.85, 0.30))
	toast_vbox.add_child(_toast_title)
	_toast_body = Label.new()
	_toast_body.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_toast_body.autowrap_mode = TextServer.AUTOWRAP_WORD
	_toast_body.add_theme_font_size_override("font_size", 14)
	toast_vbox.add_child(_toast_body)

	# Bottom-Right: Vintage VW Driving & Radio Panel
	_vehicle_hud_panel = _make_dark_panel()
	_vehicle_hud_panel.anchor_left = 1.0
	_vehicle_hud_panel.anchor_right = 1.0
	_vehicle_hud_panel.anchor_top = 1.0
	_vehicle_hud_panel.anchor_bottom = 1.0
	_vehicle_hud_panel.offset_left = -430
	_vehicle_hud_panel.offset_right = -20
	_vehicle_hud_panel.offset_top = -140
	_vehicle_hud_panel.offset_bottom = -64
	_vehicle_hud_panel.visible = false
	add_child(_vehicle_hud_panel)

	var v_vbox := VBoxContainer.new()
	_vehicle_hud_panel.add_child(v_vbox)
	_vehicle_name_label = Label.new()
	_vehicle_name_label.add_theme_font_size_override("font_size", 16)
	_vehicle_name_label.add_theme_color_override("font_color", Color(0.35, 0.90, 0.88))
	v_vbox.add_child(_vehicle_name_label)
	_speed_cargo_label = Label.new()
	_speed_cargo_label.add_theme_font_size_override("font_size", 14)
	v_vbox.add_child(_speed_cargo_label)
	_radio_label = Label.new()
	_radio_label.add_theme_font_size_override("font_size", 12)
	_radio_label.add_theme_color_override("font_color", Color(1.0, 0.84, 0.44))
	v_vbox.add_child(_radio_label)

	# Bottom-Center Subtitle & Prompt Bar
	_subtitle_label = Label.new()
	_subtitle_label.anchor_left = 0.5
	_subtitle_label.anchor_right = 0.5
	_subtitle_label.anchor_top = 1.0
	_subtitle_label.anchor_bottom = 1.0
	_subtitle_label.offset_left = -460
	_subtitle_label.offset_right = 460
	_subtitle_label.offset_top = -112
	_subtitle_label.offset_bottom = -70
	_subtitle_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_subtitle_label.add_theme_font_size_override("font_size", 16)
	_subtitle_label.add_theme_color_override("font_color", Color(1.0, 0.95, 0.72))
	add_child(_subtitle_label)

	_prompt_panel = _make_dark_panel()
	_prompt_panel.anchor_left = 0.5
	_prompt_panel.anchor_right = 0.5
	_prompt_panel.anchor_top = 1.0
	_prompt_panel.anchor_bottom = 1.0
	_prompt_panel.offset_left = -450
	_prompt_panel.offset_right = 450
	_prompt_panel.offset_top = -54
	_prompt_panel.offset_bottom = -14
	add_child(_prompt_panel)

	_prompt_label = Label.new()
	_prompt_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_prompt_label.add_theme_font_size_override("font_size", 15)
	_prompt_panel.add_child(_prompt_label)


func _build_shop_modal() -> void:
	_shop_modal = _make_dark_panel(Color(0.08, 0.09, 0.11, 0.96), Color(1.0, 0.80, 0.25))
	_shop_modal.anchor_left = 0.5
	_shop_modal.anchor_right = 0.5
	_shop_modal.anchor_top = 0.5
	_shop_modal.anchor_bottom = 0.5
	_shop_modal.offset_left = -440
	_shop_modal.offset_right = 440
	_shop_modal.offset_top = -290
	_shop_modal.offset_bottom = 290
	_shop_modal.visible = false
	add_child(_shop_modal)

	var main_vbox := VBoxContainer.new()
	main_vbox.add_theme_constant_override("separation", 10)
	_shop_modal.add_child(main_vbox)

	var top_bar := HBoxContainer.new()
	main_vbox.add_child(top_bar)
	var title := Label.new()
	title.text = "PAPPY'S ANTIQUES, RESTORATION WORKBENCH & LIVING MUSEUM"
	title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	title.add_theme_font_size_override("font_size", 20)
	title.add_theme_color_override("font_color", Color(1.0, 0.84, 0.28))
	top_bar.add_child(title)

	var close_btn := Button.new()
	close_btn.text = "Close [M]"
	close_btn.pressed.connect(_toggle_shop_modal)
	top_bar.add_child(close_btn)

	var cols := HBoxContainer.new()
	cols.size_flags_vertical = Control.SIZE_EXPAND_FILL
	cols.add_theme_constant_override("separation", 18)
	main_vbox.add_child(cols)

	# Left Column: Banked Antiques (Restore / Sell / Curate)
	var left_scroll := ScrollContainer.new()
	left_scroll.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	cols.add_child(left_scroll)
	_shop_items_box = VBoxContainer.new()
	_shop_items_box.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_shop_items_box.add_theme_constant_override("separation", 8)
	left_scroll.add_child(_shop_items_box)

	# Right Column: Museum & Pappy RPG Stats
	var right_vbox := VBoxContainer.new()
	right_vbox.custom_minimum_size = Vector2(310, 0)
	right_vbox.add_theme_constant_override("separation", 10)
	cols.add_child(right_vbox)

	_museum_box = VBoxContainer.new()
	_museum_box.add_theme_constant_override("separation", 6)
	right_vbox.add_child(_museum_box)

	_stats_box = VBoxContainer.new()
	_stats_box.add_theme_constant_override("separation", 6)
	right_vbox.add_child(_stats_box)


func _build_title_overlay() -> void:
	_title_overlay = Control.new()
	_title_overlay.set_anchors_preset(Control.PRESET_FULL_RECT)
	add_child(_title_overlay)

	var bg := ColorRect.new()
	bg.set_anchors_preset(Control.PRESET_FULL_RECT)
	bg.color = Color(0.06, 0.06, 0.08, 0.92)
	_title_overlay.add_child(bg)

	var cover := TextureRect.new()
	cover.set_anchors_preset(Control.PRESET_FULL_RECT)
	cover.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	cover.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED
	cover.modulate = Color(1.0, 1.0, 1.0, 0.88)
	var cover_tex := _load_texture_safe("res://assets/art/cover_art_vw_edition.jpg")
	if cover_tex != null:
		cover.texture = cover_tex
	_title_overlay.add_child(cover)

	var card := _make_dark_panel(Color(0.07, 0.08, 0.10, 0.92), Color(1.0, 0.82, 0.25))
	card.anchor_left = 0.5
	card.anchor_right = 0.5
	card.anchor_top = 1.0
	card.anchor_bottom = 1.0
	card.offset_left = -330
	card.offset_right = 330
	card.offset_top = -175
	card.offset_bottom = -28
	_title_overlay.add_child(card)

	var vbox := VBoxContainer.new()
	vbox.add_theme_constant_override("separation", 8)
	card.add_child(vbox)

	var sub := Label.new()
	sub.text = "MILESTONE 1 VERTICAL SLICE: THE STARBURST HEIST (MAC / PC / LINUX)"
	sub.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	sub.add_theme_font_size_override("font_size", 15)
	sub.add_theme_color_override("font_color", Color(1.0, 0.84, 0.30))
	vbox.add_child(sub)

	var hint := Label.new()
	hint.text = "Drive 6 Vintage Air-Cooled VW Bugs & Buses • Outsmart HOA Golf Carts • Build Pappy's Empire"
	hint.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	hint.add_theme_font_size_override("font_size", 13)
	vbox.add_child(hint)

	var play_btn := Button.new()
	play_btn.text = "▶  PLAY AS PAPPY"
	play_btn.custom_minimum_size = Vector2(260, 46)
	play_btn.size_flags_horizontal = Control.SIZE_SHRINK_CENTER
	play_btn.add_theme_font_size_override("font_size", 19)
	play_btn.pressed.connect(_dismiss_title_overlay)
	vbox.add_child(play_btn)


func _dismiss_title_overlay() -> void:
	if not _title_overlay.visible:
		return
	_title_overlay.visible = false
	SoundFX.play_vw_horn()
	GameManager.show_toast(
		"MORNING AT PAPPY'S HOMESTEAD!",
		"Do chores, harvest produce & legal medical beds, rummage the trailer, then drive EAST in your '65 VW Bus!"
	)


func _toggle_shop_modal() -> void:
	_shop_modal.visible = not _shop_modal.visible
	if _shop_modal.visible:
		_refresh_shop_modal()


func _refresh_top_right() -> void:
	_cash_label.text = "$%d   •   %d Pts" % [EconomyManager.cash_balance, HomesteadManager.homestead_points]
	_museum_income_label.text = "Produce: %d  •  Med Herb: %d  •  Chill Tea: %d  •  Museum: +$%d/day" % [
		HomesteadManager.harvested_produce.size(),
		HomesteadManager.harvested_medicinal.size(),
		HomesteadManager.chill_tea_charges,
		EconomyManager.get_daily_museum_revenue(),
	]


func _refresh_shop_modal() -> void:
	for c in _shop_items_box.get_children():
		c.queue_free()
	for c in _museum_box.get_children():
		c.queue_free()
	for c in _stats_box.get_children():
		c.queue_free()

	var inv_title := Label.new()
	inv_title.text = "SHOP INVENTORY & RESTORATION WORKBENCH (%d)" % EconomyManager.shop_inventory.size()
	inv_title.add_theme_font_size_override("font_size", 15)
	inv_title.add_theme_color_override("font_color", Color(0.45, 0.90, 0.88))
	_shop_items_box.add_child(inv_title)

	if EconomyManager.shop_inventory.is_empty():
		var empty := Label.new()
		empty.text = "No antiques banked yet! Rummage Pappy's Trailer by the Barn or drive EAST into San Patina for the Estate Sale!"
		empty.autowrap_mode = TextServer.AUTOWRAP_WORD
		_shop_items_box.add_child(empty)
	else:
		var dad_charm: int = int(GameManager.pappy_stats.get("dad_charm", 1))
		for entry: Dictionary in EconomyManager.shop_inventory:
			var card := _make_dark_panel(Color(0.14, 0.15, 0.18, 0.95), Color(0.32, 0.36, 0.42))
			var cv := VBoxContainer.new()
			card.add_child(cv)

			var status := "✨ RESTORED" if entry["is_restored"] else "Raw Find (Cond: %d%%)" % int(round(float(entry["condition"]) * 100.0))
			var sale_est: int = entry["restored_value"] if entry["is_restored"] else int(round(float(entry["raw_value"]) * float(entry["condition"])))
			var nl := Label.new()
			nl.text = "%s  [%s]" % [entry["name"], status]
			nl.add_theme_font_size_override("font_size", 14)
			cv.add_child(nl)

			var btns := HBoxContainer.new()
			btns.add_theme_constant_override("separation", 8)
			cv.add_child(btns)

			var inst_id: int = int(entry["instance_id"])
			if not entry["is_restored"]:
				var rcost := EconomyManager.get_restore_cost(entry)
				var rbtn := Button.new()
				rbtn.text = "Restore ($%d -> $%d)" % [rcost, entry["restored_value"]]
				rbtn.pressed.connect(EconomyManager.restore_antique.bind(inst_id))
				btns.add_child(rbtn)

			var sbtn := Button.new()
			sbtn.text = "Sell (+$%d)" % sale_est
			sbtn.pressed.connect(EconomyManager.sell_antique.bind(inst_id, dad_charm))
			btns.add_child(sbtn)

			var mbtn := Button.new()
			mbtn.text = "Curate in Museum (+$%d/day)" % entry["museum_prestige_per_day"]
			mbtn.pressed.connect(EconomyManager.donate_to_pappys_museum.bind(inst_id))
			btns.add_child(mbtn)

			_shop_items_box.add_child(card)

	# Ancient Hieroglyphics Clue Journal (Whispering Hollow Cavern Mystery)
	var clue_header := Label.new()
	clue_header.text = "ANCIENT HIEROGLYPHICS CLUE JOURNAL (%d/%d DECODED)" % [
		CavernManager.decoded_clue_ids.size(),
		CavernManager.clues_ordered.size(),
	]
	clue_header.add_theme_font_size_override("font_size", 15)
	clue_header.add_theme_color_override("font_color", Color(1.0, 0.84, 0.30))
	_shop_items_box.add_child(clue_header)

	for clue: Dictionary in CavernManager.clues_ordered:
		var cid: String = clue["id"]
		var decoded := CavernManager.is_clue_decoded(cid)
		var ccard := _make_dark_panel(
			Color(0.14, 0.13, 0.10, 0.95) if decoded else Color(0.10, 0.11, 0.13, 0.85),
			Color(0.92, 0.72, 0.24) if decoded else Color(0.28, 0.30, 0.34)
		)
		var clbl := Label.new()
		clbl.autowrap_mode = TextServer.AUTOWRAP_WORD
		clbl.add_theme_font_size_override("font_size", 13)
		if decoded:
			clbl.text = "✓ %s\n\"%s\"\nHint: %s" % [clue["title"], clue["inscription"], clue["next_hint"]]
		else:
			clbl.text = "🔒 Clue #%d — Undiscovered (%s in Whispering Hollow Cavern)" % [int(clue["order"]), clue["chamber"]]
			clbl.add_theme_color_override("font_color", Color(0.62, 0.64, 0.68))
		ccard.add_child(clbl)
		_shop_items_box.add_child(ccard)

	# Right Column: Homestead Farm Stand, Chill Tea & Living Museum
	var farm_title := Label.new()
	farm_title.text = "HOMESTEAD FARM STAND & CHILL TEA"
	farm_title.add_theme_font_size_override("font_size", 15)
	farm_title.add_theme_color_override("font_color", Color(0.55, 1.0, 0.58))
	_museum_box.add_child(farm_title)

	var farm_info := Label.new()
	farm_info.text = "Points: %d Pts  |  Produce: %d  |  Licensed Med: %d" % [
		HomesteadManager.homestead_points,
		HomesteadManager.harvested_produce.size(),
		HomesteadManager.harvested_medicinal.size(),
	]
	_museum_box.add_child(farm_info)

	var sell_crop_btn := Button.new()
	sell_crop_btn.text = "Sell Harvested Crops (+$%d)" % HomesteadManager.get_harvest_stash_value()
	sell_crop_btn.pressed.connect(HomesteadManager.sell_all_harvests)
	_museum_box.add_child(sell_crop_btn)

	var brew_btn := Button.new()
	brew_btn.text = "Brew Chill Tea (1 Med -> Cools 2★ Heat) [%d]" % HomesteadManager.chill_tea_charges
	brew_btn.pressed.connect(HomesteadManager.brew_chill_tea)
	_museum_box.add_child(brew_btn)

	var mus_title := Label.new()
	mus_title.text = "PAPPY'S LIVING MUSEUM (DAY %d)" % EconomyManager.day_number
	mus_title.add_theme_font_size_override("font_size", 15)
	mus_title.add_theme_color_override("font_color", Color(1.0, 0.84, 0.30))
	_museum_box.add_child(mus_title)

	var ticket_btn := Button.new()
	ticket_btn.text = "Collect Museum Tickets (+$%d) | New Sale" % EconomyManager.get_daily_museum_revenue()
	ticket_btn.pressed.connect(func() -> void:
		var earned := EconomyManager.collect_daily_museum_ticket_revenue()
		GameManager.show_toast("MUSEUM TICKETS COLLECTED", "Earned $%d from San Patina museum visitors!" % earned)
		_refresh_shop_modal()
	)
	_museum_box.add_child(ticket_btn)

	var restock_btn := Button.new()
	restock_btn.text = "Start New Weekend Estate Sale"
	restock_btn.pressed.connect(func() -> void:
		respawn_estate_sale_requested.emit()
		_toggle_shop_modal()
	)
	_museum_box.add_child(restock_btn)

	# Pappy RPG Stat Upgrades (Redeemable with Cash OR 100 Homestead Points!)
	var st_title := Label.new()
	st_title.text = "UPGRADE PAPPY'S SKILLS (CASH OR 100 PTS)"
	st_title.add_theme_font_size_override("font_size", 14)
	st_title.add_theme_color_override("font_color", Color(0.42, 0.92, 0.46))
	_stats_box.add_child(st_title)

	var stat_labels := {
		"appraisal_eye": "Appraisal Eye",
		"dad_charm": "Dad Charm",
		"lift_and_strap": "Lift & Strap",
		"air_cooled_wrenching": "VW Wrenching",
	}
	for key in stat_labels.keys():
		var stat_key: String = key
		var lvl: int = int(GameManager.pappy_stats.get(stat_key, 1))
		var cost := EconomyManager.get_stat_upgrade_cost(stat_key)
		var row := HBoxContainer.new()
		row.add_theme_constant_override("separation", 6)

		var ubtn := Button.new()
		ubtn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		ubtn.text = "%s Lv.%d ($%d)" % [stat_labels[stat_key], lvl, cost]
		ubtn.pressed.connect(EconomyManager.buy_stat_upgrade.bind(stat_key))
		row.add_child(ubtn)

		var pbtn := Button.new()
		pbtn.text = "100 Pts"
		pbtn.disabled = HomesteadManager.homestead_points < HomesteadManager.POINTS_PER_STAT_UPGRADE
		pbtn.pressed.connect(HomesteadManager.redeem_points_for_stat.bind(stat_key))
		row.add_child(pbtn)

		_stats_box.add_child(row)


func _on_heat_changed(stars: int, responder_label: String) -> void:
	var filled := "★".repeat(stars)
	var empty := "☆".repeat(HeatManager.MAX_STARS - stars)
	_stars_label.text = "%s%s" % [filled, empty]
	_stars_label.add_theme_color_override("font_color", Color(1.0, 0.72, 0.14) if stars > 0 else Color(0.55, 0.58, 0.62))
	_responder_label.text = responder_label


func _on_citation_changed(progress: float) -> void:
	_citation_box.visible = progress > 0.01
	_citation_bar.value = progress * 100.0


func _on_shoutout(speaker: String, line: String) -> void:
	_subtitle_label.text = "%s: \"%s\"" % [speaker, line]
	_subtitle_timer = 5.0


func _show_toast(title: String, body: String) -> void:
	_toast_title.text = title
	_toast_body.text = body
	_toast_panel.visible = true
	_toast_timer = 5.0


func _make_dark_panel(bg_col: Color = Color(0.08, 0.09, 0.12, 0.84), border_col: Color = Color(0.28, 0.32, 0.38)) -> PanelContainer:
	var panel := PanelContainer.new()
	var sb := StyleBoxFlat.new()
	sb.bg_color = bg_col
	sb.border_color = border_col
	sb.set_border_width_all(2)
	sb.set_corner_radius_all(8)
	sb.content_margin_left = 12
	sb.content_margin_right = 12
	sb.content_margin_top = 10
	sb.content_margin_bottom = 10
	panel.add_theme_stylebox_override("panel", sb)
	return panel


func _load_texture_safe(res_path: String) -> Texture2D:
	if ResourceLoader.exists(res_path):
		var loaded := load(res_path)
		if loaded is Texture2D:
			return loaded
	var abs_path := ProjectSettings.globalize_path(res_path)
	if FileAccess.file_exists(abs_path):
		var img := Image.load_from_file(abs_path)
		if img != null and not img.is_empty():
			return ImageTexture.create_from_image(img)
	return null
