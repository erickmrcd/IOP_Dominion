package es.iop.dominion.control

import org.json.JSONArray
import org.json.JSONObject
import java.io.IOException
import java.io.InputStream
import java.math.BigDecimal

object Protocol {
    const val VERSION = 1
    const val MAX_FRAME = 4096
    const val DEFAULT_PIN = "246810"
    const val SPP_UUID = "00001101-0000-1000-8000-00805f9b34fb"

    val modes = listOf(
        Mode(5, "Guionizada · descarga de datos", true),
        Mode(1, "Escalation", true),
        Mode(2, "Conquest · superioridad", true),
        Mode(6, "Conquista encadenada · dos maletines", true),
        Mode(3, "Rey de la colina", true),
        Mode(4, "Rush por sectores", true)
    )

    val timedModeFields = mapOf("hill_hold_ms" to 60000L, "rush_duration_ms" to 300000L)

    fun secondsToMillis(text: String): Long {
        val value = text.trim().replace(',', '.').toBigDecimalOrNull()
            ?: throw IllegalArgumentException("Introduce un tiempo válido")
        val millis = try { value.multiply(BigDecimal(1000)).longValueExact() }
        catch (_: ArithmeticException) { throw IllegalArgumentException("Usa como máximo tres decimales") }
        require(millis in 100..86400000) { "Los tiempos deben estar entre 0,1 s y 24 h" }
        return millis
    }

    fun millisToSeconds(value: Long): String = BigDecimal(value)
        .divide(BigDecimal(1000)).stripTrailingZeros().toPlainString()

    fun validateConfig(config: JSONObject) {
        require(modes.any { it.id == config.getInt("mode") }) { "Modo desconocido" }
        require(config.getInt("active_nodes") in 1..8) { "Nodos activos: de 1 a 8" }
        require(config.getInt("small_map") in 1..8) { "Umbral de mapa: de 1 a 8" }
        for (key in listOf("capture_ms", "neutralize_ms", "token_ms", "superiority_ms", "drain_ms"))
            require(config.getLong(key) in 100..86400000) { "Tiempo fuera de rango: $key" }
        for ((key, defaultValue) in timedModeFields)
            require(config.optLong(key, defaultValue) in 100..86400000 &&
                    (!config.has(key) || config.opt(key) is Int || config.opt(key) is Long)) {
                "Tiempo fuera de rango: $key"
            }
        require(config.getLong("warning_ms") in 0..config.getLong("superiority_ms")) {
            "El aviso no puede superar el tiempo de superioridad"
        }
        require(config.getInt("tokens") in 1..65535 && config.getInt("tickets") in 1..65535) {
            "Tokens y tickets: de 1 a 65535"
        }
        require(config.getInt("drain_step") in 1..255) { "Drenado: de 1 a 255" }
        val mission = config.getJSONObject("mission")
        require(mission.getLong("duration_ms") in 100..86400000) { "Duración de descarga fuera de rango" }
        mission.getBoolean("demo")
        if (mission.has("army_names")) {
            val names = mission.getJSONArray("army_names")
            require(names.length() == 2) { "Se necesitan los nombres de USA y ESP" }
            for (index in 0..1) require(names.getString(index).matches(Regex("[A-Za-z0-9][A-Za-z0-9 ._/-]{0,15}"))) {
                "Nombre operativo: 1–16 letras sin acentos, cifras, espacios, punto, guion o barra"
            }
        }
        val points = mission.getJSONArray("points")
        require(points.length() in 1..8) { "La misión necesita de 1 a 8 puntos" }
        val coordinates = mutableSetOf<String>()
        for (index in 0 until points.length()) {
            val point = points.getJSONObject(index)
            if (point.has("name")) require(point.getString("name").matches(Regex("[A-Za-z0-9][A-Za-z0-9 ._/-]{0,15}"))) {
                "P${index + 1}: nombre de 1 a 16 caracteres, sin acentos"
            }
            val coordinate = point.getString("coordinates")
            require(coordinate.matches(Regex("[0-9]{1,20}"))) { "P${index + 1}: coordenadas de 1 a 20 cifras" }
            require(coordinates.add(coordinate)) { "No repitas las coordenadas" }
            require(point.getString("password").matches(Regex("[0-9]{1,12}"))) {
                "P${index + 1}: clave de 1 a 12 cifras"
            }
        }
        if (config.has("admin_pin"))
            require(config.getString("admin_pin").matches(Regex("[0-9]{6,16}"))) {
                "Código de administración: de 6 a 16 cifras"
            }
    }

    fun request(id: Int, op: String, fields: JSONObject = JSONObject()): JSONObject {
        require(id > 0)
        val result = JSONObject(fields.toString()).put("v", VERSION).put("id", id).put("op", op)
        require(result.toString().toByteArray(Charsets.UTF_8).size <= MAX_FRAME) { "Mensaje demasiado grande" }
        return result
    }

