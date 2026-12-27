<h1 align="center">Legacy Kalidora</h1>

<p align="center">
  <strong>Uma versão pessoal do Nuvio Native Legacy para Android TV</strong><br>
  <sub>Projeto em desenvolvimento particular · ainda não liberado ao público</sub>
</p>

<p align="center">
  <a href="https://github.com/KalidoraBR/legacy-kalidora/releases/latest"><strong>Última versão</strong></a>
  &nbsp;·&nbsp; <a href="#novidades">Novidades</a>
  &nbsp;·&nbsp; <a href="#creditos">Créditos</a>
</p>

> [!IMPORTANT]
> **Este app está em desenvolvimento particular.** Ele é usado e testado apenas
> pelo autor, numa TV box Android (armv7), com um servidor de conta próprio. Ainda
> não há suporte, instalação guiada nem garantia de funcionamento em outros
> aparelhos. Em breve, talvez, ele seja aberto ao público.

---

## O que é

O **Legacy Kalidora** é um fork do [Nuvio Native Legacy](https://github.com/VRF-Tech/nuvio-native-legacy),
o cliente de TV do Nuvio escrito em C (SDL2 + GLES2). A base é a mesma, leve e
rápida. Por cima dela vêm ajustes pessoais de visual, de sincronização e de uso
no dia a dia.

- **Conta própria:** login, perfis, addons, progresso e ajustes ficam num servidor Supabase do autor.
- **Atualização online:** o app avisa quando sai uma versão nova aqui no GitHub, baixa o APK, confere o SHA-256 e instala.
- **Instala ao lado do oficial:** o pacote é `space.nuvio.nativelegacy.kalidora`, então não substitui o Nuvio Legacy original.

## Novidades

### 2.7.7: Abertura nova, trailer do YouTube e listas do Trakt

Abertura em que se entra no app por dentro do play, trailer do YouTube dentro do app com preferência pelo português, listas do Trakt com conteúdo, "Fontes" à vista na página do título, episódio novo em 1º no Continuar assistindo e logos do Brasil no lugar dos de Portugal.

### 2.7.6: Marca nova, abertura própria e tutorial

Ícone e nome novos, abertura das três fitas, tutorial opcional na primeira instalação, "Mais opções" na mesma fileira do player e canal ao vivo que volta sozinho quando cai.

### 2.5.0: Ajustes com animação em todas as opções

Todas as opções de Ajustes ganharam uma animação própria que mostra o que fazem: legendas, tela inicial, página do título, aparência, esta TV, fontes, TV ao vivo e sobre.

### 2.4.2: Lista 6, marcar minutagem e pausa sem recarga

Marcar minutagem no player, botões do player personalizáveis, cartão novo do próximo episódio, fundo Preto, animações novas em Ajustes, pausa sem recarga com barra de carregamento e home mais rápida.

### 2.4.1: Tela de temporadas nova e correções da lista 5

Pôster grande da temporada, fileira com progresso de cada temporada, botões de faixas e de grupos, episódios inteiros na tela. Correções nos episódios restantes, no logo e na duração do player e na tela de fontes.

### 2.4.0: Temporadas longas, segurar-OK novo e tela de carregamento

- Temporadas longas (ex.: Bleach) completas, em abas de 100 episódios.
- Nota do IMDb de volta na página da série; etiqueta roxa "Sua nota".
- Segurar o OK no Continuar assistindo com luz roxa na borda e painel que cresce do card.
- Tela de carregamento nova, com logo maior acendendo.
- Aviso de próximo episódio compacto no canto; miniaturas 4:3 sem faixas cinza.

### 2.3.6: Tradução de legenda por IA, capítulos e muitos ajustes

- Tradução de legenda por IA (Gemini ou Groq, com a sua chave), a partir do ponto do vídeo, com contexto da obra; modo automático opcional.
- Sincronizar legenda escolhendo a fala; atraso da legenda salvo por série/filme.
- Menu de capítulos no player.
- Pop-up de próximo episódio redesenhado; legenda sobe enquanto ele está aberto.
- Dois toques para cima no Continuar assistindo abrem a página do título.
- Botão de estrela na página do título para avaliar.
- Miniaturas certas no Continuar assistindo; cards, textos e tela de descanso mais legíveis.
- Busca dos Ajustes acha todas as opções novas.
- Fim da travadinha periódica na página inicial.

### 2.3.5: Notas do Trakt, Explorar turbinado e tela de carregamento

- Notas sincronizadas com o Trakt nos dois sentidos: as notas da conta aparecem no app (a mais recente vale).
- Explorar: mais recomendações nos grupos (até 54 títulos), fileira de séries rola junto com o foco, climas carregam no fundo.
- Busca: sugestões "Filmes populares" e "Séries populares"; a tecla apagar apaga a letra.
- Nova opção "Fileiras do Jellyfin na Home" (vem desligada).
- Tela de carregamento da fonte: logo no tamanho da página do título e nome do episódio maior, em negrito.
- Página inicial: logo grande empurra o texto para baixo em vez de ficar pequeno.
- Página do título: "Sua nota" não fica mais em cima do "% assistido".
- Agenda mostra "Carregando…" enquanto busca os dados da série.
- Aviso de addon fora do ar aparece só uma vez.
- Imagens mais leves (w1280 no lugar do original de 4K): abrem mais rápido na TV box.

### 2.3.4: Logos maiores, Agenda do Trakt e busca só com AIOMetadata

- Tamanho do logo separado para a página inicial, a página do título e o player, de 80% até 200%.
- Tamanho do logo por título: Trocar arte > Logos > Tamanho do logo, com um tamanho para cada tela.
- Agenda mostra as séries que a conta do Trakt acompanha (em andamento, no calendário e vistas no último ano).
- Listas do Trakt na Biblioteca: lista só de séries agora abre direto nas séries.
- Busca e sugestões da busca mostram só os catálogos do AIOMetadata.
- Continuar assistindo: ao sair do player volta para a página inicial, e o episódio começa a buscar fontes sem demora.

### 2.3.3: Continuar assistindo, episódios e logos

- Continuar assistindo: nome e sinopse do episódio sempre do episódio mostrado no cartão (antes podia aparecer o do episódio anterior).
- Página da série abre no episódio seguinte ao último assistido, não no primeiro que foi pulado; ao trocar de temporada, a lista vai para o próximo episódio dela.
- Novo ajuste "Tamanho dos logos" (80% a 150%) para a página inicial, a página do título e o player; logos largos e altos agora ficam equilibrados.

### 2.3.2: Plex também em qualquer catálogo

- A fonte do Plex conectado no app agora entra na lista de fontes como "Plex", igual ao Jellyfin/Emby. Antes ela era buscada, mas chegava tarde e ficava de fora. O addon Plexio não muda.

### 2.3.1: Media Server em qualquer catálogo

- As fontes do Jellyfin/Emby agora aparecem na lista mesmo quando o filme ou a série é aberto por outro catálogo (Cinemeta, TMDB, Continuar assistindo…). O app procura o título no servidor pelo código IMDb/TMDB.

### 2.3.0: episódios em destaque e correções

**Página da série**
- Episódios em Destaque: com o foco nos episódios, o topo mostra o episódio escolhido (nome, notas, duração, data e sinopse grande) e embaixo fica uma fileira de miniaturas. Quem prefere o visual antigo escolhe "Cartões" em Ajustes.
- Nome da série não aparece mais repetido embaixo do logo, e a linha da agenda ficou maior e mais legível.
- Leitor de sinopse redesenhado, e a sinopse do episódio vem inteira.

**Página inicial e Continuar assistindo**
- Corrigido o banner que não aparecia em algumas séries no Android (imagens de fundo muito grandes).
- Pôsteres "quebrados" (imagem baixada pela metade) são baixados de novo sozinhos.
- O Continuar assistindo não volta mais para o episódio já visto entre uma abertura e outra.
- Filme pausado nesta TV não some da fileira quando a fonte é só o Trakt.
- No cartão do Continuar, "Marcar como assistido" vale só para o episódio, nunca para a série inteira.

**Player**
- Nova opção em "Ao sair do player": Voltar para a home (sem minimizar).
- O app não reabre mais sozinho no player quando o Android o recria.

### 2.2.0: destaque mais limpo e críticas traduzidas

**Página inicial**
- Linha do destaque mais limpa e em negrito, como no Nuvio: `T9:E14 • Gênero • Gênero • 1993-2018`.
- O destaque fala do mesmo episódio que o cartão: terminou um episódio, ele já mostra o próximo, com "A SEGUIR" e a sinopse dele.
- Nova opção de quantidade de linhas da sinopse da página inicial.
- Selos de streaming (Netflix, Prime Video…) desligados de fábrica, com opção para ligar.

**Continuar assistindo**
- Ao abrir o app, a lista é conferida com o que foi assistido nesta TV, então quem fecha o app logo depois de um episódio já reabre no próximo.

**Críticas do Trakt**
- Ao pausar, as críticas em outro idioma são traduzidas para o português, de graça, pelo MyMemory. Com uma chave da DeepL API Free, a tradução fica ainda melhor. Cada tradução fica guardada na TV.

### 2.1.0: o primeiro grande pacote

**Página inicial e Continuar assistindo**
- Destaque padronizado para toda série, no mesmo formato: `T9:E13 · Nome do episódio • Gênero • Gênero • 1993-2018`, com `A SEGUIR • IMDb` logo abaixo.
- Nome e sinopse do episódio em português, vindos do TMDB, também para séries que o Cinemeta não conhece.
- O período da série aparece inteiro ("1993-2018") e os gêneros das séries são traduzidos.
- O destaque mostra a arte da série, não a imagem do episódio ampliada.
- Texto dos cartões mais legível sobre miniaturas claras, com véu adaptativo.
- O Continuar assistindo é salvo ao sair ou minimizar, então o app reabre já no episódio certo.
- A barra lateral fica mais perto do conteúdo, e o tutorial depois do login foi removido.

**Sinopses**
- Tamanho da sinopse separado para cada tela (página inicial, página do título, vídeo pausado e tela de descanso), tudo em Ajustes → Tela inicial.
- A página do título mostra 5 linhas, ajustáveis. Com o foco na sinopse, OK abre o texto inteiro.
- Na tela de descanso, Grande e Muito grande mostram 2 ou 3 linhas.

**Conta e sincronização**
- O Simkl fica ligado pela conta, como o Trakt: vincule uma vez e ele vale em todos os aparelhos.
- A conexão com o Jellyfin/Emby também fica na conta. Entrar no servidor num aparelho já conecta os outros, e a senha nunca é guardada.
- Addons adicionados, removidos e **ordenados** pela própria TV, com Subir e Descer na prioridade.

**Sistema**
- Motor P2P (torrent) incluído no APK.
- Atualização online por esta página de releases.

## Créditos

Todo o crédito do app vai para quem o criou:

- **[Nuvio](https://github.com/NuvioMedia)**, o app original, da NuvioMedia.
- **[Nuvio Native Legacy](https://github.com/VRF-Tech/nuvio-native-legacy)**, o cliente nativo em C para TVs, base deste fork.
- O layout "Netflix (teste)" foi inspirado no *Netflix Design System 2024 (Website ver.)*, de Ivanna Heraskina, Figma Community, sob a licença [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), com adaptações. O app não tem ligação com a Netflix.

O Legacy Kalidora não é afiliado à NuvioMedia nem aos autores do Nuvio Native
Legacy. O código segue a licença **GPL v3** do projeto original (veja [LICENSE](LICENSE)).

---

<details>
<summary><strong>README do projeto original (Nuvio Native Legacy)</strong></summary>


**Android TV and Mobile in one APK:** Automatic selects TV on Android TV / Google TV and Mobile on phones and tablets. In Settings > Appearance, **Interface mode** can override it with TV or Mobile. Mobile enables phone layouts, direct touch scrolling, portrait browsing, and the native keyboard; full-screen playback uses landscape. The choice is saved only on this device, and switching keeps the same app, account, and data. See [Android interface modes](docs/android/INTERFACE-MODES.md) for details.

<picture>
  <source media="(max-width: 640px)" srcset="docs/assets/nuvio-readme-banner-mobile.png">
  <img src="docs/assets/nuvio-readme-banner.png" alt="Nuvio Native Legacy. A native TV client for LG webOS, Samsung Tizen and Android TV (experimental). Independent, unofficial fork." width="1600">
</picture>

<p align="center">
  <a href="https://github.com/iqui27/nuvio-native-legacy/releases/latest"><strong>Download latest release</strong></a>
  &nbsp;·&nbsp; <a href="INSTALL.md">Install guide</a>
  &nbsp;·&nbsp; <a href="#reporting-a-problem">Report a problem</a>
  &nbsp;·&nbsp; <a href="https://discord.gg/9NWr6SHyzJ">Discord</a>
  &nbsp;·&nbsp; <a href="https://www.patreon.com/cw/CraaazyDevs"><strong>Support on Patreon ♥</strong></a>
</p>

I wanted Nuvio on my 2019 LG OLED (C9, webOS 4) and the web app was too heavy
for it. So I rewrote the TV client in C, on top of SDL2 and GLES2, talking to
the TV's own video pipeline. On the C9 the home screen runs at **60 fps with
zero janks**. The same code also runs **natively on Samsung Tizen** (TVs from
2018 on), builds for Samsung as WebAssembly, and there's an experimental
**Hisense VIDAA** build.

This is an **unofficial fork**. It's not affiliated with NuvioMedia, and all the
credit for Nuvio itself goes to them. It uses the same account, addons and
settings as the official app: sign in once and your stuff is there.

---

## Install

### LG webOS

The easiest way is the **Homebrew Channel**. Add this repository in the
channel's settings and the app shows up in the list, with updates:

```
https://github.com/iqui27/nuvio-native-legacy/releases/latest/download/repo.json
```

Or grab the `.ipk` from the [releases page](https://github.com/iqui27/nuvio-native-legacy/releases/latest).
Each release has two packages:

- `space.nuvio.native.legacy_X.Y.Z_arm.ipk`: the normal one. The texture budget
  follows the TV's RAM.
- `space.nuvio.native.legacy_X.Y.Z_arm-highcache.ipk`: a 300 MB texture cache,
  for TVs with 2 GB of RAM or more.

After the first install you don't need the PC anymore. When a new version is
out, the app shows a card with the release notes and **Update now**, and it
installs through the Homebrew Channel right on the TV.

Developer Mode (`ares-install`) works too; the steps are in [INSTALL.md](INSTALL.md).

### Samsung Tizen

Two builds, both on every release. Install either with
[Apps2Samsung](https://github.com/Apps2Samsung/Apps2Samsung), which signs the
package for your TV's DUID (packages ship **unsigned** on purpose: a
distributor certificate would lock the install to a fixed list of TVs).

#### Native `.tpk` (recommended if your TV is listed)

The same C app as on LG, running directly on the TV (OpenGL ES, no web engine
underneath). Pick the file for your TV:

| TV (year) | Tizen | File |
|---|---|---|
| 2018–2020 | 4.0 – 5.5 | `Nuvio-X.Y.Z-NuvioTpk40.tpk` |
| 2021 | 6.0 | `Nuvio-X.Y.Z-NuvioTpk60.tpk` |
| 2022–2023 | 6.5 – 7 | `Nuvio-X.Y.Z-NuvioTpk65.tpk` |
| 2024+ | 8 – 9 | `Nuvio-X.Y.Z-NuvioTpk.tpk` |

### Hisense VIDAA

VIDAA apps are hosted URLs, not system packages. This port loads from
`https://nuvio-tv.henriquef29.workers.dev/tv/` and automatically picks
between two builds: **multithreaded** (mt) when the TV supports SharedArrayBuffer
and cross-origin isolation, with a **single-threaded fallback** (st) otherwise.

**Status:** experimental, not verified on a real device. Both builds start and
reach the home screen in desktop Chrome; nobody has run them on a VIDAA TV yet.
Reports welcome: if you accept automatic log upload when the app asks, the log
reaches us with your TV's browser version, the codecs it reports, and the
remote keys it did not recognize.

**Known limits:**

- Dolby Vision in MP4 is avoided (reported to crash VIDAA browser)
- AV1 video not decoded (browser limitation)
- HTTP video sources go through a relay for metadata, but HTTP video itself cannot
  play from an HTTPS page
- Audio/subtitle track switching depends on what the browser exposes
- YouTube trailers only work in single-threaded mode

**Install:** Open the TV browser and bookmark `https://nuvio-tv.henriquef29.workers.dev/tv/`,
or sideload with developer mode using `tools/vidaa-instalar/instalar.py` (DNS spoofing method).


Not sure which Tizen you have? Apps2Samsung shows it when it connects.

- **Updates itself** (new in 1.5.4, so the first real run is the next
  release): when a new release is out, the app
  downloads the new native library, checks its SHA-256 against the release and
  switches to it on the next launch — no reinstall. If a release changes the
  app shell itself, the notes will say to reinstall. (Coming from a preview or
  test build? Install 1.5.4 once by hand.)
- On 2018–2020 sets the TV blocks native code loaded from the app folder, so
  the app loads it straight into memory instead. A normal (Public) certificate
  is enough; no Partner certificate needed.
- Settings › Advanced › **Visual effects**: *Automatic* measures the TV in the
  first seconds and turns off the heaviest effects if it can't keep up; you can
  force *Full* or *Light*.
- Samsung TVs don't support Dolby Vision; the player labels the source's HDR
  type instead (HDR10, HDR10+, HDR).

#### Search microphone

In the native `.tpk` (Tizen 6+) and `.wgt`, the microphone button in Search and
Spotlight opens the Samsung keyboard. Press the microphone on the remote to
dictate; Done submits the text and Back cancels. Typing uses the TV keyboard
in `.wgt` and Nuvio's keyboard in `.tpk`. Settings › Home screen › More options
› Sidebar › **Mic button in search** offers Automatic, On and Off. Recognition is handled by Samsung's
keyboard, not by an audio upload implemented in Nuvio.

**Native `.tpk` installations need a package reinstall to gain this feature**:
the native-library-only updater cannot add the new .NET host code. Tizen 4–5
(`NuvioTpk40`) keeps the existing keyboard. Remote dictation and IME placement
still require validation on real Samsung TVs; see the
[implementation notes](docs/plans/microfone-busca.md).

#### WebAssembly `.wgt`

`NuvioTV-X.Y.Z-tizen.wgt`, for Tizen **5.5 or newer**. The same app compiled to
WebAssembly, running in the TV's web engine. Samsung doesn't let a web app
install itself, so here the update card only tells you there's a new version.
Tizen 4 doesn't run the `.wgt` (#96) — use the native `NuvioTpk40` instead.

Follow the Samsung work in the
**[Samsung native project board](https://github.com/users/iqui27/projects/2)**
and [issue #137](https://github.com/iqui27/nuvio-native-legacy/issues/137).

### Hisense VIDAA (experimental)

VIDAA apps are hosted pages, not packages. Bookmark
`https://nuvio-tv.henriquef29.workers.dev/tv/` in the TV browser, or
sideload it in developer mode with `tools/vidaa-instalar/instalar.py` (see
`tools/vidaa-instalar/LEIAME.md`). It picks a multithreaded build when the
browser supports SharedArrayBuffer and falls back to single-threaded otherwise.
**Nobody has run it on a real VIDAA TV yet**, so reports are very welcome.
Known limits: no Dolby Vision in MP4, no AV1, no plain-HTTP video from the
HTTPS page, and YouTube trailers only in the single-threaded build.

---

## Which TVs

| TV | Status |
|---|---|
| LG webOS 4.x | **Measured** on my C9. This is where I develop. |
| LG webOS 5+ | **Works**, reported by users (2020 CX up to 2024 B4). I don't have one. |
| LG webOS 3.x | **Works**, reported by testers (webOS 3.4.3). Same package as everyone else. I don't have one. |
| LG webOS 2.x | Loads according to firmware symbol dumps. Never run. |
| Samsung Tizen 8/9 (native .tpk) | **Works**, confirmed on three 2023–2024 sets. |
| Samsung Tizen 6.5/7 (native .tpk) | Should work (same code as 6.0 and 8/9); few reports yet. |
| Samsung Tizen 6.0 (native .tpk) | **Works**, confirmed. |
| Samsung Tizen 4.0/5.0 (native .tpk) | **Works**, confirmed on two 4.0 and two 5.0 sets (2018–2019). |
| Samsung Tizen 5.5+ (WebAssembly) | **Works**, many users. |
| Samsung Tizen 4 (WebAssembly) | No (#96) — use the native `.tpk`. |
| Hisense VIDAA | Experimental, untested. |

On webOS 3, keep in mind that many of those sets can't decode H.265 or HDR, and
have little free RAM (around 300 MB), so pick H.264 sources when you can.

About root on LG: the app itself doesn't run as root, and installing through
the Homebrew Channel doesn't need it. What I haven't been able to measure is
video on a TV **without** root, because the app talks straight to the TV's media
service. If you have a non-rooted TV and video is a black screen while the UI
works, please tell me.

---

## What it does

**Account and profiles**
- QR sign-in on the TV; the session survives reboots
- Profiles with PIN; each profile has its own addons, home order, Continue
  Watching and progress
- Trakt and Simkl linked from the TV, **per profile**
- Addons, home catalog order, collections, library, watched items and settings
  come from your Nuvio account

**Home**
- Hero with trailers (Apple TV first, then YouTube), logos and backdrops from
  several sources (TMDB, metahub, Apple TV, fanart.tv, anime sources)
- Continue Watching, Trakt rows, collections, director pages, an Explore page
- Opens from a local cache in about a second, then updates from the network
- Magic Remote pointer on LG

**Playback**
- The TV's own video pipeline: HDR10, Dolby Vision on MP4, Atmos passthrough
  where the TV supports it
- Sources from your addons, with debrid (Real-Debrid, TorBox, Premiumize).
  Uncached TorBox torrents can be sent to download from the Sources sheet
- Automatic source: **Best source** or **First in list** (like Nuvio's auto-play
  first source), checked one at a time, with a limited number of retries
- **ASS/SSA subtitles** embedded in MKV (anime) drawn by the app with libass, read
  in the background over HTTP ranges while the video plays
- Addon subtitles, preferred subtitle/audio language that turns on by itself,
  subtitle style
- Up Next / More like this at the credits (MKV chapters and TheIntroDB), skip
  intro, resume
- Seek shows only the progress bar when the controls are hidden

**Also**
- Live TV (Xtream and Stalker portals) with a guide
- Blur unwatched episodes (spoiler protection)
- Recommend a title to a friend
- A **Diagnostic** that measures your TV and tunes the app for it (below)

What it doesn't do yet: Nuvio **plugins** (JavaScript scrapers). This app runs
Stremio addons, but it has no JavaScript engine for plugins (#134).

---

## The Diagnostic, and why I ask you to run it

Almost everything that made this app faster came from real logs, and I only own
one TV. So there's a **Diagnostic** in **Settings › Diagnostics › Diagnostics
and optimization**. It takes about a minute. It measures your TV (addons,
sources, every artwork source, memory, frame times), picks the best settings
for it, checks before and after, and keeps the new profile only if it's clearly
better than network noise.

Then it sends an anonymous report: timings and sizes. **No passwords, tokens,
addon URLs or personal lists.** Each report tells me the right memory budget,
network threads and image sizes for another TV model.

---

## Support development

<a href="https://www.patreon.com/cw/CraaazyDevs">
  <picture>
    <source media="(max-width: 640px)" srcset="docs/assets/patreon-support-banner-mobile.png">
    <img src="docs/assets/patreon-support-banner.png" alt="Support Nuvio Native Legacy by CraaazyDevs on Patreon. Built with care. Supported by the community. Support is optional." width="1600">
  </picture>
</a>

This project grew out of wanting a smooth, beautiful Nuvio experience on my LG C9. It now reaches more TVs, with help from people testing builds and sharing feedback.

If you’d like to support the time and care behind it, visit [CraaazyDevs on Patreon](https://www.patreon.com/cw/CraaazyDevs). Support is entirely optional. Bug reports, testing, and helping other users matter too.

This is an independent, unofficial project, not affiliated with NuvioMedia. Credit for Nuvio goes to its original creators.

---

## Reporting a problem

### Troubleshoot first

Most playback reports turn out to be the add-on, the debrid service or the
connection, not this app. One minute of checks saves everyone time:

1. **Play the same title with the same source in another player** (Stremio, the
   official Nuvio app, VLC, Kodi). If it also fails there, ask the **add-on
   author** or your **debrid's support** — nothing can be fixed here.
2. **"Not cached", no sources, 404 or an expired link** are always add-on or
   debrid side.
3. **Try another source, then another title**, and run the internet speed test
   on the TV: **Settings › This TV › Speed test** reports the
   largest file your connection can handle. If the file you are playing is bigger
   than that, the connection is the limit — pick a smaller source, that is not a
   bug in this app.
4. **Send the log and keep its code**: **Settings › About and help › Send
   log › Send**. When it finishes, the screen shows a **6-character code**
   (letters and digits, no I, L, O or U). That code is what we need in the issue.

The log never carries credentials. Logs are kept for 30 days and are only used
to fix bugs. You can also turn on automatic log sending in Settings.

### File it

1. Right after the problem happens, send the log (step 5 above).
2. Open an [issue](https://github.com/iqui27/nuvio-native-legacy/issues) and fill
   the **Bug report** form: platform, TV model and system version, app version,
   the 6-character log code, and what you did.

---

## Building

```bash
bash tools/mac.sh              # build and run on macOS (UI only, no video)
bash tools/linux.sh            # build and run on Linux (UI only, no video)
bash tools/linux.sh --build    # compile the Linux desktop preview only
bash tools/linux.sh --preview  # browse the Linux UI without signing in
bash tools/arm.sh              # cross-compile for LG in Docker and deploy over ssh
bash tools/arm.sh --ipk        # also produce the .ipk
bash tools/tizen.sh            # build the Samsung target (WebAssembly)
bash tools/tizen-wgt.sh        # package it as an unsigned .wgt
bash tools/tpk.sh              # native Samsung: the four .tpk (Docker + .NET 8)
bash tools/release-samsung.sh  # every Samsung package for a release, checked
bash tools/hb-repo.sh <ipk> <dir>   # Homebrew Channel repo files for a release
```

On an x86_64 Linux host with Podman, build the SDK with its x86_64 toolchain
and select the runtime and packaging CLI explicitly:

```bash
podman build --platform linux/amd64 \
  --build-arg SDK_URL=https://github.com/openlgtv/buildroot-nc4/releases/download/webos-a38c582/arm-webos-linux-gnueabi_sdk-buildroot-x86_64.tar.gz \
  -t nuvio-webos-sdk tools/
NUVIO_CONTAINER_RUNTIME=podman NUVIO_BUILD_PLATFORM=linux/amd64 \
  NUVIO_ARES_PACKAGE=/path/to/ares-package bash tools/arm.sh --ipk --build
```

`--ipk --build` creates the package without deploying to a TV. The target
binary is ARMv7 regardless of the build host architecture.

webOS builds include DTS audio fallback by default. TVs that accept DTS keep
native playback; when the selected DTS track is unsupported, the app converts
its audio to stereo AAC and keeps video on the TV's hardware pipeline. See the
[DTS guide](docs/features/dts/README.md) for limits and verification, and
[DTS Debug build commands](tools/dts-pipeline/DEBUG.md) for a separate diagnostic
app that can be installed alongside the normal one.

For Linux UI previews, install the SDL2, SDL2_image, SDL2_ttf, GLES2, EGL and
zlib development packages, a C compiler and pkg-config. `--preview` skips login
and uses a separate data directory. Arrow keys and Enter navigate; Escape or
Backspace goes back. Video playback is unavailable in this desktop preview.

Builds read `local.properties` from the repository root or the legacy neighboring
web project; `NUVIO_PROPERTIES` selects another file.

Tests are shell scripts in `tests/` (`bash tests/<name>.sh`); most of them build
a piece of `src/` on the host with the network or the TV faked.

Server URLs and client ids are **not in the source**. They come from a
`local.properties` file through `tools/env.sh`. The build refuses to package any
credential file and deletes the `.ipk` if one shows up (`tools/testa-ipk.sh`
checks by extracting the `ar` archive).

---

## Things I learned porting to webOS

Each one of these cost me at least a day:

- The video plane sits **behind** the GL surface and shows through an alpha
  hole. `glReadPixels` and the TV's screenshot never see it, so a capture during
  playback is black. That's the design, not a bug.
- `StarfishMediaAPIs` calls `exit(0)` when the process doesn't match `exeName` in
  its LS2 role. Silent, no crash. Talking to `com.webos.media` over LS2 directly
  is what works.
- webOS 5 removed `libAcbAPI`. The app carries both paths: ACB on webOS 2–4,
  SDL's exported window on 5+, picked at startup.
- When SAM launches a native app, stdout and stderr go to `/dev/null`. Nothing you
  print survives until you `freopen` a log file.
- The Back button doesn't arrive until the window asks for it, through the
  `SDL_WEBOS_ACCESS_POLICY_KEYS_BACK` hint, and only if it's set **before** the
  window is created. It then arrives as scancode 482.
- Don't link libcurl. The SDK has `.so.4`, the TV has `.so.5`, and the binary won't
  start. `dlopen` it at runtime and try both.
- The TV's libcurl (7.53) is old: reusing connections helps a lot, but only after
  a transfer finished cleanly.
- Firmware symbol dumps from [webosbrew](https://github.com/webosbrew/dev-toolbox-cli)
  tell you whether a binary will **load** on a TV you don't own. They don't tell
  you it works. That's how webOS 3 support was checked: exactly one missing
  symbol (`SDL_CreateRGBSurfaceWithFormat`, SDL 2.0.5), replaced in
  `src/sdlcompat.h`, so the same package runs on webOS 3 and up.

And on Samsung, where the app is WebAssembly in the TV's browser: one busy main
thread and the whole app waits. Most of the Samsung speedups came from moving
work off it (image decoding in a Worker, no synchronous storage writes, no
per-frame file checks).

---

## Documentation

Most design notes are in Portuguese, because I wrote them for myself:
[PORT-LEGACY.md](PORT-LEGACY.md), [PLANO-CONTA-SYNC.md](PLANO-CONTA-SYNC.md),
[MEDIDAS-WEB.md](MEDIDAS-WEB.md), [FERRAMENTAS.md](FERRAMENTAS.md).
Release notes live in `docs/releases/`. [INSTALL.md](INSTALL.md) and this file are
in English.

## Disclaimer

Nuvio Legacy is a **media player**. It does not host, store, index, upload or
distribute any movies, series, channels or other content, and it ships with no
content sources. Everything it plays comes from add-ons, playlists, servers and
accounts that **you** choose to install or connect. Those are run by third
parties that have nothing to do with this project.

- You are responsible for what you add and watch, and for making sure you have
  the right to access it where you live.
- This project does not control, endorse or verify any add-on, playlist or
  service, and does not provide links to unlicensed content.
- There is nothing hosted here to take down. Copyright notices about a stream
  should go to whoever hosts it (the add-on, playlist or server), not to this
  repository.
- Nuvio Legacy is not affiliated with Stremio, the official Nuvio app, any
  streaming service, debrid service or TV maker.

## License

[GNU General Public License v3.0](LICENSE).

The C in `src/` is written from scratch, but the interface icons in
`deploy/app/art/icones/` come from the SVGs of the upstream web app, which is
GPLv3, as is the [web fork](https://github.com/iqui27/NuvioTVSmart-legacy-webos)
this grew alongside. So the whole thing goes out under the same terms.

Settings icons: [Lucide](https://lucide.dev), ISC license. The unmodified SVGs
and the license text are in `deploy/app/art/icones/lucide/`; the `aj_*.png` next
to them are rasterized by `tools/icones-lucide.sh`.

DTS-enabled builds use libraries from the [FFmpeg project](https://ffmpeg.org/)
under **LGPL 2.1 or later**. `tools/build-dts-ffmpeg.sh` records the exact release
source URL and checksum; `tools/arm.sh` includes its license and provenance in
`licenses/dts/` inside the app package. The
[DTS distribution notes](docs/features/dts/README.md#dependency-provenance-and-distribution)
describe the corresponding source and static relinking materials needed with
binary releases.

"Nuvio", the logo and the wordmark belong to the original authors. The GPL covers
the code, **not** the name or the branding. They appear here only to say which
project this one comes from.

Artwork fetched at runtime (TMDB, Trakt, Apple TV, addon CDNs) belongs to its
owners and isn't covered by this license.


</details>
