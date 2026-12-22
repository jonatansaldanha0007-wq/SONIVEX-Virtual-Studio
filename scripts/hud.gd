extends CanvasLayer

var station_panel: PanelContainer
var station_title: Label
var station_description: Label
var hint_label: Label
var bridge_status_label: Label

func _ready() -> void:
	var root := Control.new()
	root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	add_child(root)

	hint_label = Label.new()
	hint_label.text = "WASD / SETAS mover  •  MOUSE olhar  •  E interagir  •  ESC liberar mouse"
	hint_label.position = Vector2(24, 22)
	hint_label.add_theme_font_size_override("font_size", 18)
	hint_label.add_theme_color_override("font_color", Color(0.72, 0.88, 1.0))
	root.add_child(hint_label)

	bridge_status_label = Label.new()
	bridge_status_label.text = "PLUGIN: DESCONECTADO"
	bridge_status_label.position = Vector2(24, 52)
	bridge_status_label.add_theme_font_size_override("font_size", 15)
	bridge_status_label.add_theme_color_override("font_color", Color(1.0, 0.65, 0.35))
	root.add_child(bridge_status_label)

	var crosshair := Label.new()
	crosshair.text = "+"
	crosshair.set_anchors_preset(Control.PRESET_CENTER)
	crosshair.position = Vector2(-7, -15)
	crosshair.add_theme_font_size_override("font_size", 24)
	crosshair.add_theme_color_override("font_color", Color(0.3, 0.8, 1.0))
	root.add_child(crosshair)

	station_panel = PanelContainer.new()
	station_panel.set_anchors_preset(Control.PRESET_CENTER)
	station_panel.offset_left = -230
	station_panel.offset_top = -155
	station_panel.offset_right = 230
	station_panel.offset_bottom = 155
	station_panel.visible = false
	root.add_child(station_panel)

	var column := VBoxContainer.new()
	column.add_theme_constant_override("separation", 14)
	station_panel.add_child(column)

	station_title = Label.new()
	station_title.add_theme_font_size_override("font_size", 26)
	station_title.add_theme_color_override("font_color", Color(0.25, 0.75, 1.0))
	column.add_child(station_title)

	station_description = Label.new()
	station_description.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	station_description.custom_minimum_size = Vector2(420, 125)
	station_description.add_theme_font_size_override("font_size", 16)
	column.add_child(station_description)

	var close_button := Button.new()
	close_button.text = "Fechar painel"
	close_button.pressed.connect(close_station)
	column.add_child(close_button)

func set_bridge_status(connected: bool) -> void:
	bridge_status_label.text = "PLUGIN: CONECTADO" if connected else "PLUGIN: DESCONECTADO"
	bridge_status_label.add_theme_color_override("font_color", Color(0.35, 1.0, 0.65) if connected else Color(1.0, 0.65, 0.35))

func show_station(id: String, title: String) -> void:
	station_title.text = title
	station_description.text = _description_for(id)
	station_panel.visible = true
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE

func close_station() -> void:
	station_panel.visible = false
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED

func _description_for(id: String) -> String:
	match id:
		"mixer":
			return "Estação de mixagem. Futuramente receberá canais, faders, sends e medição conectados ao projeto de áudio."
		"synth":
			return "Estação de sintetizadores. A integração futura permitirá controlar instrumentos compatíveis e parâmetros autorizados."
		"drums":
			return "Estação de bateria e ritmo. Espaço reservado para sequenciador, pads e instrumentos virtuais."
		"microphone":
			return "Estação de microfone e gravação. Futuramente conectada ao fluxo de entrada e monitoração da DAW."
		"mixaura":
			return "SONIVEX MixAura AT 007. Ponto reservado para integração autorizada com o plugin VST3 independente. Nenhum processamento de áudio está conectado nesta versão."
		_:
			return "Estação de demonstração do SONIVEX Virtual Studio."
