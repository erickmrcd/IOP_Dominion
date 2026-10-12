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
        Mode(3, "King of the Hill · experimental", false),
        Mode(4, "Rush / sectores · experimental", false)
    )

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
        val points = mission.getJSONArray("points")
        require(points.length() in 1..8) { "La misión necesita de 1 a 8 puntos" }
        val coordinates = mutableSetOf<String>()
        for (index in 0 until points.length()) {
            val point = points.getJSONObject(index)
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
        "AUTH", "UNAUTHORIZED" -> "Código de administración incorrecto. Vuelve a conectar."
        "RATE_LIMIT" -> "Demasiados intentos. Espera 30 segundos."
        "BUSY" -> "Pausa la descarga y suelta los controles antes de cambiar la configuración."
        "LOCKED" -> "El organizador tiene bloqueada la configuración local."
        "LOCAL_MENU" -> "Cierra el menú de servicio del maletín."
        "CONFLICT" -> "La configuración cambió. Pulsa Leer configuración y revisa tus cambios."
        "CONFIG", "PARAMETERS", "PIN" -> "Configuración inválida; revisa los campos."
        "STORAGE" -> "No se pudo guardar en el ESP32. La configuración anterior sigue activa."
        "MODE" -> "Esta acción solo está disponible en la misión guionizada."
        "VERSION" -> "Firmware y app usan versiones diferentes del servicio."
        else -> "El maletín rechazó la operación: $code"
    }

    fun pointState(value: Int): String = when (value) {
        0 -> "Pendiente"
        1 -> "Descargando"
        2 -> "Pausado"
        3 -> "Completado"
        else -> "Desconocido"
    }
}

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
