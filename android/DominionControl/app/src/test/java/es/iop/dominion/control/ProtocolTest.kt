package es.iop.dominion.control

import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test
import java.io.ByteArrayInputStream
import java.io.IOException

class ProtocolTest {
    @Test fun otaPackageChecksTargetLengthAndDigest() {
        val image = byteArrayOf(0xe9.toByte(), 1, 2)
        val hash = java.security.MessageDigest.getInstance("SHA-256").digest(image)
            .joinToString("") { "%02x".format(it) }
        val header = JSONObject().put("profile", "field_dominion").put("size", 3)
            .put("sig", "test").put("sha256", hash)
        val bytes = (header.toString() + "\n").toByteArray() + image
        assertArrayEquals(image, FirmwarePackage.read(bytes.inputStream(), "field_dominion").image)
        assertThrows(IllegalArgumentException::class.java) { FirmwarePackage.read(bytes.inputStream(), "node2") }
        assertThrows(IOException::class.java) { FirmwarePackage.read(bytes.copyOf(bytes.size - 1).inputStream(), "field_dominion") }
        bytes[bytes.lastIndex] = 9
        assertThrows(IllegalArgumentException::class.java) { FirmwarePackage.read(bytes.inputStream(), "field_dominion") }
    }

    private fun config() = JSONObject("""
        {"mode":5,"active_nodes":3,"small_map":3,"capture_ms":8000,"neutralize_ms":8000,
         "token_ms":9000,"tokens":100,"superiority_ms":30000,"warning_ms":5000,
         "tickets":100,"drain_step":1,"drain_ms":5000,
         "mission":{"duration_ms":900000,"demo":true,"points":[
           {"coordinates":"00101","password":"0011"},
           {"coordinates":"202","password":"2222"},
           {"coordinates":"303","password":"3333"}]}}
    """)

    @Test fun scriptedMissionIsMainModeAndLeadingZerosArePreserved() {
        assertEquals(5, Protocol.modes.first().id)
        val value = config()
        Protocol.validateConfig(value)
        val frame = Protocol.request(1, "set", JSONObject().put("base_revision", 1).put("config", value))
        assertEquals("00101", frame.getJSONObject("config").getJSONObject("mission")
            .getJSONArray("points").getJSONObject(0).getString("coordinates"))
        assertEquals(1, frame.getInt("v"))
    }

    @Test fun secondsAreConvertedWithoutFloatingPointRounding() {
        assertEquals(900000L, Protocol.secondsToMillis("900"))
        assertEquals(1250L, Protocol.secondsToMillis("1,25"))
        assertEquals("1.25", Protocol.millisToSeconds(1250))
        for (value in listOf("0", "-1", "86401", "1.0001", "")) {
            assertThrows(IllegalArgumentException::class.java) { Protocol.secondsToMillis(value) }
        }
    }

    @Test fun invalidDuplicatesPasswordsAndPinAreRejectedBeforeSending() {
        val duplicate = config()
        duplicate.getJSONObject("mission").getJSONArray("points").getJSONObject(1).put("coordinates", "00101")
        assertThrows(IllegalArgumentException::class.java) { Protocol.validateConfig(duplicate) }
        val password = config()
        password.getJSONObject("mission").getJSONArray("points").getJSONObject(0).put("password", "abcd")
        assertThrows(IllegalArgumentException::class.java) { Protocol.validateConfig(password) }
        val pin = config().put("admin_pin", "123")
        assertThrows(IllegalArgumentException::class.java) { Protocol.validateConfig(pin) }
    }

    @Test fun editableUnitNamesValidateWithoutBreakingOlderConfigurations() {
        val value = config()
        Protocol.validateConfig(value)
        val mission = value.getJSONObject("mission")
        mission.put("army_names", org.json.JSONArray().put("USOCOM ALFA").put("MOE BRAVO"))
        Protocol.validateConfig(value)
        for (name in listOf("", "   ", "<BAD>", "12345678901234567")) {
            mission.getJSONArray("army_names").put(0, name)
            assertThrows(IllegalArgumentException::class.java) { Protocol.validateConfig(value) }
        }
        val request = Protocol.request(1, "select_army", JSONObject().put("army", "ESP"))
        assertEquals("ESP", request.getString("army"))
    }

    @Test fun liveTelemetryKeepsBothArmiesAndPercentagesSeparate() {
        val status = JSONObject("""{"duration_ms":900000,"armies":[
          {"army":"USA","name":"USOCOM","points":[{"state":2,"remaining_ms":450000,"percent":50}]},
          {"army":"ESP","name":"MOE","points":[{"state":1,"remaining_ms":675000,"percent":25}]}]}""")
        val sample = Protocol.telemetry(status)
        assertEquals(2, sample.size)
        assertEquals("USOCOM", sample[0].name)
        assertEquals(50, sample[0].percent)
        assertEquals(25, sample[1].percent)
        assertEquals(675000L, sample[1].remainingMs)
        status.getJSONArray("armies").getJSONObject(1).getJSONArray("points").getJSONObject(0).put("percent", 101)
        assertThrows(IllegalArgumentException::class.java) { Protocol.telemetry(status) }
    }

