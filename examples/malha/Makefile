# make N64_INST=/caminho/da/libdragon T3D=/caminho/do/tiny3d     (Tiny3D ja compilado: https://github.com/HailToDodongo/tiny3d)
BUILD_DIR = build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
include $(T3D)/t3d.mk
R = ../..
CFLAGS += -I$(R)/malha -I$(R)/gte -I$(R)/desenho $(EXTRA)
OBJ = main tela64 psyq_gpu gte64 psyq_gte malha64
all: malha.z64
vpath %.c $(R)/desenho $(R)/gte $(R)/malha
$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
filesystem/cena.m64: faz_modelo.py $(R)/malha/malha.py
	@mkdir -p filesystem $(BUILD_DIR)/tmd
	python3 faz_modelo.py $(BUILD_DIR)/tmd
	python3 $(R)/malha/malha.py tmd $@ $(BUILD_DIR)/tmd/cena.tmd $(BUILD_DIR)/tmd/pedra.tim $(BUILD_DIR)/tmd/piso.tim
	cp $(BUILD_DIR)/tmd/* filesystem/
$(BUILD_DIR)/malha.dfs: filesystem/cena.m64
$(BUILD_DIR)/malha.elf: $(OBJ:%=$(BUILD_DIR)/%.o)
malha.z64: N64_ROM_TITLE = "MALHA64"
malha.z64: $(BUILD_DIR)/malha.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem *.z64
.PHONY: all clean
