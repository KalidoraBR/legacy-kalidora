// KALIDORA (06/12/2026): diario de travadas no aparelho.
//
// Grava num arquivo (que sobrevive ao desligar a TV) cada travada de mais de
// TRAVALOG_LIMITE_MS e, a cada minuto, um resumo do FPS e da tela. O arquivo
// fica onde o adb alcanca sem root:
//   Android: /sdcard/Android/data/<pacote>/files/logs/travadas.txt
//   PC:      <pasta de dados>/logs/travadas.txt
// Passando de TRAVALOG_MAX_BYTES ele vira travadas-antigo.txt e recomeca.
//
// 07/12: AMOSTRAS. 78% das travadas do primeiro diario caiam fora de todas
// as etapas medidas. Agora um fio vigia o quadro: passando de
// TRAVALOG_VIGIA_MS sem quadro novo, ele cutuca o fio de desenho com um sinal
// e anota onde ele estava (pc, lr e enderecos da pilha que caem no
// libmain.so). Na volta, a linha "onde:" vai para o diario com os deslocamentos
// dentro do libmain.so, que se traduzem em nome de funcao com o .so sem
// strip da mesma compilacao (addr2line). So no Android armv7; nos outros
// alvos as amostras nao existem.
#ifndef TRAVALOG_H
#define TRAVALOG_H

#define TRAVALOG_LIMITE_MS 150.0
#define TRAVALOG_VIGIA_MS 200
#define TRAVALOG_MAX_BYTES (512L * 1024L)

// Uma travada: `pior` em ms e o detalhe ja formatado (onde o tempo foi).
void travalog_travada(double pior, const char *detalhe);
// Chamado a cada relatorio (3 s); grava o resumo uma vez por minuto.
void travalog_relatorio(double fps, double pior, int janks, const char *tela, double rssMb);
// Chamado no comeco de cada quadro, no fio de desenho. Liga o vigia na
// primeira vez e, se o quadro anterior travou, grava onde ele estava.
void travalog_quadro(const char *tela);

#endif
