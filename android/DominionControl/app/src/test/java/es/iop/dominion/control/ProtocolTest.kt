package es.iop.dominion.control

import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test
import java.io.ByteArrayInputStream
import java.io.IOException

class ProtocolTest {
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

    @Test fun partialModesRemainExplicitlyExperimental() {
        assertFalse(Protocol.modes.first { it.id == 3 }.ready)
        assertFalse(Protocol.modes.first { it.id == 4 }.ready)
        assertTrue(Protocol.modes.first { it.id == 1 }.ready)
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
