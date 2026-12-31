# SPDX-License-Identifier: GPL-2.0-or-later
#   make            build/pkg, without any game data
#   make try DEMO=FOLDER   build/try: the same with the folder's pak0.pak in it, for trials on this computer. Never to be given to anybody
#   the rest: kit/app.mk
KIT  ?= kit
CRT  := start
LOG_NAME := Quake2
Q    := third_party/yquake2/src
M    := third_party/musl
LIBC := $(patsubst $(M)/src/%.c,build/libc/%.o,$(sort $(wildcard $(M)/src/*.c)))
CORE_SRC := $(filter-out %/gl3_sdl.c,$(sort $(wildcard $(addprefix $(Q)/,client/cl_*.c client/curl/*.c client/input/gyro.c client/menu/*.c client/vid/vid.c common/*.c common/shared/*.c common/unzip/*.c common/unzip/miniz/*.c server/*.c)))) \
  $(addprefix $(Q)/client/sound/,ogg.c sdl.c sound.c wave.c openal.c qal.c)
REF_SRC  := $(filter-out %/gl3_sdl.c,$(sort $(wildcard $(Q)/client/refresh/gl3/*.c))) $(Q)/client/refresh/gl3/glad-gles3/src/glad.c $(addprefix $(Q)/client/refresh/files/,common.c models.c pcx.c stb.c surf.c wal.c pvs.c) $(Q)/common/shared/shared.c $(Q)/common/md4.c
GAME_SRC := $(addprefix $(Q)/common/shared/,flash.c rand.c shared.c) $(sort $(shell find $(Q)/game -name '*.c'))
CORE_OBJ := $(patsubst $(Q)/%.c,build/core/%.o,$(CORE_SRC)) build/core/sys.o build/core/in.o
REF_OBJ  := $(patsubst $(Q)/%.c,build/ref/%.o,$(REF_SRC)) build/ref/gl.o build/ref/hunk.o
GAME_OBJ := $(patsubst $(Q)/%.c,build/game/%.o,$(GAME_SRC))
OWN_OBJ  := $(LIBC) build/libc.o $(CORE_OBJ) $(REF_OBJ) $(GAME_OBJ)
include $(KIT)/app.mk
# The engine takes the unit for a small Unix: musl's headers, no Windows
UNIX := $(filter-out -Wall -fshort-wchar -mno-stack-arg-probe -I%,$(IHU_CFLAGS)) -w -U_WIN32 -U_MSC_VER -fno-ms-compatibility -fno-ms-extensions -fno-math-errno -ffp-contract=off -D_GNU_SOURCE -nostdinc -isystem $(M)/include -isystem $(shell clang -print-resource-dir)/include
SYS  := -Ishim
ENG  := $(UNIX) $(SYS) -DYQ2_IHU -DYQ2OSTYPE='"Sensus"' -DYQ2ARCH='"arm"' -DUSE_SDL2 -DNDEBUG -DNOUNCRYPT -U__DATE__ '-D__DATE__="$(VERSION)"'
HEAD := $(wildcard engine/*.h shim/*.h shim/*/*.h) Makefile
build/libc/%.o: $(M)/src/%.c Makefile ; @mkdir -p $(@D) build/own
	$(CC) $(UNIX) -I$(M)/src -I$(M)/internal -I$(M)/src/include $(SYS) -c $< -o $@
build/libc.o: engine/libc.c $(HEAD) | build
	$(CC) $(UNIX) -I$(M)/internal -I$(M)/src/include $(SYS) -c $< -o $@
build/core/sys.o build/core/in.o: build/core/%.o: engine/%.c $(HEAD) ; @mkdir -p $(@D)
	$(CC) $(ENG) -c $< -o $@
build/core/%.o: $(Q)/%.c $(HEAD) ; @mkdir -p $(@D)
	$(CC) $(ENG) -c $< -o $@
# the renderer and the game were libraries of their own, with names the engine has too: names.py gives them others
REF  := $(ENG) -DYQ2_GL3_GLES3 -DYQ2_GL3_GLES -I$(Q)/client/refresh/gl3/glad-gles3/include -include engine/ref_names.h
build/ref/gl.o build/ref/hunk.o: build/ref/%.o: engine/%.c $(HEAD) engine/ref_names.h ; @mkdir -p $(@D)
	$(CC) $(REF) -c $< -o $@
build/ref/%.o: $(Q)/%.c $(HEAD) engine/ref_names.h ; @mkdir -p $(@D)
	$(CC) $(REF) -c $< -o $@
build/game/%.o: $(Q)/%.c $(HEAD) engine/game_names.h ; @mkdir -p $(@D)
	$(CC) $(ENG) -include engine/game_names.h -c $< -o $@
.PHONY: try names
names: $(CORE_OBJ) $(REF_OBJ) $(GAME_OBJ) ; python3 engine/names.py
DEMO ?= data
try: pkg
	rm -rf build/try && cp -r build/pkg build/try && mkdir -p build/try/baseq2 && cp $(DEMO)/pak0.pak build/try/baseq2/
	$(if $(ARGS),echo '$(ARGS)' > build/try/q2args.txt)
