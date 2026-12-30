CC      ?= cc
CFLAGS  ?= -O2 -pipe
PREFIX  ?= /usr
SDL_C   ?= $(shell pkg-config --cflags sdl2)
SDL_L   ?= $(shell pkg-config --libs sdl2)
GL_L    ?= -lGL
FLAGS    = -std=gnu11 -Wall -Wextra -Wno-misleading-indentation -Wno-format-truncation -ffast-math -DARENA=1200 -DGLVER $(SDL_C)
# 戦いは src と src3、描画と人物は srcgl (OpenGL 3.3)
CORE     = srcgl/gfx_sw.c srcgl/gfx_gl.c srcgl/chara.c srcgl/stage.c srcgl/title.c src/cfg.c src/lang.c src/audio.c src/keys.c src/rig.c src/bg.c src/player.c src/boss.c src/ui.c src3/fx3.c src3/cast3.c src3/game3.c
BINS     = srcgl/chara.bin srcgl/foes.bin srcgl/title.bin
HEAD     = src/game.h src/font.h src/gfx.c src3/d3.h srcgl/gl.h srcgl/glwin.h srcgl/wear.h
# 1ファイルずつ作るので、make -j で速くなる
O       ?= build
OBJ      = $(patsubst %.c,$(O)/%.o,$(notdir $(CORE) src/main.c))
vpath %.c src src3 srcgl
shionari-gl: $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@ $(LDFLAGS) $(SDL_L) $(GL_L) -lm
$(O)/%.o: %.c $(HEAD) Makefile
	@mkdir -p $(O)
	$(CC) $(FLAGS) $(CFLAGS) -O3 $(CPPFLAGS) -Isrc -c $< -o $@
$(O)/chara.o: srcgl/chara.bin srcgl/foes.bin
$(O)/title.o: srcgl/title.bin
# Windows 版を Linux で作る (mingw-w64)。SDL2WIN は SDL2-devel-*-mingw を展開した中の x86_64-w64-mingw32
MINGW   ?= x86_64-w64-mingw32
SDL2WIN ?= SDL2/$(MINGW)
win:
	$(MAKE) shionari-gl.exe O=build-win CC=$(MINGW)-gcc SDL_C="-I$(SDL2WIN)/include/SDL2"
shionari-gl.exe: $(OBJ) assets/win.rc assets/win.manifest assets/icon.ico
	$(MINGW)-windres assets/win.rc -O coff -o $(O)/res.o
	$(CC) $(OBJ) $(O)/res.o -o $@ -static-libgcc -L$(SDL2WIN)/lib -lmingw32 -lSDL2main -lSDL2 -lopengl32 -lm -mwindows -s
# ---- 生成物の作り直し (python-numpy と python-pillow) ----
chara:
	python3 tools/mkglb.py chara
wear:
	python3 tools/mkglb.py wear
arms:
	python3 tools/mkglb.py gear
foes:
	python3 tools/mkglb.py foes
title:
	python3 tools/mktitle.py
font:
	python3 tools/mkfont.py
# 武器と小物を models/weapons/*.glb に書き出す
weapons:
	python3 tools/mkweapons.py
# ---- 検証 ----
# 戦いを、描画なしで調べる
CORET    = src/gfx.c $(filter-out srcgl/%,$(CORE))
SAN      = -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined
test: $(CORET) tests/test3.c $(HEAD)
	$(CC) $(FLAGS) -O3 -Isrc -Isrc3 $(CORET) tests/test3.c -o tests/bot3 $(SDL_L) -lm
	$(CC) $(FLAGS) $(SAN) -Isrc -Isrc3 $(CORET) tests/test3.c -o tests/fuzz3 $(SDL_L) -lm
	python3 tools/chklang.py
	./tests/run3.sh
# 描画まで含めてメモリの検査つきで通す (画面が要る)
testgl: $(CORE) tests/shotgl.c $(HEAD) $(BINS)
	$(CC) $(FLAGS) $(SAN) -Isrc -Isrc3 $(CORE) tests/shotgl.c -o tests/fuzzgl $(SDL_L) $(GL_L) -lm
	./tests/rungl.sh
# 撮影
shot: $(CORE) tests/shotgl.c $(HEAD) $(BINS)
	$(CC) $(FLAGS) -O2 -Isrc -Isrc3 $(CORE) tests/shotgl.c -o tests/shotgl $(SDL_L) $(GL_L) -lm
# 訳の漏れ
lang:
	python3 tools/chklang.py
install: shionari-gl
	install -Dm755 shionari-gl $(DESTDIR)$(PREFIX)/bin/shionari-gl
	install -Dm644 assets/shionari-gl.desktop $(DESTDIR)$(PREFIX)/share/applications/shionari-gl.desktop
	install -Dm644 assets/icon.png $(DESTDIR)$(PREFIX)/share/icons/hicolor/256x256/apps/shionari-gl.png
clean:
	rm -rf build build-win
	rm -f shionari-gl shionari-gl.exe tests/bot3 tests/fuzz3 tests/fuzzgl tests/shotgl
.PHONY: win chara wear arms foes title font weapons test testgl shot lang install clean
