BUILD_DIR = build
SOURCE_DIR = .
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
DES = ../../desenho
CFLAGS += -I$(DES) -Wno-error
all: imagem.z64
rsp_tela64.S rsp_poli64.S: %: $(DES)/%
	cp $< $@
$(BUILD_DIR)/rsp_tela64.o: rsp_tela64.S
$(BUILD_DIR)/rsp_poli64.o: rsp_poli64.S
$(BUILD_DIR)/main.o: $(DES)/tela64.c $(DES)/tela64.h
$(BUILD_DIR)/imagem.elf: $(BUILD_DIR)/main.o $(BUILD_DIR)/rsp_tela64.o $(BUILD_DIR)/rsp_poli64.o
imagem.z64: N64_ROM_TITLE = "IMAGEM"
clean:
	rm -rf $(BUILD_DIR) rsp_tela64.S rsp_poli64.S *.z64
.PHONY: all clean
