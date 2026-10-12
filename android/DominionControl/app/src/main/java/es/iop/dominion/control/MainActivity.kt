package es.iop.dominion.control

import android.Manifest
import android.annotation.SuppressLint
import android.app.Activity
import android.app.AlertDialog
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothManager
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.provider.Settings
import android.text.InputFilter
import android.text.InputType
import android.text.Editable
import android.text.TextWatcher
import android.view.View
import android.view.WindowInsets
import android.widget.*
import org.json.JSONArray
import org.json.JSONObject

class MainActivity : Activity() {
    private val handler = Handler(Looper.getMainLooper())
    private lateinit var client: BluetoothClient
    private lateinit var connectionText: TextView
    private lateinit var statusText: TextView
    private lateinit var feedbackText: TextView
    private lateinit var pin: EditText
    private lateinit var newPin: EditText
    private lateinit var mode: Spinner
    private lateinit var form: LinearLayout
    private lateinit var territorial: LinearLayout
    private lateinit var missionBox: LinearLayout
    private lateinit var pointContainer: LinearLayout
    private lateinit var demo: CheckBox
    private lateinit var saveButton: Button
    private lateinit var readButton: Button
    private lateinit var pauseButton: Button
    private lateinit var resetButton: Button
    private val fields = linkedMapOf<String, EditText>()
    private val pointFields = mutableListOf<Pair<EditText, EditText>>()
    private var revision = 0
    private var authenticated = false
    private var loaded = false
    private var busy = false
    private var dirty = false
    private var rendering = false
    private var polling = false
    private var latestConfig: JSONObject? = null

