# make N64_INST=/caminho/da/libdragon
BUILD_DIR = build
SOURCE_DIR = .
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
DES = ../../desenho
CFLAGS += -I$(DES) $(EXTRA)
all: desenho.z64
$(BUILD_DIR)/%.o: $(DES)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
# o microcodigo precisa estar ao lado dos fontes para a regra do SDK
rsp_tela64.S rsp_poli64.S: %: $(DES)/%
	cp $< $@
$(BUILD_DIR)/rsp_tela64.o: rsp_tela64.S
$(BUILD_DIR)/rsp_poli64.o: rsp_poli64.S
$(BUILD_DIR)/main.o: cena.h
$(BUILD_DIR)/desenho.elf: $(BUILD_DIR)/main.o $(BUILD_DIR)/tela64.o $(BUILD_DIR)/psyq_gpu.o $(BUILD_DIR)/rsp_tela64.o $(BUILD_DIR)/rsp_poli64.o
desenho.z64: N64_ROM_TITLE = "DESENHO64"
clean:
	rm -rf $(BUILD_DIR) rsp_tela64.S rsp_poli64.S *.z64
.PHONY: all clean
