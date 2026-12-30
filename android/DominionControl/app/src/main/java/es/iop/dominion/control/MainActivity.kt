package es.iop.dominion.control

import android.Manifest
import android.annotation.SuppressLint
import android.app.Activity
import android.app.AlertDialog
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothManager
import android.content.Intent
import android.content.ComponentName
import android.content.Context
import android.content.ServiceConnection
import android.content.pm.PackageManager
import android.content.res.ColorStateList
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.graphics.drawable.RippleDrawable
import android.graphics.drawable.StateListDrawable
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import android.os.IBinder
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
    private enum class ButtonStyle { Standard, Primary, Blue, Red }

    private val handler = Handler(Looper.getMainLooper())
    private lateinit var client: BluetoothSessionService
    private var bound = false
    private var binding = false
    private lateinit var connectionText: TextView
    private lateinit var statusText: TextView
    private lateinit var freshnessText: TextView
    private lateinit var telemetryContainer: LinearLayout
    private lateinit var usaButton: Button
    private lateinit var espButton: Button
    private val telemetryRows = mutableListOf<Pair<TextView, ProgressBar>>()
    private val armyNameFields = mutableListOf<EditText>()
    private var liveSupported = false
    private var lastTelemetryAt = 0L
    private var actualMode = 0
    private var downloading = false
    private lateinit var feedbackText: TextView
    private lateinit var pin: EditText
    private lateinit var newPin: EditText
    private lateinit var mode: Spinner
    private lateinit var form: LinearLayout
    private lateinit var territorial: LinearLayout
    private lateinit var relayHint: TextView
    private lateinit var missionBox: LinearLayout
    private lateinit var pointContainer: LinearLayout
    private lateinit var demo: CheckBox
    private lateinit var saveButton: Button
    private lateinit var readButton: Button
    private lateinit var pauseButton: Button
    private lateinit var resetButton: Button
    private val fields = linkedMapOf<String, EditText>()
    private data class PointFields(val name: EditText, val coordinates: EditText, val password: EditText)
    private val pointFields = mutableListOf<PointFields>()
    private var missionUiVersion = 0
    private var revision = 0
    private var authenticated = false
    private var loaded = false
    private var busy = false
    private var dirty = false
    private var rendering = false
    private var polling = false
    private lateinit var updateButton: Button
    private var otaProfile = ""
    private var selectedPackage: android.net.Uri? = null
    private var latestConfig: JSONObject? = null

    private val poll = object : Runnable {
        override fun run() {
            if (authenticated && !client.updating && !busy && !polling) {
                polling = true
                client.request(if (liveSupported) "status" else "get") { reply, error ->
                    polling = false
                    if (error != null) showMessage(error, true)
                    else if (reply != null) receiveSnapshot(reply, false)
                }
            }
            updateFreshness()
            handler.postDelayed(this, if (liveSupported) 500 else 2000)
        }
    }

    private val sessionListener: (Boolean, String) -> Unit = { ready, text ->
        val wasAuthenticated = authenticated
        connectionText.text = text
        authenticated = ready
        updateButton.isEnabled = ready && !client.updating && otaProfile.isNotEmpty()
        if (!ready) {
            otaProfile = ""
            busy = false
            polling = false
            setFormEnabled(false)
            lastTelemetryAt = 0
            updateFreshness()
            statusText.setText(R.string.disconnected_session_continues)
        } else if (!client.updating && !wasAuthenticated) readConfig(!loaded)
    }

    private val serviceConnection = object : ServiceConnection {
        override fun onServiceConnected(name: ComponentName?, binder: IBinder?) {
            if (!binding) return
            client = (binder as BluetoothSessionService.LocalBinder).session()
            bound = true
            client.addListener(sessionListener)
        }
        override fun onServiceDisconnected(name: ComponentName?) {
            bound = false
            sessionListener(false, "Servicio Bluetooth detenido; vuelve a conectar")
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        buildScreen()
    }

    override fun onStart() {
        super.onStart()
        binding = bindService(Intent(this, BluetoothSessionService::class.java), serviceConnection, Context.BIND_AUTO_CREATE)
        handler.postDelayed(poll, 500)
    }

    override fun onStop() {
        handler.removeCallbacks(poll)
        if (binding) {
            if (bound) client.removeListener(sessionListener)
            unbindService(serviceConnection)
            binding = false
            bound = false
        }
        authenticated = false // Solo la UI; la sesion sigue autenticada en el servicio.
        super.onStop()
    }

    private fun dp(value: Int) = (value * resources.displayMetrics.density).toInt()

    private fun surface(fill: Int, stroke: Int? = null, radius: Int = 6) = GradientDrawable().apply {
        setColor(getColor(fill))
        cornerRadius = dp(radius).toFloat()
        if (stroke != null) setStroke(dp(1), getColor(stroke))
    }

    private fun text(value: String, size: Float = 15f, bold: Boolean = false) = TextView(this).apply {
        this.text = value
        textSize = size
        setTextColor(getColor(R.color.field_ink))
        if (bold) setTypeface(typeface, Typeface.BOLD)
        setPadding(0, dp(5), 0, dp(5))
    }

    private fun panel(parent: LinearLayout, title: String): LinearLayout {
        val panel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(16), dp(12), dp(16), dp(16))
            background = surface(R.color.field_paper, R.color.field_border, 8)
        }
        parent.addView(panel, LinearLayout.LayoutParams(-1, -2).apply { bottomMargin = dp(12) })
        panel.addView(text(title, 20f, true).apply {
            typeface = Typeface.create("sans-serif-condensed", Typeface.BOLD)
        })
        panel.addView(View(this).apply { setBackgroundResource(R.color.field_sand) },
            LinearLayout.LayoutParams(dp(26), dp(2)).apply { bottomMargin = dp(7) })
        return panel
    }

    private fun button(parent: LinearLayout, label: String, style: ButtonStyle = ButtonStyle.Standard,
                       action: () -> Unit) = Button(this).apply {
        val fill = when (style) {
            ButtonStyle.Primary -> R.color.field_olive
            ButtonStyle.Blue -> R.color.field_blue
            ButtonStyle.Red -> R.color.field_red
            ButtonStyle.Standard -> R.color.field_tint
        }
        val standard = style == ButtonStyle.Standard
        val border = if (standard) R.color.field_border else fill
        val disabled = intArrayOf(-android.R.attr.state_enabled)
        val content = StateListDrawable().apply {
            addState(disabled, surface(R.color.field_disabled, R.color.field_border))
            addState(intArrayOf(android.R.attr.state_focused), surface(fill, R.color.field_focus))
            addState(intArrayOf(), surface(fill, border))
        }
        backgroundTintList = null
        background = RippleDrawable(
            ColorStateList.valueOf(if (standard) 0x25425636 else 0x38E0BE77),
            content, surface(R.color.field_paper)
        )
        stateListAnimator = null
        setTextColor(ColorStateList(arrayOf(disabled, intArrayOf()), intArrayOf(
            getColor(R.color.field_muted), getColor(if (standard) R.color.field_ink else R.color.field_paper)
        )))
        typeface = Typeface.create("sans-serif-medium", Typeface.NORMAL)
        text = label
        isAllCaps = false
        minHeight = dp(48)
        setPadding(dp(13), dp(9), dp(13), dp(9))
        setOnClickListener { action() }
        parent.addView(this, LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(6) })
    }

    private fun header(parent: LinearLayout) {
        val masthead = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            background = surface(R.color.field_graphite, radius = 8)
            setPadding(dp(18), dp(16), dp(18), dp(16))
        }
        masthead.addView(IberianWordmarkView(this), LinearLayout.LayoutParams(-1, dp(56)))
        masthead.addView(text("Dominion Control", 30f, true).apply {
            typeface = Typeface.create("sans-serif-condensed", Typeface.BOLD)
            setTextColor(getColor(R.color.field_paper))
        }, LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(7) })
        masthead.addView(View(this).apply { setBackgroundResource(R.color.field_sand) },
            LinearLayout.LayoutParams(dp(36), dp(3)))
        parent.addView(masthead, LinearLayout.LayoutParams(-1, -2).apply { bottomMargin = dp(13) })
    }

    private fun input(parent: LinearLayout, label: String, password: Boolean = false,
                      decimal: Boolean = false, limit: Int = 12, alpha: Boolean = false): EditText {
        parent.addView(text(label))
        return EditText(this).apply {
            setSingleLine(true)
            inputType = if (alpha) InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_FLAG_CAP_CHARACTERS else InputType.TYPE_CLASS_NUMBER or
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
            setBackgroundColor(getColor(R.color.field_graphite))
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
        val scroll = ScrollView(this).apply { setBackgroundResource(R.color.field_background) }
        val content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL; setPadding(dp(16), dp(12), dp(16), dp(16))
        }
        root.addView(scroll, LinearLayout.LayoutParams(-1, -1))
        scroll.addView(content)
        header(content)
        val connection = panel(content, "Conectar al maletín")
        connectionText = text("Empareja IOP-Dominion en los ajustes de Bluetooth")
        connection.addView(connectionText)
        pin = input(connection, "Código de administración", password = true, limit = 16)
        pin.setText(Protocol.DEFAULT_PIN)
        button(connection, "Conectar a un equipo emparejado", ButtonStyle.Primary) { chooseDevice() }
        button(connection, "Abrir ajustes Bluetooth") { startActivity(Intent(Settings.ACTION_BLUETOOTH_SETTINGS)) }
        button(connection, "Desconectar") { if (bound) client.disconnect() }
        updateButton = button(connection, "Actualizar firmware del maletín") {
            val picker = Intent(Intent.ACTION_OPEN_DOCUMENT).setType("*/*")
                .addCategory(Intent.CATEGORY_OPENABLE)
            startActivityForResult(picker, 102)
        }
        updateButton.isEnabled = false
        connection.addView(text(getString(R.string.connection_background_hint), 13f))
        connection.addView(text("Código inicial: 246810. Puedes cambiarlo al guardar la configuración.", 13f))
        val status = panel(content, "Estado en directo")
        statusText = text("Conecta para consultar los puntos y la configuración")
        status.addView(statusText)
        freshnessText = text("Sin telemetría", 13f)
        status.addView(freshnessText)
        telemetryContainer = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        usaButton = button(status, "Seleccionar USA · azul", ButtonStyle.Blue) { command("select_army", JSONObject().put("army", "USA")) }
        espButton = button(status, "Seleccionar ESP · rojo", ButtonStyle.Red) { command("select_army", JSONObject().put("army", "ESP")) }
        status.addView(text("Selecciona primero el bando; después introduce coordenadas y clave en el teclado del maletín. Si hay una descarga, pausa antes de cambiar de bando.", 13f))
        pauseButton = button(status, "Pausar descarga") { command("pause") }
        resetButton = button(status, "Reiniciar sesión") {
            confirm("Reiniciar sesión", "Se perderá el progreso actual de todos los puntos y la captura local. La configuración se conserva.") {
                command("reset")
            }
        }
        status.addView(telemetryContainer)
        form = panel(content, "Modo y parámetros")
        mode = Spinner(this)
        mode.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, Protocol.modes)
        form.addView(mode, LinearLayout.LayoutParams(-1, dp(56)))
        form.addView(text("Usa el mismo perfil en todos los puntos de los modos de radio. Rey de la colina y Rush requieren firmware 1.5 o posterior.", 13f))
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
        missionBox.addView(text("En el maletín: elige 1 USA (azul) o 2 ESP (rojo), confirma con # e introduce coordenadas y clave. El pulsador rival pausa la descarga conservando el progreso de ese bando y posición.", 13f))
        armyNameFields.add(input(missionBox, "Nombre operativo USA / azul (ej. USOCOM)", limit = 16, alpha = true))
        armyNameFields.add(input(missionBox, "Nombre operativo ESP / rojo (ej. MOE)", limit = 16, alpha = true))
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
        relayHint = text("100 puntos por equipo y nodo. El árbitro prepara la misma partida en ambos maletines antes de que los jugadores intercambien cuatro códigos.", 13f)
        relayHint.visibility = View.GONE
        form.addView(relayHint)
        val integerFields = listOf("active_nodes" to "Nodos activos de radio (1–8)",
            "small_map" to "Umbral de mapa pequeño (1–8)", "tokens" to "Tokens del punto",
            "tickets" to "Tickets iniciales por equipo", "drain_step" to "Tickets drenados por intervalo")
        for ((key, label) in integerFields) fields[key] = input(territorial, label)
        val timeFields = listOf("capture_ms" to "Mantener para capturar (segundos)",
            "neutralize_ms" to "Mantener para neutralizar (segundos)", "token_ms" to "Duración de token (segundos)",
            "superiority_ms" to "Superioridad sostenida (segundos)", "warning_ms" to "Aviso previo (segundos; permite 0)",
            "drain_ms" to "Intervalo de drenado (segundos)")
        for ((key, label) in timeFields) fields[key] = input(territorial, label, decimal = true)
        val hillOptions = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        val rushOptions = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        territorial.addView(hillOptions)
        territorial.addView(rushOptions)
        fields["hill_hold_ms"] = input(hillOptions, "Tiempo de control para ganar (segundos)", decimal = true)
        fields["rush_duration_ms"] = input(rushOptions, "Tiempo límite de Rush (segundos)", decimal = true)
        newPin = input(form, "Nuevo código de administración (vacío = conservar)", password = true, limit = 16)
        feedbackText = text("")
        content.addView(feedbackText)
        readButton = button(content, "Leer configuración del maletín") {
            if (dirty) confirm("Descartar cambios", "Se sustituirán los campos por la configuración actual del maletín.") { readConfig(true) }
            else readConfig(true)
        }
        saveButton = button(content, "Guardar en ESP32 y reiniciar sesión", ButtonStyle.Primary) { saveConfig() }
        content.addView(text("Se guarda el modo elegido y sus parámetros al apagar. El progreso de la partida se borra al reiniciar. Cambiar ajustes no los replica a otros nodos LoRa.", 13f))
        setContentView(root)
        setFormEnabled(false)
    }

    private fun addPoint(coordinates: String, password: String, name: String = "") {
        val box = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        pointContainer.addView(box)
        val number = pointFields.size + 1
        val label = input(box, "P$number · nombre del lugar (máx. 16, sin acentos)", limit = 16, alpha = true)
        val coordinate = input(box, "P$number · coordenadas numéricas", limit = 20)
        val key = input(box, "P$number · clave", password = true, limit = 12)
        label.setText(name.ifBlank { "P$number" })
        label.isEnabled = missionUiVersion >= 3
        coordinate.setText(coordinates); key.setText(password)
        pointFields.add(PointFields(label, coordinate, key))
    }

    private fun refreshModeFields() {
        val selected = (mode.selectedItem as Mode).id
        missionBox.visibility = if (selected == 5) View.VISIBLE else View.GONE
        territorial.visibility = if (selected == 5 || selected == 6) View.GONE else View.VISIBLE
        fields["hill_hold_ms"]?.let { (it.parent as View).visibility = if (selected == 3) View.VISIBLE else View.GONE }
        fields["rush_duration_ms"]?.let { (it.parent as View).visibility = if (selected == 4) View.VISIBLE else View.GONE }
        relayHint.visibility = if (selected == 6) View.VISIBLE else View.GONE
        updateMissionActions()
    }

    private fun setFormEnabled(enabled: Boolean) {
        fun toggle(view: View) {
            view.isEnabled = enabled
            if (view is android.view.ViewGroup) for (i in 0 until view.childCount) toggle(view.getChildAt(i))
        }
        toggle(form)
        pointFields.forEach { it.name.isEnabled = enabled && missionUiVersion >= 3 }
        saveButton.isEnabled = enabled
        readButton.isEnabled = enabled
        resetButton.isEnabled = enabled
        updateMissionActions()
    }

    private fun showMessage(message: String, error: Boolean = false) {
        feedbackText.text = message
        feedbackText.setTextColor(getColor(if (error) R.color.field_red else R.color.field_olive))
    }

    private fun confirm(title: String, message: String, action: () -> Unit) {
        if (!authenticated) { showMessage("Conecta primero con el maletín", true); return }
        AlertDialog.Builder(this).setTitle(title).setMessage(message)
            .setNegativeButton("Cancelar", null).setPositiveButton("Continuar") { _, _ -> action() }.show()
    }

    private fun permissions(): Array<String> = if (Build.VERSION.SDK_INT >= 31)
        arrayOf(Manifest.permission.BLUETOOTH_CONNECT, Manifest.permission.BLUETOOTH_SCAN) else emptyArray()

    private fun chooseDevice() {
        if (bound && client.updating) return
        if (permissions().any { checkSelfPermission(it) != PackageManager.PERMISSION_GRANTED }) {
            requestPermissions(permissions(), 100); return
        }
        selectPairedDevice()
    }

    @Deprecated("API de resultado de Activity")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode == 102 && resultCode == RESULT_OK) {
            selectedPackage = data?.data
            confirmFirmware()
        }
    }

    private fun confirmFirmware() {
        val uri = selectedPackage ?: return
        if (!bound || !authenticated || otaProfile.isEmpty() || client.updating) return
        selectedPackage = null
        val profile = otaProfile
        confirm("Actualizar $profile", "El maletín verificará la firma y se reiniciará. Se perderá el progreso de la partida. Mantén el maletín alimentado.") {
            if (bound && authenticated && otaProfile == profile) client.updateFirmware(uri, profile)
        }
    }

    override fun onRequestPermissionsResult(requestCode: Int, permissions: Array<out String>, grantResults: IntArray) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == 101 && bound) client.refreshNotification()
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
        if (!bound) { showMessage("El servicio Bluetooth se está iniciando; inténtalo de nuevo", true); return }
        val code = pin.text.toString()
        if (!code.matches(Regex("[0-9]{6,16}"))) {
            showMessage("Introduce el código de administración de 6 a 16 cifras", true); return
        }
        loaded = false; dirty = false; latestConfig = null
        client.connect(adapter, device, code)
        requestNotificationPermission()
    }

    private fun requestNotificationPermission() {
        if (Build.VERSION.SDK_INT < 33 ||
            checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) == PackageManager.PERMISSION_GRANTED) return
        val preferences = getSharedPreferences("ui_permissions", MODE_PRIVATE)
        if (preferences.getBoolean("notification_requested", false)) return
        preferences.edit().putBoolean("notification_requested", true).apply()
        requestPermissions(arrayOf(Manifest.permission.POST_NOTIFICATIONS), 101)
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
            if (reply.optString("op") == "get") {
                otaProfile = reply.optString("ota_profile")
                updateButton.isEnabled = authenticated && !client.updating && otaProfile.isNotEmpty()
                updateButton.text = if (otaProfile.isEmpty()) "Firmware antiguo · primera carga por USB"
                                    else "Actualizar firmware del maletín"
                confirmFirmware()
            }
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
            missionUiVersion = reply.optInt("mission_ui", 0)
            liveSupported = missionUiVersion >= 2
            renderTelemetry(reply)

        } catch (error: Exception) { showMessage("Respuesta incompatible: ${error.message}", true) }
    }

    private fun updateMissionActions() {
        val fresh = lastTelemetryAt != 0L && SystemClock.elapsedRealtime() - lastTelemetryAt < 2000
        val allowed = authenticated && loaded && !busy && actualMode == 5 && fresh
        pauseButton.isEnabled = allowed
        usaButton.isEnabled = allowed && liveSupported && !downloading
        espButton.isEnabled = allowed && liveSupported && !downloading
    }

    private fun updateFreshness() {
        if (!::freshnessText.isInitialized) return
        val age = if (lastTelemetryAt == 0L) Long.MAX_VALUE else SystemClock.elapsedRealtime() - lastTelemetryAt
        freshnessText.text = when {
            !authenticated || age == Long.MAX_VALUE -> "Sin telemetría · conecta con el maletín"
            !liveSupported -> "Firmware anterior: actualiza el ESP32 para selección de bando y telemetría en directo"
            age >= 2000 -> "TELEMETRÍA SIN ACTUALIZAR · última muestra hace ${age / 1000} s"
            else -> "EN DIRECTO · actualización cada 0,5 s · última muestra hace ${age / 1000.0} s"
        }
        val freshnessColor = when {
            !authenticated || age == Long.MAX_VALUE -> R.color.field_muted
            age >= 2000 || !liveSupported -> R.color.field_red
            else -> R.color.field_olive
        }
        freshnessText.setTextColor(getColor(freshnessColor))
        updateMissionActions()
    }

    private fun renderTelemetry(reply: JSONObject) {
        val status = reply.getJSONObject("status")
        actualMode = status.optInt("mode", reply.optJSONObject("config")?.optInt("mode", actualMode) ?: actualMode)
        val sample = if (actualMode == 5) Protocol.telemetry(status,
            reply.optJSONObject("config")?.optJSONObject("mission")?.optJSONArray("points")) else emptyList()
        downloading = sample.any { it.state == 1 }
        val selected = status.optString("army", "USA")
        val armyName = status.optString("army_name", selected)
        val active = status.optInt("active_point", -1)
        val rows = mutableListOf("N${reply.getInt("node_id")} · ${reply.optString("firmware", "firmware anterior")}")
        rows += if (actualMode == 5) {
            if (active >= 0) "$armyName ($selected) descargando datos · ${sample.firstOrNull { it.army == selected && it.index == active }?.location ?: "P${active + 1}"}"
            else "$armyName ($selected) seleccionado · sin descarga activa"
        } else "Captura: ${status.getString("capture_state")}"
        if (actualMode == 6) {
            val match = status.optLong("conquest_match")
            if (match == 0L) rows += "Partida sin configurar"
            else {
                rows += "Partida $match · azul ${status.optInt("blue_points")} · rojo ${status.optInt("red_points")}"
                val required = status.optInt("relay_required")
                if (required != 0) rows += "Pendiente el código $required del otro nodo"
                if (status.optString("conquest_winner") in listOf("BLUE", "RED"))
                    rows += "Victoria de ${if (status.optString("conquest_winner") == "BLUE") "azul" else "rojo"}"
                if (status.optBoolean("conquest_storage_error")) rows += "Progreso pausado por fallo al guardar"
            }
        }
        if (actualMode == 3 && status.has("blue_hold_ms"))
            rows += "Colina · azul ${status.optLong("blue_hold_ms") / 1000} s · rojo ${status.optLong("red_hold_ms") / 1000} s"
        if (actualMode == 4 && status.has("rush_remaining_ms")) {
            rows += "Rush · sectores tomados ${status.optInt("rush_sectors_taken")} · quedan ${(status.optLong("rush_remaining_ms") + 999) / 1000} s"
            if (!status.optBoolean("mode_running") && status.optString("winner") == "NONE")
                rows += "Partida en pausa · comprobando nodos"
        }
        when (status.optString("winner")) {
            "BLUE" -> rows += "Victoria de azul"
            "RED" -> rows += "Victoria de rojo"
        }
        rows += "LoRa: ${if (status.getBoolean("radio_ready")) "disponible" else "no disponible"} · LCD: ${if (status.optBoolean("display_ready")) "disponible" else "no disponible"}"
        if (status.has("sample_ms")) rows += "Tiempo encendido: ${status.getLong("sample_ms") / 1000} s"
        if (status.getBoolean("locked")) rows += "Configuración bloqueada por el organizador"
        statusText.text = rows.joinToString("\n")
        if (actualMode == 5) {
            if (telemetryRows.size != sample.size) {
                telemetryContainer.removeAllViews(); telemetryRows.clear()
                repeat(sample.size) {
                    val label = text("", 14f)
                    val bar = ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal).apply { max = 100 }
                    telemetryContainer.addView(label)
                    telemetryContainer.addView(bar, LinearLayout.LayoutParams(-1, dp(12)))
                    telemetryRows.add(label to bar)
                }
            }
            sample.forEachIndexed { index, point ->
                val seconds = (point.remainingMs + 999) / 1000
                telemetryRows[index].first.text = getString(R.string.point_telemetry,
                    point.name, point.army, point.location, Protocol.pointState(point.state),
                    seconds / 60, seconds % 60, point.percent)
                telemetryRows[index].second.progress = point.percent
                telemetryRows[index].second.progressTintList = ColorStateList.valueOf(
                    getColor(if (point.army == "USA") R.color.field_blue else R.color.field_red)
                )
            }
        } else { telemetryContainer.removeAllViews(); telemetryRows.clear() }
        lastTelemetryAt = SystemClock.elapsedRealtime()
        updateFreshness()
    }

    private fun loadConfig(config: JSONObject) {
        Protocol.validateConfig(config)
        rendering = true
        try {
            mode.setSelection(Protocol.modes.indexOfFirst { it.id == config.getInt("mode") })
            for ((key, view) in fields) {
                if (key == "duration_ms") continue
                val timedDefault = Protocol.timedModeFields[key]
                view.setText(if (timedDefault != null) Protocol.millisToSeconds(config.optLong(key, timedDefault))
                    else if (key.endsWith("_ms")) Protocol.millisToSeconds(config.getLong(key))
                    else config.getInt(key).toString())
            }
            val mission = config.getJSONObject("mission")
            fields.getValue("duration_ms").setText(Protocol.millisToSeconds(mission.getLong("duration_ms")))
            demo.isChecked = mission.getBoolean("demo")
            val names = mission.optJSONArray("army_names")
            armyNameFields[0].setText(names?.optString(0, "USOCOM") ?: "USOCOM")
            armyNameFields[1].setText(names?.optString(1, "MOE") ?: "MOE")
            pointContainer.removeAllViews(); pointFields.clear()
            val points = mission.getJSONArray("points")
            for (index in 0 until points.length()) {
                val point = points.getJSONObject(index)
                addPoint(point.getString("coordinates"), point.getString("password"), point.optString("name", "P${index + 1}"))
            }
            newPin.setText("")
            refreshModeFields()
        } finally { rendering = false }
    }

    private fun collectConfig(): JSONObject {
        val config = JSONObject(latestConfig?.toString() ?: throw IllegalArgumentException("Lee primero la configuración"))
        val selected = (mode.selectedItem as Mode).id
        require(selected !in listOf(3, 4) || config.has("hill_hold_ms") && config.has("rush_duration_ms")) {
            "Actualiza el maletín a firmware 1.5 o posterior para jugar este modo."
        }
        config.put("mode", selected)
        for ((key, view) in fields) {
            if (key == "duration_ms") continue
            if (key in Protocol.timedModeFields && !config.has(key)) continue
            val value = view.text.toString()
            config.put(key, if (key.endsWith("_ms")) {
                if (key == "warning_ms" && value.trim().toBigDecimalOrNull()?.compareTo(java.math.BigDecimal.ZERO) == 0) 0L
                else Protocol.secondsToMillis(value)
            } else value.toIntOrNull() ?: throw IllegalArgumentException("Campo vacío o inválido: $key"))
        }
        if (config.getInt("mode") == 6) config.put("active_nodes", 2)
        val points = JSONArray()
        pointFields.forEachIndexed { index, point ->
            val value = JSONObject().put("coordinates", point.coordinates.text.toString())
                .put("password", point.password.text.toString())
            if (missionUiVersion >= 3) value.put("name", point.name.text.toString().trim().ifBlank { "P${index + 1}" })
            points.put(value)
        }
        config.put("mission", JSONObject().put("duration_ms", Protocol.secondsToMillis(fields.getValue("duration_ms").text.toString()))
            .put("demo", demo.isChecked).put("points", points)
            .put("army_names", JSONArray().put(armyNameFields[0].text.toString().trim()).put(armyNameFields[1].text.toString().trim())))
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

    private fun command(op: String, fields: JSONObject = JSONObject()) {
        if (!authenticated || busy) return
        busy = true; setFormEnabled(false)
        client.request(op, fields) { reply, error ->
            busy = false
            if (reply != null) { receiveSnapshot(reply, false); showMessage(when (op) { "pause" -> "Descarga pausada"; "select_army" -> "Bando preparado. Introduce coordenadas y clave en el maletín."; else -> "Sesión reiniciada" }) }
            else showMessage(error ?: "Operación sin confirmar", true)
            setFormEnabled(authenticated && loaded)
        }
    }
}
