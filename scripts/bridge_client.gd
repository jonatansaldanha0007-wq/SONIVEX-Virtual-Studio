extends Node
class_name SonivexBridgeClient

signal connection_changed(connected: bool)
signal message_received(message: Dictionary)
signal parameter_changed(parameter_id: String, value: float)
signal bridge_error(message: String)

const PROTOCOL_VERSION := 1
const DEFAULT_HOST := "127.0.0.1"
const DEFAULT_PORT := 37841
const MAX_BUFFER_BYTES := 65536
const RECONNECT_INTERVAL := 2.0

var host: String = DEFAULT_HOST
var port: int = DEFAULT_PORT
var _peer := StreamPeerTCP.new()
var _rx_buffer := PackedByteArray()
var _reconnect_elapsed := 0.0
var _heartbeat_elapsed := 0.0
var _connected := false
var _request_id := 1

func _ready() -> void:
	set_process(true)
	_connect_local()

func _process(delta: float) -> void:
	_peer.poll()
	var status := _peer.get_status()
	if status == StreamPeerTCP.STATUS_CONNECTED:
		if not _connected:
			_set_connected(true)
		_read_available()
		_heartbeat_elapsed += delta
		if _heartbeat_elapsed >= 5.0:
			_heartbeat_elapsed = 0.0
			send_message({"type": "ping", "protocol": PROTOCOL_VERSION})
	elif _connected:
		_set_connected(false)
		_peer.disconnect_from_host()
		_reconnect_elapsed = 0.0
	else:
		_reconnect_elapsed += delta
		if _reconnect_elapsed >= RECONNECT_INTERVAL:
			_reconnect_elapsed = 0.0
			_connect_local()

func _connect_local() -> void:
	if _peer.get_status() != StreamPeerTCP.STATUS_NONE:
		_peer.disconnect_from_host()
		_peer = StreamPeerTCP.new()
	var err := _peer.connect_to_host(host, port)
	if err != OK:
		bridge_error.emit("Não foi possível iniciar conexão local: %s" % error_string(err))

func _set_connected(value: bool) -> void:
	if _connected == value:
		return
	_connected = value
	connection_changed.emit(value)
	if value:
		send_message({
			"type": "hello",
			"protocol": PROTOCOL_VERSION,
			"client": "SONIVEX Virtual Studio",
			"client_version": "0.1.0"
		})

func _read_available() -> void:
	var available := _peer.get_available_bytes()
	if available <= 0:
		return
	if _rx_buffer.size() + available > MAX_BUFFER_BYTES:
		_rx_buffer.clear()
		bridge_error.emit("Buffer da ponte excedeu o limite de segurança.")
		_peer.disconnect_from_host()
		return
	var packet := _peer.get_data(available)
	if packet[0] != OK:
		bridge_error.emit("Falha ao receber dados da ponte.")
		return
	_rx_buffer.append_array(packet[1])
	while true:
		var newline_index := _rx_buffer.find(10)
		if newline_index < 0:
			break
		var line_bytes := _rx_buffer.slice(0, newline_index)
		_rx_buffer = _rx_buffer.slice(newline_index + 1)
		if line_bytes.is_empty():
			continue
		var parsed: Variant = JSON.parse_string(line_bytes.get_string_from_utf8())
		if typeof(parsed) != TYPE_DICTIONARY:
			bridge_error.emit("Mensagem JSON inválida recebida da ponte.")
			continue
		_handle_message(parsed)

func _handle_message(message: Dictionary) -> void:
	if int(message.get("protocol", -1)) != PROTOCOL_VERSION:
		bridge_error.emit("Versão de protocolo incompatível.")
		return
	if message.get("type", "") == "parameter":
		var parameter_id := str(message.get("id", ""))
		if parameter_id.is_empty() or not message.has("value"):
			return
		parameter_changed.emit(parameter_id, float(message["value"]))
	message_received.emit(message)

func send_message(message: Dictionary) -> bool:
	if _peer.get_status() != StreamPeerTCP.STATUS_CONNECTED:
		return false
	var payload := message.duplicate()
	payload["protocol"] = PROTOCOL_VERSION
	var bytes := (JSON.stringify(payload) + "\n").to_utf8_buffer()
	if bytes.size() > 8192:
		bridge_error.emit("Mensagem enviada excede o limite permitido.")
		return false
	var err := _peer.put_data(bytes)
	if err != OK:
		bridge_error.emit("Falha ao enviar mensagem para a ponte.")
		return false
	return true

func set_parameter(parameter_id: String, value: float) -> bool:
	if parameter_id.is_empty() or not is_finite(value):
		return false
	var request := _request_id
	_request_id += 1
	return send_message({
		"type": "set_parameter",
		"request_id": request,
		"id": parameter_id,
		"value": clampf(value, 0.0, 1.0)
	})

func request_parameter(parameter_id: String) -> bool:
	if parameter_id.is_empty():
		return false
	var request := _request_id
	_request_id += 1
	return send_message({
		"type": "get_parameter",
		"request_id": request,
		"id": parameter_id
	})

func is_connected_to_plugin() -> bool:
	return _connected

func _exit_tree() -> void:
	if _peer.get_status() != StreamPeerTCP.STATUS_NONE:
		_peer.disconnect_from_host()
