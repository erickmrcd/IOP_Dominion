package es.iop.dominion.control

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.Service
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.content.Intent
import android.content.pm.PackageManager
import android.content.pm.ServiceInfo
import android.os.Binder
import android.os.Build
import android.os.IBinder
import android.util.Log
import android.net.Uri
import android.os.Handler
import android.os.Looper
import android.util.Base64
import org.json.JSONObject
import java.io.FileDescriptor
import java.io.PrintWriter

/** La sesion pertenece al servicio; abrir/cerrar la pantalla solo registra observadores. */
class BluetoothSessionService : Service() {
    inner class LocalBinder : Binder() {
        fun session(): BluetoothSessionService = this@BluetoothSessionService
    }

    private val binder = LocalBinder()
    private val listeners = mutableSetOf<(Boolean, String) -> Unit>()
    private lateinit var transport: BluetoothClient
    private var state = BluetoothLinkState.Disconnected
    private var message = "Desconectado"
    private var pinForConnection = ""
    private var epoch = 0L
    private var foreground = false
    private var destroying = false
    var updating = false
        private set
    private var updatePercent = -1
    var authenticated = false
        private set

    override fun onCreate() {
        super.onCreate()
        getSystemService(NotificationManager::class.java).createNotificationChannel(
            NotificationChannel(CHANNEL, getString(R.string.connection_channel), NotificationManager.IMPORTANCE_LOW).apply {
                description = getString(R.string.connection_channel_description)
                setShowBadge(false)
            }
        )
        transport = BluetoothClient(::onLinkState)
    }

    override fun onBind(intent: Intent?): IBinder {
        Log.i(TAG, "bind session=$epoch authenticated=$authenticated")
        return binder
    }

    override fun onUnbind(intent: Intent?): Boolean {
        Log.i(TAG, "unbind session=$epoch authenticated=$authenticated foreground=$foreground")
        return false
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        if (intent?.action == DISCONNECT) disconnect()
        else if (state == BluetoothLinkState.Disconnected) stopSelf()
        // No reconectar ni repetir mutaciones automaticamente tras morir el proceso.
        return START_NOT_STICKY
    }

    fun addListener(listener: (Boolean, String) -> Unit) {
        listeners.add(listener)
        listener(authenticated, message)
    }

    fun removeListener(listener: (Boolean, String) -> Unit) { listeners.remove(listener) }

    fun refreshNotification() { publish() }

    fun connect(adapter: BluetoothAdapter, device: BluetoothDevice, pin: String) {
        if (updating) return
        require(pin.matches(Regex("[0-9]{6,16}"))) { "Introduce el código de administración de 6 a 16 cifras" }
        ++epoch
        authenticated = false
        pinForConnection = pin // Solo RAM, se descarta al enviar auth; nunca va en Intent/notificacion.
        state = BluetoothLinkState.Connecting
        message = "Conectando…"
        try {
            startForegroundService(Intent(this, BluetoothSessionService::class.java))
            val notification = notification()
            if (Build.VERSION.SDK_INT >= 29)
                startForeground(NOTIFICATION_ID, notification, ServiceInfo.FOREGROUND_SERVICE_TYPE_CONNECTED_DEVICE)
            else startForeground(NOTIFICATION_ID, notification)
            foreground = true
            transport.connect(adapter, device)
        } catch (error: Exception) {
            disconnect("No se pudo conectar: ${error.message}")
        }
    }

    private fun onLinkState(link: BluetoothLinkState, text: String) {
        if (destroying) return
        state = link
        authenticated = false
        message = text
        Log.i(TAG, "state=$link session=$epoch")
        when (link) {
            BluetoothLinkState.Disconnected -> {
                updating = false
                pinForConnection = ""
                stopForeground(STOP_FOREGROUND_REMOVE)
                foreground = false
                stopSelf()
                publish()
            }
            BluetoothLinkState.Connecting -> publish()
            BluetoothLinkState.Connected -> {
                val currentEpoch = epoch
                message = getString(R.string.connection_authenticating)
                publish()
                val code = pinForConnection
                pinForConnection = ""
                transport.request("auth", JSONObject().put("pin", code)) { reply, error ->
                    if (currentEpoch != epoch || destroying) return@request
                    if (error != null) {
                        if (transport.connected) disconnect(error)
                    } else if (reply != null) {
                        authenticated = true
                        message = text
                        Log.i(TAG, "authenticated session=$epoch")
                        publish()
                    }
                }
            }
        }
    }

