BUILD_DIR = build
include $(N64_INST)/include/n64.mk
SIS = ../../sistema
HOSTCC ?= cc
CFLAGS += -I$(SIS) -I$(BUILD_DIR)
all: sistema.z64
$(BUILD_DIR)/disco: $(SIS)/disco.c $(SIS)/lz64.h
	@mkdir -p $(dir $@); $(HOSTCC) -O2 -o $@ $<
$(BUILD_DIR)/disco.iso: faz_disco.py
	@mkdir -p $(dir $@); python3 $< $@ $(BUILD_DIR)/lista.inc
filesystem/disco.pak: $(BUILD_DIR)/disco.iso $(BUILD_DIR)/disco
	@mkdir -p filesystem; $(BUILD_DIR)/disco $< $@
$(BUILD_DIR)/main.o: $(BUILD_DIR)/disco.iso
$(BUILD_DIR)/sistema.dfs: filesystem/disco.pak
$(BUILD_DIR)/%.o: $(SIS)/%.c
	@mkdir -p $(dir $@); $(CC) -c $(CFLAGS) -o $@ $<
$(BUILD_DIR)/sistema.elf: $(addprefix $(BUILD_DIR)/,main.o disco64.o controle64.o cartao64.o psyq64.o)
sistema.z64: N64_ROM_TITLE = "SISTEMA64"
sistema.z64: N64_ROM_CONTROLLER1 = n64,pak=controller
sistema.z64: $(BUILD_DIR)/sistema.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem *.z64
.PHONY: all clean