    private val poll = object : Runnable {
        override fun run() {
            if (authenticated && !busy && !polling) {
                polling = true
                client.request("get") { reply, error ->
                    polling = false
                    if (error != null) showMessage(error, true)
                    else if (reply != null) receiveSnapshot(reply, false)
                }
            }
            handler.postDelayed(this, 2000)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        buildScreen()
        client = BluetoothClient { connected, text ->
            connectionText.text = text
            if (!connected) {
                authenticated = false
                busy = false
                polling = false
                setFormEnabled(false)
                statusText.setText(R.string.disconnected_session_continues)
            } else authenticate()
        }
    }

    override fun onStart() { super.onStart(); handler.postDelayed(poll, 2000) }
    override fun onStop() {
        handler.removeCallbacks(poll)
        if (::client.isInitialized) client.disconnect("Desconectado; vuelve a conectar al regresar")
        super.onStop()
    }
    override fun onDestroy() { client.close(); super.onDestroy() }

    private fun dp(value: Int) = (value * resources.displayMetrics.density).toInt()
    private fun text(value: String, size: Float = 15f, bold: Boolean = false) = TextView(this).apply {
        this.text = value
        textSize = size
        setTextColor(Color.rgb(20, 41, 56))
        if (bold) setTypeface(typeface, Typeface.BOLD)
        setPadding(0, dp(5), 0, dp(5))
    }

    private fun panel(parent: LinearLayout, title: String): LinearLayout {
        val panel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(16), dp(12), dp(16), dp(16))
            background = GradientDrawable().apply {
                setColor(Color.WHITE); cornerRadius = dp(16).toFloat()
            }
        }
        parent.addView(panel, LinearLayout.LayoutParams(-1, -2).apply { bottomMargin = dp(12) })
        panel.addView(text(title, 19f, true))
        return panel
    }

    private fun button(parent: LinearLayout, label: String, action: () -> Unit) = Button(this).apply {
        text = label
        isAllCaps = false
        minHeight = dp(48)
        setOnClickListener { action() }
        parent.addView(this, LinearLayout.LayoutParams(-1, -2))
    }

    private fun input(parent: LinearLayout, label: String, password: Boolean = false,
                      decimal: Boolean = false, limit: Int = 12): EditText {
        parent.addView(text(label))
        return EditText(this).apply {
            setSingleLine(true)
            inputType = InputType.TYPE_CLASS_NUMBER or
                (if (password) InputType.TYPE_NUMBER_VARIATION_PASSWORD else 0) or
                (if (decimal) InputType.TYPE_NUMBER_FLAG_DECIMAL else 0)
            filters = arrayOf(InputFilter.LengthFilter(limit))
            textSize = 17f
            isSaveEnabled = false
            parent.addView(this, LinearLayout.LayoutParams(-1, -2))
            addTextChangedListener(object : TextWatcher {
                override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) {}
                override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {
                    if (!rendering && loaded) dirty = true
                }
                override fun afterTextChanged(s: Editable?) {}
            })
        }
    }

    private fun buildScreen() {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(Color.rgb(237, 243, 246))
        }
        root.setOnApplyWindowInsetsListener { view, insets ->
            if (Build.VERSION.SDK_INT >= 30) {
                val bars = insets.getInsets(WindowInsets.Type.systemBars())
                view.setPadding(bars.left, bars.top, bars.right, bars.bottom)
            } else {
                @Suppress("DEPRECATION")
                view.setPadding(insets.systemWindowInsetLeft, insets.systemWindowInsetTop,
                    insets.systemWindowInsetRight, insets.systemWindowInsetBottom)
            }
            insets
        }
        val scroll = ScrollView(this)
        val content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL; setPadding(dp(16), dp(12), dp(16), dp(16))
        }
        root.addView(scroll, LinearLayout.LayoutParams(-1, -1))
        scroll.addView(content)
        content.addView(text("DOMINION CONTROL", 26f, true))
        content.addView(text("Configuración de campo · sin ordenador"))
        val connection = panel(content, "Conectar al maletín")
        connectionText = text("Empareja IOP-Dominion en los ajustes de Bluetooth")
        connection.addView(connectionText)
        pin = input(connection, "Código de administración", password = true, limit = 16)
        pin.setText(Protocol.DEFAULT_PIN)
        button(connection, "Conectar a un equipo emparejado") { chooseDevice() }
        button(connection, "Abrir ajustes Bluetooth") { startActivity(Intent(Settings.ACTION_BLUETOOTH_SETTINGS)) }
        button(connection, "Desconectar") { client.disconnect() }
        connection.addView(text("Código inicial: 246810. Puedes cambiarlo al guardar la configuración.", 13f))
        val status = panel(content, "Estado en directo")
        statusText = text("Conecta para consultar los puntos y la configuración")
        status.addView(statusText)
        pauseButton = button(status, "Pausar descarga") { command("pause") }
        resetButton = button(status, "Reiniciar sesión") {
            confirm("Reiniciar sesión", "Se perderá el progreso actual de todos los puntos y la captura local. La configuración se conserva.") {
                command("reset")
            }
        }
        form = panel(content, "Modo y parámetros")
        mode = Spinner(this)
        mode.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, Protocol.modes)
        form.addView(mode, LinearLayout.LayoutParams(-1, dp(56)))
        form.addView(text("Guionizada es el modo principal. KOTH y Rush tienen reglas parciales y se muestran como experimentales.", 13f))
        mode.onItemSelectedListener = object : AdapterView.OnItemSelectedListener {
            override fun onNothingSelected(parent: AdapterView<*>?) {}
            override fun onItemSelected(parent: AdapterView<*>?, view: View?, position: Int, id: Long) {
                if (!rendering && loaded && (mode.selectedItem as Mode).id != latestConfig?.optInt("mode")) dirty = true
                if (::missionBox.isInitialized) refreshModeFields()
            }
        }
        missionBox = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        form.addView(missionBox)
        fields["duration_ms"] = input(missionBox, "Descarga por punto (segundos; 900 = 15 minutos)", decimal = true)
        demo = CheckBox(this).apply { setText(R.string.demo_credentials) }
        missionBox.addView(demo)
        demo.setOnCheckedChangeListener { _, _ -> if (!rendering && loaded) dirty = true }
        pointContainer = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        missionBox.addView(pointContainer)
        button(missionBox, "Añadir punto") {
            if (pointFields.size < 8) { addPoint("", ""); dirty = true }
            else showMessage("Máximo 8 puntos", true)
        }
        button(missionBox, "Quitar último punto") {
            if (pointFields.size > 1) {
                pointFields.removeAt(pointFields.lastIndex)
                pointContainer.removeViewAt(pointContainer.childCount - 1)
                dirty = true
            }
        }
        territorial = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        form.addView(territorial)
        val integerFields = listOf("active_nodes" to "Nodos activos de radio (1–8)",
            "small_map" to "Umbral de mapa pequeño (1–8)", "tokens" to "Tokens del punto",
            "tickets" to "Tickets iniciales por equipo", "drain_step" to "Tickets drenados por intervalo")
        for ((key, label) in integerFields) fields[key] = input(territorial, label)
        val timeFields = listOf("capture_ms" to "Mantener para capturar (segundos)",
            "neutralize_ms" to "Mantener para neutralizar (segundos)", "token_ms" to "Duración de token (segundos)",
            "superiority_ms" to "Superioridad sostenida (segundos)", "warning_ms" to "Aviso previo (segundos; permite 0)",
            "drain_ms" to "Intervalo de drenado (segundos)")
        for ((key, label) in timeFields) fields[key] = input(territorial, label, decimal = true)
        newPin = input(form, "Nuevo código de administración (vacío = conservar)", password = true, limit = 16)
        feedbackText = text("")
        content.addView(feedbackText)
        readButton = button(content, "Leer configuración del maletín") {
            if (dirty) confirm("Descartar cambios", "Se sustituirán los campos por la configuración actual del maletín.") { readConfig(true) }
            else readConfig(true)
        }
        saveButton = button(content, "Guardar en ESP32 y reiniciar sesión") { saveConfig() }
        content.addView(text("Se guarda el modo elegido y sus parámetros al apagar. El progreso de la partida se borra al reiniciar. Cambiar ajustes no los replica a otros nodos LoRa.", 13f))
        setContentView(root)
        setFormEnabled(false)
    }

    private fun addPoint(coordinates: String, password: String) {
        val box = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        pointContainer.addView(box)
        val number = pointFields.size + 1
        val coordinate = input(box, "P$number · coordenadas numéricas", limit = 20)
        val key = input(box, "P$number · clave", password = true, limit = 12)
        coordinate.setText(coordinates); key.setText(password)
        pointFields.add(coordinate to key)
    }

    private fun refreshModeFields() {
        val scripted = (mode.selectedItem as Mode).id == 5
        missionBox.visibility = if (scripted) View.VISIBLE else View.GONE
        territorial.visibility = if (scripted) View.GONE else View.VISIBLE
        pauseButton.isEnabled = authenticated && !busy && scripted
    }

    private fun setFormEnabled(enabled: Boolean) {
        fun toggle(view: View) {
            view.isEnabled = enabled
            if (view is android.view.ViewGroup) for (i in 0 until view.childCount) toggle(view.getChildAt(i))
        }
        toggle(form)
        saveButton.isEnabled = enabled
        readButton.isEnabled = enabled
        resetButton.isEnabled = enabled
        pauseButton.isEnabled = enabled && (mode.selectedItem as Mode).id == 5
    }

    private fun showMessage(message: String, error: Boolean = false) {
        feedbackText.text = message
        feedbackText.setTextColor(if (error) Color.rgb(170, 43, 43) else Color.rgb(0, 110, 90))
    }

    private fun confirm(title: String, message: String, action: () -> Unit) {
        if (!authenticated) { showMessage("Conecta primero con el maletín", true); return }
        AlertDialog.Builder(this).setTitle(title).setMessage(message)
            .setNegativeButton("Cancelar", null).setPositiveButton("Continuar") { _, _ -> action() }.show()
    }

    private fun permissions(): Array<String> = if (Build.VERSION.SDK_INT >= 31)
        arrayOf(Manifest.permission.BLUETOOTH_CONNECT, Manifest.permission.BLUETOOTH_SCAN) else emptyArray()

    private fun chooseDevice() {
        if (permissions().any { checkSelfPermission(it) != PackageManager.PERMISSION_GRANTED }) {
            requestPermissions(permissions(), 100); return
        }
        selectPairedDevice()
    }

    override fun onRequestPermissionsResult(requestCode: Int, permissions: Array<out String>, grantResults: IntArray) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == 100) {
            if (grantResults.isNotEmpty() && grantResults.all { it == PackageManager.PERMISSION_GRANTED }) selectPairedDevice()
            else showMessage("Permite Dispositivos cercanos para conectar por Bluetooth", true)
        }
    }

    @SuppressLint("MissingPermission")
    private fun selectPairedDevice() {
        try {
            val adapter = getSystemService(BluetoothManager::class.java)?.adapter
            if (adapter == null) { showMessage("Este teléfono no tiene Bluetooth", true); return }
            if (!adapter.isEnabled) {
                startActivity(Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE)); return
            }
            val all = adapter.bondedDevices.sortedBy { it.name ?: it.address }
            val iop = all.filter { it.name?.startsWith("IOP-Dominion-") == true }
            val devices = if (iop.isNotEmpty()) iop else all
            if (devices.isEmpty()) {
                showMessage("Empareja primero el maletín desde los ajustes Bluetooth y vuelve aquí", true); return
            }
            AlertDialog.Builder(this).setTitle("Selecciona el maletín")
                .setItems(devices.map { "${it.name ?: "Sin nombre"}\n${it.address}" }.toTypedArray()) { _, index ->
                    if (dirty) AlertDialog.Builder(this).setTitle("Cambiar conexión")
                        .setMessage("Los cambios sin guardar se sustituirán por los del equipo seleccionado.")
                        .setNegativeButton("Cancelar", null).setPositiveButton("Conectar") { _, _ -> connect(adapter, devices[index]) }.show()
                    else connect(adapter, devices[index])
                }.show()
        } catch (_: SecurityException) { showMessage("Falta permiso Bluetooth; revisa los ajustes de la app", true) }
    }

    private fun connect(adapter: BluetoothAdapter, device: BluetoothDevice) {
        loaded = false; dirty = false; latestConfig = null
        client.connect(adapter, device)
    }

    private fun authenticate() {
        val code = pin.text.toString()
        if (!code.matches(Regex("[0-9]{6,16}"))) {
            client.disconnect("Introduce el código de administración de 6 a 16 cifras"); return
        }
        client.request("auth", JSONObject().put("pin", code)) { reply, error ->
            if (error != null) { client.disconnect(error); showMessage(error, true) }
            else if (reply != null) { authenticated = true; readConfig(true) }
        }
    }

    private fun readConfig(replaceDraft: Boolean) {
        if (!authenticated || busy) return
        busy = true; setFormEnabled(false)
        client.request("get") { reply, error ->
            busy = false
            if (reply != null) receiveSnapshot(reply, replaceDraft)
            if (error != null) showMessage(error, true)
            setFormEnabled(authenticated && loaded)
        }
    }

    private fun receiveSnapshot(reply: JSONObject, replaceDraft: Boolean) {
        try {
            val remoteRevision = reply.getInt("revision")
            val config = reply.optJSONObject("config")
            if (config != null && (replaceDraft || !loaded)) {
                loadConfig(config)
                revision = remoteRevision
                latestConfig = JSONObject(config.toString())
                dirty = false; loaded = true
                showMessage("N${reply.getInt("node_id")} · revisión $revision · " +
                    if (reply.getBoolean("persisted")) "guardada en ESP32" else "configuración en RAM")
            } else if (loaded && remoteRevision != revision) {
                showMessage("La configuración cambió en el maletín. Lee la configuración antes de guardar.", true)
            }
            val status = reply.getJSONObject("status")
            val points = status.getJSONArray("points")
            val rows = mutableListOf("N${reply.getInt("node_id")} · " +
                if (status.getBoolean("radio_ready")) "LoRa disponible" else "LoRa no disponible")
            if (config?.getInt("mode") == 5 || (mode.selectedItem as Mode).id == 5) {
                rows += "${status.getInt("completed")}/${points.length()} puntos completados"
                for (index in 0 until points.length()) {
                    val point = points.getJSONObject(index)
                    val seconds = (point.getLong("remaining_ms") + 999) / 1000
                    rows += "P${index + 1} · ${Protocol.pointState(point.getInt("state"))} · %02d:%02d".format(seconds / 60, seconds % 60)
                }
            } else rows += "Captura: ${status.getString("capture_state")}"
            if (status.getBoolean("locked")) rows += "Configuración bloqueada por el organizador"
            statusText.text = rows.joinToString("\n")
        } catch (error: Exception) { showMessage("Respuesta incompatible: ${error.message}", true) }
    }

    private fun loadConfig(config: JSONObject) {
        Protocol.validateConfig(config)
        rendering = true
        try {
            mode.setSelection(Protocol.modes.indexOfFirst { it.id == config.getInt("mode") })
            for ((key, view) in fields) {
                if (key == "duration_ms") continue
                view.setText(if (key.endsWith("_ms")) Protocol.millisToSeconds(config.getLong(key)) else config.getInt(key).toString())
            }
            val mission = config.getJSONObject("mission")
            fields.getValue("duration_ms").setText(Protocol.millisToSeconds(mission.getLong("duration_ms")))
            demo.isChecked = mission.getBoolean("demo")
            pointContainer.removeAllViews(); pointFields.clear()
            val points = mission.getJSONArray("points")
            for (index in 0 until points.length()) {
                val point = points.getJSONObject(index)
                addPoint(point.getString("coordinates"), point.getString("password"))
            }
            newPin.setText("")
            refreshModeFields()
        } finally { rendering = false }
    }

    private fun collectConfig(): JSONObject {
        val config = JSONObject(latestConfig?.toString() ?: throw IllegalArgumentException("Lee primero la configuración"))
        config.put("mode", (mode.selectedItem as Mode).id)
        for ((key, view) in fields) {
            if (key == "duration_ms") continue
            val value = view.text.toString()
            config.put(key, if (key.endsWith("_ms")) {
                if (key == "warning_ms" && value.trim().toBigDecimalOrNull()?.compareTo(java.math.BigDecimal.ZERO) == 0) 0L
                else Protocol.secondsToMillis(value)
            } else value.toIntOrNull() ?: throw IllegalArgumentException("Campo vacío o inválido: $key"))
        }
        val points = JSONArray()
        pointFields.forEach { (coordinates, key) -> points.put(JSONObject()
            .put("coordinates", coordinates.text.toString()).put("password", key.text.toString())) }
        config.put("mission", JSONObject().put("duration_ms", Protocol.secondsToMillis(fields.getValue("duration_ms").text.toString()))
            .put("demo", demo.isChecked).put("points", points))
        if (newPin.text.isNotEmpty()) config.put("admin_pin", newPin.text.toString())
        Protocol.validateConfig(config)
        return config
    }

    private fun saveConfig() {
        if (!authenticated || busy || !loaded) return
        val config = try { collectConfig() }
        catch (error: Exception) { showMessage(error.message ?: "Revisa los campos", true); return }
        confirm("Guardar configuración", "Se guardará en el ESP32 y se reiniciará el progreso de la sesión. Pausa primero cualquier descarga activa.") {
            busy = true; setFormEnabled(false)
            client.request("set", JSONObject().put("base_revision", revision).put("config", config)) { reply, error ->
                busy = false
                if (reply != null) {
                    if (config.has("admin_pin")) pin.setText(config.getString("admin_pin"))
                    receiveSnapshot(reply, true)
                    showMessage("Configuración guardada en ESP32. Sesión reiniciada.")
                } else showMessage(error ?: "No se pudo guardar", true)
                setFormEnabled(authenticated && loaded)
            }
        }
    }

    private fun command(op: String) {
        if (!authenticated || busy) return
        busy = true; setFormEnabled(false)
        client.request(op) { reply, error ->
            busy = false
            if (reply != null) { receiveSnapshot(reply, false); showMessage(if (op == "pause") "Descarga pausada" else "Sesión reiniciada") }
            else showMessage(error ?: "Operación sin confirmar", true)
            setFormEnabled(authenticated && loaded)
        }
    }
}
