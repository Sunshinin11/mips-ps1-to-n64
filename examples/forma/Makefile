# make N64_INST=/caminho/da/libdragon T3D=/caminho/do/tiny3d     (Tiny3D ja compilado: https://github.com/HailToDodongo/tiny3d)
BUILD_DIR = build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
include $(T3D)/t3d.mk
R = ../..
CFLAGS += -I$(R)/malha -I$(R)/gte -I$(R)/desenho $(EXTRA)
OBJ = main tela64 psyq_gpu gte64 psyq_gte malha64
all: forma.z64
vpath %.c $(R)/desenho $(R)/gte $(R)/malha
$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
filesystem/cena.m64: faz_modelo.py $(R)/malha/malha.py
	@mkdir -p filesystem
	python3 faz_modelo.py filesystem
$(BUILD_DIR)/forma.dfs: filesystem/cena.m64
$(BUILD_DIR)/forma.elf: $(OBJ:%=$(BUILD_DIR)/%.o)
forma.z64: N64_ROM_TITLE = "FORMA64"
forma.z64: $(BUILD_DIR)/forma.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem *.z64
.PHONY: all clean
