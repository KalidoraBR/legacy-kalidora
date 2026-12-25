package space.nuvio.nativelegacy

import kotlin.math.abs
import kotlin.math.exp
import kotlin.math.log10
import kotlin.math.max
import kotlin.math.pow

// A conta do AUMENTO DE DIALOGO. Portada do modo noturno do Nuvio TV
// (NightModeAudioProcessor.kt e PeakLimiter.kt, github.com/NuvioMedia/NuvioTV,
// GPL-3.0) com uma diferenca: la o trecho alto nunca fica abaixo do original;
// aqui ele tambem DESCE (`corte`), porque o pedido e segurar o som que estoura.
//
// Sons baixos sobem ate `subida` dB; perto do silencio (-50 a -65 dBFS) a
// subida some, para nao levantar chiado. Acima do limiar a curva comprime e em
// 0 dBFS sobra -`corte`. Depois, um limitador em -1 dBFS. Todos os canais usam o
// mesmo ganho: o balanco e o estereo ficam como estavam. Sem atraso (o Media3
// nao desconta latencia de processador, e a boca sairia do lugar).
class DialogoMath {
    private var nivel = 0
    private var taxa = 0
    private var envSobe = 0f; private var envDesce = 0f
    private var ganSobe = 0f; private var ganDesce = 0f
    private var env = 0f
    private var ganhoDb = 0f
    private var ganho = 1f
    private var passo = 0f
    private var bloco = 0
    private var lim = 1f; private var limSolta = 1f; private var limSegura = 0
    private var seguraN = 480; private var soltaN = 4800f

    // false = nada a fazer. Ao DESLIGAR com o ganho ainda no ar, segue ate ele
    // voltar a 1 (sem estalo) e so entao libera a copia direta.
    fun preparar(n: Int, hz: Int): Boolean {
        nivel = n.coerceIn(0, 3)
        if (nivel == 0 && abs(ganhoDb) < 0.05f && lim >= 1f) { if (ganho != 1f || env != 0f) zerar(); return false }
        if (hz != taxa) {
            val r = if (hz > 0) hz.toFloat() else 48000f
            envSobe = coef(1f, r); envDesce = coef(200f, r)
            ganSobe = coef(5f, r / BLOCO); ganDesce = coef(300f, r / BLOCO)
            seguraN = (0.010f * r).toInt(); soltaN = 0.100f * r
            taxa = hz
        }
        return true
    }

    fun zerar() {
        env = 0f; ganhoDb = 0f; ganho = 1f; passo = 0f; bloco = 0
        lim = 1f; limSolta = 1f; limSegura = 0
    }

    // Um quadro (uma amostra por canal), no lugar.
    fun quadro(q: FloatArray) {
        var pico = 0f
        for (c in q.indices) {
            if (!q[c].isFinite()) q[c] = 0f
            pico = max(pico, abs(q[c]))
        }
        env = pico + (if (pico > env) envSobe else envDesce) * (env - pico)
        if (bloco == 0) {
            val alvo = curvaDb(nivel, env)
            ganhoDb = alvo + (if (alvo < ganhoDb) ganSobe else ganDesce) * (ganhoDb - alvo)
            passo = (10f.pow(ganhoDb / 20f) - ganho) / BLOCO
        }
        bloco = (bloco + 1) % BLOCO
        ganho += passo
        val g = ganho * limitar(pico * ganho)
        for (c in q.indices) q[c] = (q[c] * g).coerceIn(-1f, 1f)
    }

    private fun limitar(pico: Float): Float {
        if (nivel == 0 && lim >= 1f) return 1f
        if (nivel != 0 && pico * lim > TETO) {
            lim = TETO / pico
            limSegura = seguraN
            limSolta = (1f / lim).pow(1f / soltaN)
        }
        val agora = lim
        if (limSegura > 0) limSegura-- else if (lim < 1f) lim = (lim * limSolta).coerceAtMost(1f)
        return agora
    }

    private fun coef(ms: Float, hz: Float) = exp(-1f / (ms * hz / 1000f))

    companion object {
        const val TETO = 0.891f          // -1 dBFS
        private const val BLOCO = 16
        private const val JOELHO = 6f
        private val SUBIDA = floatArrayOf(0f, 6f, 10f, 15f)
        private val RAZAO = floatArrayOf(1f, 2f, 3f, 4f)
        private val CORTE = floatArrayOf(0f, 2f, 4f, 6f)

        // Quantos dB somar a um som de pico `x` (1 = escala cheia).
        fun curvaDb(nivel: Int, x: Float): Float {
            if (nivel !in 1..3) return 0f
            val db = 20f * log10(max(x, 1e-6f))
            val s = 1f / RAZAO[nivel] - 1f
            val limiar = (SUBIDA[nivel] + CORTE[nivel]) / s
            val acima = db - limiar
            val reduz = when {
                acima <= -JOELHO / 2f -> 0f
                acima < JOELHO / 2f -> s * (acima + JOELHO / 2f).pow(2) / (2f * JOELHO)
                else -> s * acima
            }
            return SUBIDA[nivel] * ((db + 65f) / 15f).coerceIn(0f, 1f) + reduz
        }
    }
}
