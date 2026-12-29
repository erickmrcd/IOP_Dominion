package es.iop.dominion.control

import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothSocket
import android.os.Handler
import android.os.Looper
import org.json.JSONObject
import java.io.IOException
import java.util.UUID
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.Executors
import java.util.concurrent.atomic.AtomicInteger
import java.util.concurrent.atomic.AtomicLong

enum class BluetoothLinkState { Disconnected, Connecting, Connected }

class BluetoothClient(private val onState: (BluetoothLinkState, String) -> Unit) {
    private val main = Handler(Looper.getMainLooper())
    private val reader = Executors.newSingleThreadExecutor()
    private val writer = Executors.newSingleThreadExecutor()
    private val generation = AtomicLong(0)
    private val ids = AtomicInteger(0)
    private val pending = ConcurrentHashMap<Int, Pending>()
    private val lock = Any()
    private var socket: BluetoothSocket? = null
    @Volatile var connected = false
        private set

    private data class Pending(val result: (JSONObject?, String?) -> Unit, val timeout: Runnable)

    @SuppressLint("MissingPermission")
    fun connect(adapter: BluetoothAdapter, device: BluetoothDevice) {
        endConnection("Conectando…", false)
        onState(BluetoothLinkState.Connecting, "Conectando…")
        val session = generation.get()
        reader.execute {
            var connection: BluetoothSocket? = null
            try {
                adapter.cancelDiscovery()
                connection = device.createRfcommSocketToServiceRecord(UUID.fromString(Protocol.SPP_UUID))
                synchronized(lock) {
                    if (generation.get() != session) { connection.close(); return@execute }
                    socket = connection
                }
                connection.connect()
                if (generation.get() != session) { connection.close(); return@execute }
                connected = true
                main.post { if (generation.get() == session) onState(BluetoothLinkState.Connected, "Conectado a ${device.name}") }
                val frames = FrameReader(connection.inputStream)
                while (generation.get() == session) {
                    val frame = frames.read() ?: throw IOException("El maletín cerró la conexión")
                    val request = pending.remove(frame.getInt("id")) ?: continue
                    main.removeCallbacks(request.timeout)
                    main.post {
                        if (generation.get() == session) {
                            if (frame.getBoolean("ok")) request.result(frame, null)
                            else request.result(null, Protocol.errorMessage(frame.optString("error", "UNKNOWN")))
                        }
                    }
                }
            } catch (error: Exception) {
                main.post {
                    if (generation.get() == session)
                        disconnect("No conectado: ${error.message ?: "error Bluetooth"}")
                }
            } finally { try { connection?.close() } catch (_: IOException) {} }
        }
    }

    fun request(op: String, fields: JSONObject = JSONObject(), result: (JSONObject?, String?) -> Unit) {
        if (!connected) { result(null, "Conecta primero con el maletín"); return }
        val id = ids.incrementAndGet()
        val session = generation.get()
        val bytes = try { (Protocol.request(id, op, fields).toString() + "\n").toByteArray(Charsets.UTF_8) }
        catch (error: Exception) { result(null, error.message); return }
        val timeout = Runnable {
            if (generation.get() == session && pending.containsKey(id))
                disconnect("Sin confirmación del maletín. Reconecta y lee la configuración antes de repetir cambios.")
        }
        pending[id] = Pending(result, timeout)
        main.postDelayed(timeout, 10000)
        writer.execute {
            try {
                val connection = synchronized(lock) { socket }
                if (generation.get() != session || connection == null) throw IOException("Conexión cerrada")
                connection.outputStream.write(bytes)
            } catch (error: Exception) {
                main.post { if (generation.get() == session) disconnect("Error al enviar: ${error.message}") }
            }
        }
    }

    fun disconnect(message: String = "Desconectado") {
        endConnection(message, true)
    }

    private fun endConnection(message: String, notify: Boolean) {
        generation.incrementAndGet()
        connected = false
        synchronized(lock) {
            try { socket?.close() } catch (_: IOException) {}
            socket = null
        }
        val cancelled = pending.values.toList()
        pending.clear()
        cancelled.forEach { main.removeCallbacks(it.timeout); it.result(null, message) }
        if (notify) onState(BluetoothLinkState.Disconnected, message)
    }

    fun close() {
        disconnect()
        reader.shutdownNow()
        writer.shutdownNow()
    }
}
