package es.iop.dominion.control

import org.json.JSONObject
import java.io.DataInputStream
import java.io.InputStream
import java.security.MessageDigest

internal class FirmwarePackage(val header: JSONObject, val image: ByteArray) {
    companion object {
        fun read(source: InputStream, profile: String): FirmwarePackage {
            val input = DataInputStream(source.buffered())
            val line = StringBuilder()
            while (true) {
                val value = input.read()
                if (value == 10) break
                require(value in 32..126 && line.length < 512) { "Selecciona un paquete .iopota válido" }
                line.append(value.toChar())
            }
            val header = JSONObject(line.toString())
            require(header.getString("profile") == profile) { "Este paquete no corresponde a $profile" }
            val size = header.getLong("size")
            require(size in 1..0x140000L && header.getString("sig").length in 1..100) { "Cabecera OTA inválida" }
            val image = ByteArray(size.toInt())
            input.readFully(image)
            require(input.read() == -1 && image[0] == 0xe9.toByte()) { "Imagen ESP32 inválida" }
            val digest = MessageDigest.getInstance("SHA-256").digest(image).joinToString("") { "%02x".format(it) }
            require(digest == header.getString("sha256")) { "El archivo de firmware está dañado" }
            return FirmwarePackage(header, image)
        }
    }
}
