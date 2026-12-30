# make -C tools/trailer
R    = ../..
F    = -std=gnu11 -O2 -Wall -Wno-unused-function -Wno-unused-variable -Wno-misleading-indentation -ffast-math -DARENA=1200 -DGLVER $(shell pkg-config --cflags sdl2) -Isrc -Isrc3 -Itools/trailer
G    = src/cfg.c src/lang.c src/keys.c src/rig.c src/bg.c src/player.c src3/fx3.c src3/cast3.c src3/game3.c tools/trailer/boss_t.c tools/trailer/ui_t.c tools/trailer/audio_t.c tools/trailer/shoot.c
GL   = srcgl/gfx_sw.c srcgl/gfx_gl.c srcgl/chara.c srcgl/stage.c srcgl/title.c
all: brain.h
	cd $(R) && ($(CC) $(F) -DSIM $(G) src/gfx.c -o tools/trailer/sim $(shell pkg-config --libs sdl2) -lm & $(CC) $(F) $(G) $(GL) -o tools/trailer/shoot $(shell pkg-config --libs sdl2) -lGL -lm & wait)
brain.h: $(R)/tests/test3.c
	sed -n '/^static float gauss/,/^  return p;}/p' $< > $@
