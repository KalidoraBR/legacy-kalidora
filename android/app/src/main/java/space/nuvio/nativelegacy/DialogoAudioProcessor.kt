package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.common.audio.AudioProcessor
import androidx.media3.common.audio.BaseAudioProcessor
import androidx.media3.common.util.UnstableApi
import java.nio.ByteBuffer
import java.nio.ByteOrder

// AUMENTO DE DIALOGO (KALIDORA, 23/12), antes do volume de 100 a 200%
// (GanhoAudioProcessor). Fica sempre na cadeia e copia o som sem tocar nele
// quando desligado: ligar no meio do video nao reabre a saida de audio.
// A conta esta em DialogoMath (testavel sem o Android).
@androidx.annotation.OptIn(UnstableApi::class)
class DialogoAudioProcessor : BaseAudioProcessor() {
    private val conta = DialogoMath()
    private var quadro = FloatArray(0)

    override fun onConfigure(inputAudioFormat: AudioProcessor.AudioFormat): AudioProcessor.AudioFormat =
        if (inputAudioFormat.encoding == C.ENCODING_PCM_16BIT || inputAudioFormat.encoding == C.ENCODING_PCM_FLOAT)
            inputAudioFormat
        else AudioProcessor.AudioFormat.NOT_SET

    override fun queueInput(inputBuffer: ByteBuffer) {
        val n = inputBuffer.remaining()
        if (n == 0) return
        val out = replaceOutputBuffer(n)
        val src = inputBuffer.duplicate().order(ByteOrder.nativeOrder())
        val canais = inputAudioFormat.channelCount
        val alvo = nivel
        if (conta.preparar(alvo, inputAudioFormat.sampleRate) && canais > 0) {
            if (quadro.size != canais) quadro = FloatArray(canais)
            val q = quadro
            val flutua = inputAudioFormat.encoding == C.ENCODING_PCM_FLOAT
            val bytes = canais * if (flutua) 4 else 2
            while (src.remaining() >= bytes) {
                for (c in 0 until canais) q[c] = if (flutua) src.float else src.short / 32768f
                conta.quadro(q)
                for (c in 0 until canais)
                    if (flutua) out.putFloat(q[c])
                    else out.putShort((q[c] * 32768f).toInt().coerceIn(-32768, 32767).toShort())
            }
        }
        out.put(src)
        inputBuffer.position(inputBuffer.limit())
        out.flip()
    }

    override fun onFlush() = conta.zerar()
    override fun onReset() = conta.zerar()

    companion object {
        // O pedido do C (0..3), para a sessao aberta e para as proximas.
        @Volatile var nivel = 0
    }
}
