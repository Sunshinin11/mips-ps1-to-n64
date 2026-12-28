BUILD_DIR = build
include $(N64_INST)/include/n64.mk
DADOS = ../../dados
CFLAGS += -I$(DADOS)
all: dados.z64
filesystem/bola.sprite: faz_tim.py $(DADOS)/tim.py
	python3 faz_tim.py $(BUILD_DIR)/tim; mkdir -p filesystem; python3 $(DADOS)/tim.py sprite filesystem $(BUILD_DIR)/tim; cp $(BUILD_DIR)/tim/bola.tim filesystem/
$(BUILD_DIR)/dados.dfs: filesystem/bola.sprite
$(BUILD_DIR)/dados.elf: $(BUILD_DIR)/main.o
dados.z64: N64_ROM_TITLE = "DADOS64"
dados.z64: $(BUILD_DIR)/dados.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem *.z64
.PHONY: all clean
