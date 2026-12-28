BUILD_DIR = build
include $(N64_INST)/include/n64.mk
SOM = ../../som
CFLAGS += -I$(SOM)
all: som.z64
filesystem/banco.vab: faz_banco.py
	@mkdir -p filesystem; python3 $< $@
filesystem/s/bancos.tab: filesystem/banco.vab $(SOM)/vab.py
	python3 $(SOM)/vab.py filesystem/s $<
$(BUILD_DIR)/som.dfs: filesystem/s/bancos.tab filesystem/banco.vab
$(BUILD_DIR)/som64.o: $(SOM)/som64.c
	@mkdir -p $(dir $@); $(CC) -c $(CFLAGS) -o $@ $<
$(BUILD_DIR)/som.elf: $(BUILD_DIR)/main.o $(BUILD_DIR)/som64.o
som.z64: N64_ROM_TITLE = "SOM64"
som.z64: $(BUILD_DIR)/som.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem *.z64
.PHONY: all clean