    fun checkReply(reply: JSONObject) {
        require(reply.getInt("v") == VERSION) { "Firmware incompatible: versión del servicio Bluetooth" }
        require(reply.has("id") && reply.has("ok") && reply.has("op")) { "Respuesta incompleta" }
    }

    fun errorMessage(code: String): String = when (code) {
        "OTA_SIGNATURE", "OTA_HASH", "OTA_HEADER" -> "El maletín no pudo verificar la firma o el contenido del paquete."
        "OTA_PROFILE" -> "El firmware corresponde a otro perfil de maletín."
        "OTA_OFFSET", "OTA_CHUNK", "OTA_SIZE" -> "Transferencia incompleta o tamaño incompatible. Selecciona de nuevo el paquete."
        "OTA_BUSY" -> "Ya hay una actualización en curso."
        "OTA_FLASH" -> "El ESP32 no pudo escribir o activar la nueva imagen."
        "AUTH", "UNAUTHORIZED" -> "Código de administración incorrecto. Vuelve a conectar."
        "RATE_LIMIT" -> "Demasiados intentos. Espera 30 segundos."
        "BUSY" -> "Pausa la descarga y suelta los controles antes de cambiar la configuración."
        "LOCKED" -> "El organizador tiene bloqueada la configuración local."
        "LOCAL_MENU" -> "Cierra el menú de servicio del maletín."
        "CONFLICT" -> "La configuración cambió. Pulsa Leer configuración y revisa tus cambios."
        "CONFIG", "PARAMETERS", "PIN" -> "Configuración inválida; revisa los campos."
        "STORAGE" -> "No se pudo guardar en el ESP32. La configuración anterior sigue activa."
        "CONQUEST_USE_NEW_MATCH" -> "Prepara una nueva partida de Conquista en ambos maletines con el configurador."
        "MODE" -> "Esta acción solo está disponible en la misión guionizada."
        "VERSION" -> "Firmware y app usan versiones diferentes del servicio."
        else -> "El maletín rechazó la operación: $code"
    }

    fun telemetry(status: JSONObject, configuredPoints: JSONArray? = null): List<PointTelemetry> {
        val result = mutableListOf<PointTelemetry>()
        val duration = status.optLong("duration_ms", 0)
        fun points(army: String, name: String, values: JSONArray) {
            require(army == "USA" || army == "ESP") { "Bando desconocido" }
            require(values.length() in 1..8) { "Telemetría de puntos inválida" }
            for (index in 0 until values.length()) {
                val value = values.getJSONObject(index)
                val state = value.getInt("state")
                val remaining = value.getLong("remaining_ms")
                val percent = value.optInt("percent", if (duration > 0) ((duration - remaining) * 100 / duration).toInt() else 0)
                require(state in 0..3 && remaining in 0..86400000 && percent in 0..100) { "Telemetría fuera de rango" }
                val location = status.optJSONArray("point_names")?.optString(index)?.takeIf { it.isNotBlank() }
                    ?: configuredPoints?.optJSONObject(index)?.optString("name")?.takeIf { it.isNotBlank() }
                    ?: "P${index + 1}"
                require(location.matches(Regex("[A-Za-z0-9][A-Za-z0-9 ._/-]{0,15}"))) { "Nombre de posicion invalido" }
                result.add(PointTelemetry(army, name, location, index, state, remaining, percent))
            }
        }
        val armies = status.optJSONArray("armies")
        if (armies != null) {
            require(armies.length() == 2) { "Telemetría de bandos incompleta" }
            val seen = mutableSetOf<String>()
            for (index in 0 until armies.length()) {
                val army = armies.getJSONObject(index)
                val code = army.getString("army")
                require(seen.add(code)) { "Bando repetido" }
                points(code, army.getString("name"), army.getJSONArray("points"))
            }
        } else {
            val army = status.optString("army", "USA")
            points(army, status.optString("army_name", army), status.getJSONArray("points"))
        }
        return result
    }

    fun pointState(value: Int): String = when (value) {
        0 -> "Pendiente"
        1 -> "Descargando"
        2 -> "Pausado"
        3 -> "Completado"
        else -> "Desconocido"
    }
}

data class PointTelemetry(val army: String, val name: String, val location: String, val index: Int, val state: Int, val remainingMs: Long, val percent: Int)

data class Mode(val id: Int, val label: String, val ready: Boolean) {
    override fun toString() = label
}

// Lee frames completos sin asumir que una lectura Bluetooth equivale a un JSON.
class FrameReader(private val input: InputStream) {
    fun read(): JSONObject? {
        val bytes = ByteArray(Protocol.MAX_FRAME)
        var length = 0
        while (true) {
            val value = input.read()
            if (value < 0) {
                if (length == 0) return null
                throw IOException("Respuesta incompleta")
            }
            if (value == 13) continue
            if (value == 10) {
                if (length == 0) continue
                val reply = JSONObject(String(bytes, 0, length, Charsets.UTF_8))
                Protocol.checkReply(reply)
                return reply
            }
            if (length == bytes.size) throw IOException("Respuesta demasiado grande")
            bytes[length++] = value.toByte()
        }
    }
}