    @Test fun liveTelemetryRejectsIncompleteOrDuplicateArmies() {
        val status = JSONObject("""{"armies":[
          {"army":"USA","name":"USOCOM","points":[{"state":0,"remaining_ms":900000,"percent":0}]},
          {"army":"USA","name":"MOE","points":[{"state":0,"remaining_ms":900000,"percent":0}]}]}""")
        assertThrows(IllegalArgumentException::class.java) { Protocol.telemetry(status) }
        status.getJSONArray("armies").remove(1)
        assertThrows(IllegalArgumentException::class.java) { Protocol.telemetry(status) }
    }

    @Test fun locationNamesAreEditableAndOptionalInLegacyConfigs() {
        val value = config()
        Protocol.validateConfig(value)
        val point = value.getJSONObject("mission").getJSONArray("points").getJSONObject(0)
        for (name in listOf("Oficina", "Iglesia", "Centro de mando")) {
            point.put("name", name)
            Protocol.validateConfig(value)
            val request = Protocol.request(1, "set", JSONObject().put("base_revision", 1).put("config", value))
            assertEquals(name, request.getJSONObject("config").getJSONObject("mission").getJSONArray("points").getJSONObject(0).getString("name"))
        }
        for (name in listOf("", "   ", "<BAD>", "12345678901234567")) {
            point.put("name", name)
            assertThrows(IllegalArgumentException::class.java) { Protocol.validateConfig(value) }
        }
    }

    @Test fun telemetrySharesLocationNamesAcrossBothArmies() {
        val status = JSONObject("""{"point_names":["Centro de mando"],"armies":[
          {"army":"USA","name":"USOCOM","points":[{"state":2,"remaining_ms":450000,"percent":50}]},
          {"army":"ESP","name":"MOE","points":[{"state":1,"remaining_ms":675000,"percent":25}]}]}""")
        val sample = Protocol.telemetry(status)
        assertEquals("Centro de mando", sample[0].location)
        assertEquals("Centro de mando", sample[1].location)
        assertEquals("USOCOM", sample[0].name)
        assertEquals(50, sample[0].percent)
        status.remove("point_names")
        assertEquals("P1", Protocol.telemetry(status)[0].location)
        val points = org.json.JSONArray().put(JSONObject().put("name", "Oficina"))
        assertEquals("Oficina", Protocol.telemetry(status, points)[0].location)
    }

    @Test fun hillAndRushExposeTheirTimingRulesAndAcceptLegacySettings() {
        assertEquals((1..6).toSet(), Protocol.modes.map { it.id }.toSet())
        assertTrue(Protocol.modes.all { it.ready })
        val value = config().put("mode", 3)
        Protocol.validateConfig(value)
        value.put("hill_hold_ms", 45125).put("rush_duration_ms", 240000)
        Protocol.validateConfig(value)
        value.put("hill_hold_ms", "45000")
        assertThrows(IllegalArgumentException::class.java) { Protocol.validateConfig(value) }
        value.put("hill_hold_ms", 45000).put("rush_duration_ms", 99)
        assertThrows(IllegalArgumentException::class.java) { Protocol.validateConfig(value) }
    }

    @Test fun framedResponsesAreReadOneAtATimeWithCrLfAndBlankLines() {
        val input = ByteArrayInputStream(("\n{\"v\":1,\"id\":1,\"ok\":true,\"op\":\"auth\"}\r\n" +
            "{\"v\":1,\"id\":2,\"ok\":false,\"op\":\"set\",\"error\":\"BUSY\"}\n").toByteArray())
        val reader = FrameReader(input)
        assertEquals("auth", reader.read()!!.getString("op"))
        assertEquals("BUSY", reader.read()!!.getString("error"))
        assertNull(reader.read())
    }

    @Test fun oversizedTruncatedAndIncompatibleRepliesFailCleanly() {
        assertThrows(IOException::class.java) { FrameReader(ByteArrayInputStream("x".repeat(4097).toByteArray())).read() }
        assertThrows(IOException::class.java) { FrameReader(ByteArrayInputStream("{\"v\":".toByteArray())).read() }
        assertThrows(IllegalArgumentException::class.java) {
            FrameReader(ByteArrayInputStream("{\"v\":2,\"id\":1,\"ok\":true,\"op\":\"get\"}\n".toByteArray())).read()
        }
    }
}
