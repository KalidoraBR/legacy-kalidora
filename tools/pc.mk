# Build do Nuvio Legacy como programa de PC (Linux/WSL), para ver a interface
# na hora, sem gerar APK. Compila so o que mudou.
SRC  := $(wildcard src/*.c src/dts/*.c)
OBJ  := $(patsubst %.c,build/pc/%.o,$(SRC))
DEP  := $(OBJ:.o=.d)
CC   := ccache gcc
ENVF ?= build/pc/chaves.mk
-include $(ENVF)
CFLAGS := -std=gnu17 -DNV_LINUX_DESKTOP -O1 -g -w -MMD -MP $(shell pkg-config --cflags sdl2 SDL2_image SDL2_ttf) \
  -DNV_SUPABASE_URL='"$(NV_SUPABASE_URL)"' -DNV_SUPABASE_ANON_KEY='"$(NV_SUPABASE_ANON_KEY)"' \
  -DNV_TV_LOGIN_BASE='""' -DNV_TRAKT_CLIENT_ID='"$(NV_TRAKT_CLIENT_ID)"' -DNV_TRAKT_CLIENT_SECRET='"$(NV_TRAKT_CLIENT_SECRET)"' \
  -DNV_SIMKL_CLIENT_ID='"$(NV_SIMKL_CLIENT_ID)"' -DNV_SIMKL_APP='"$(NV_SIMKL_APP)"' -DNV_TMDB_API_KEY='"$(NV_TMDB_API_KEY)"' \
  -DNV_SEEKR_API_KEY='""' -DNV_REC_URL='""' -DNV_DISCORD_CLIENT_ID='""' \
  -DNV_VERSAO='"$(shell sed -n 's/^[[:space:]]*"version":[[:space:]]*"\([^"]*\)".*/\1/p' deploy/app/appinfo.json | head -1)-pc"'
LIBS := $(shell pkg-config --libs sdl2 SDL2_image SDL2_ttf) -lGLESv2 -lEGL -lcurl -lz -lm -lpthread -ldl

build/pc/nuvio: $(OBJ)
	$(CC) $(OBJ) -o $@ $(LIBS)

build/pc/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEP)

# Trocou URL/chave? Recompila tudo uma vez.
$(OBJ): $(wildcard $(ENVF)) # chaves mudaram
