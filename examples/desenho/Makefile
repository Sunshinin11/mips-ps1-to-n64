# make N64_INST=/caminho/da/libdragon
BUILD_DIR = build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
DES = ../../desenho
CFLAGS += -I$(DES) $(EXTRA)
all: desenho.z64
$(BUILD_DIR)/%.o: $(DES)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD_DIR)/main.o: cena.h
$(BUILD_DIR)/desenho.elf: $(BUILD_DIR)/main.o $(BUILD_DIR)/tela64.o $(BUILD_DIR)/psyq_gpu.o
desenho.z64: N64_ROM_TITLE = "DESENHO64"
clean:
	rm -rf $(BUILD_DIR) *.z64
.PHONY: all clean
