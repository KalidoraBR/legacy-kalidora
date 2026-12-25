package space.nuvio.nativelegacy

import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.log10
import kotlin.math.pow
import kotlin.math.sin
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class DialogoMathTest {
    private fun lin(db: Float) = 10f.pow(db / 20f)

    // Tom de 440 Hz com pico `db`; devolve o pico de saida (dBFS) no fim.
    private fun tom(m: DialogoMath, nivel: Int, db: Float, seg: Float = 2f): Float {
        val hz = 48000; val n = (seg * hz).toInt(); var pico = 0f
        val q = FloatArray(6)
        for (i in 0 until n) {
            assertTrue(m.preparar(nivel, hz))
            val x = lin(db) * sin(2 * PI * 440 * i / hz).toFloat()
            q.fill(0f); q[2] = x          // voz no canal central de um 5.1
            m.quadro(q)
            assertEquals(0f, q[0], 0f)
            assertTrue(abs(q[2]) <= 1f)
            if (i > n - 4800) pico = maxOf(pico, abs(q[2]))
        }
        return 20f * log10(pico)
    }

    @Test fun vozBaixaSobeEEstouroDesce() {
        val voz = floatArrayOf(0f, 6f, 10f, 15f); val corte = floatArrayOf(0f, 2f, 4f, 6f)
        for (n in 1..3) {
            val v = tom(DialogoMath(), n, -40f) + 40f
            assertTrue("nivel $n voz +$v", abs(v - voz[n]) < 0.8f)
            val e = tom(DialogoMath(), n, 0f)
            assertTrue("nivel $n estouro $e", abs(e + corte[n]) < 0.8f)
        }
    }

    @Test fun quaseSilencioNaoSobe() {
        for (n in 1..3) assertEquals(0f, DialogoMath.curvaDb(n, lin(-70f)), 0.01f)
    }

    // Mais alto na entrada nunca vira mais baixo na saida.
    @Test fun curvaNuncaInverte() {
        for (n in 1..3) {
            var ant = -200f; var db = -90f
            while (db <= 0f) {
                val s = db + DialogoMath.curvaDb(n, lin(db))
                assertTrue("nivel $n em $db", s >= ant - 0.001f); ant = s; db += 0.25f
            }
        }
    }

    // Silencio seguido de estouro: o limitador segura no primeiro quadro.
    @Test fun estouroRepentinoNaoPassaDoTeto() {
        val m = DialogoMath(); tom(m, 3, -40f)
        val q = floatArrayOf(1f, -1f)
        m.preparar(3, 48000); m.quadro(q)
        assertTrue("saiu ${q[0]}", abs(q[0]) <= DialogoMath.TETO + 0.001f)
    }

    // Desligar no meio volta a 1 aos poucos e depois sai da frente.
    @Test fun desligarVoltaSemEstalo() {
        val m = DialogoMath(); tom(m, 3, -40f)
        var ant = -1f; var i = 0
        while (m.preparar(0, 48000)) {
            val q = floatArrayOf(0.01f); m.quadro(q)
            if (ant >= 0f) assertTrue(abs(q[0] - ant) < 0.0005f)
            ant = q[0]; assertTrue(++i < 48000 * 5)
        }
        assertEquals(0.01f, ant, 0.0002f)
        assertFalse(DialogoMath().preparar(0, 48000))
    }
}