    fun request(op: String, fields: JSONObject = JSONObject(), result: (JSONObject?, String?) -> Unit) {
        if (updating) { result(null, "Actualización de firmware en curso"); return }
        if (!authenticated) { result(null, "Conecta primero con el maletín"); return }
        transport.request(op, fields, result)
    }

    fun updateFirmware(uri: Uri, profile: String) {
        if (!authenticated || updating) return
        val session = epoch
        updating = true
        updatePercent = -1
        message = "Comprobando paquete para $profile…"
        publish()
        Thread {
            val result = runCatching {
                requireNotNull(contentResolver.openInputStream(uri)) { "No se pudo abrir el paquete" }
                    .use { FirmwarePackage.read(it, profile) }
            }
            Handler(Looper.getMainLooper()).post {
                if (session != epoch || destroying || !authenticated || !updating) return@post
                result.fold({ firmware ->
                    transport.request("ota_begin", firmware.header) { _, error ->
                        if (session == epoch && updating) {
                            if (error == null) sendFirmware(firmware, 0, session) else endUpdate(error)
                        }
                    }
                }, { endUpdate(it.localizedMessage ?: "Paquete ilegible") })
            }
        }.start()
    }

    private fun sendFirmware(firmware: FirmwarePackage, offset: Int, session: Long) {
        if (session != epoch || !updating || destroying) return
        val size = firmware.image.size
        if (offset == size) {
            transport.request("ota_finish") { _, error ->
                if (session == epoch && updating) {
                    if (error != null) endUpdate(error)
                    else disconnect("Firmware verificado. El maletín se reinicia. Vuelve a conectar.")
                }
            }
            return
        }
        val percent = offset * 100 / size
        if (percent != updatePercent) {
            updatePercent = percent
            message = "Actualizando firmware · $percent %"
            publish()
        }
        val length = minOf(1536, size - offset)
        val data = Base64.encodeToString(firmware.image, offset, length, Base64.NO_WRAP)
        transport.request("ota_write", JSONObject().put("offset", offset).put("data", data)) { _, error ->
            if (session == epoch && updating) {
                if (error == null) sendFirmware(firmware, offset + length, session) else endUpdate(error)
            }
        }
    }

    private fun endUpdate(text: String) {
        updating = false
        message = text
        publish()
    }

    fun disconnect(text: String = "Desconectado") {
        ++epoch
        updating = false
        pinForConnection = ""
        authenticated = false
        transport.disconnect(text)
    }

    private fun publish() {
        if (foreground && (Build.VERSION.SDK_INT < 33 ||
                checkSelfPermission(android.Manifest.permission.POST_NOTIFICATIONS) == PackageManager.PERMISSION_GRANTED))
            getSystemService(NotificationManager::class.java).notify(NOTIFICATION_ID, notification())
        listeners.toList().forEach { it(authenticated, message) }
    }

    private fun notification(): Notification {
        val open = PendingIntent.getActivity(this, 0,
            Intent(this, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP or Intent.FLAG_ACTIVITY_CLEAR_TOP),
            PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE)
        val disconnect = PendingIntent.getService(this, 1,
            Intent(this, BluetoothSessionService::class.java).setAction(DISCONNECT),
            PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE)
        return Notification.Builder(this, CHANNEL)
            .setSmallIcon(R.drawable.ic_bluetooth_connection)
            .setContentTitle(getString(R.string.connection_notification_title))
            .setContentText(message)
            .setContentIntent(open)
            .setCategory(Notification.CATEGORY_SERVICE)
            .setVisibility(Notification.VISIBILITY_PRIVATE)
            .setOnlyAlertOnce(true)
            .setOngoing(true)
            .addAction(Notification.Action.Builder(null, getString(R.string.connection_disconnect), disconnect).build())
            .build()
    }

    override fun dump(fd: FileDescriptor, writer: PrintWriter, args: Array<out String>?) {
        writer.println("session=$epoch state=$state authenticated=$authenticated foreground=$foreground observers=${listeners.size}")
    }

    override fun onDestroy() {
        destroying = true
        listeners.clear()
        pinForConnection = ""
        transport.close()
        super.onDestroy()
    }

    companion object {
        private const val CHANNEL = "dominion_connection"
        private const val NOTIFICATION_ID = 1
        private const val DISCONNECT = "es.iop.dominion.control.DISCONNECT"
        private const val TAG = "DominionSession"
    }
}
