BUILD_DIR = build
SOURCE_DIR = .
include $(N64_INST)/include/n64.mk
KIT = ../..
CFLAGS += -I$(KIT)/dados -I$(KIT)/psx -Wno-error -Wno-misleading-indentation
all: mdec_rsp.z64
rsp_mdec64.S: $(KIT)/dados/rsp_mdec64.S
	cp $< $@
$(BUILD_DIR)/mdec64.o: $(KIT)/dados/mdec64.c
	@mkdir -p $(dir $@); $(CC) -c $(CFLAGS) -o $@ $<
$(BUILD_DIR)/rsp_mdec64.o: rsp_mdec64.S
$(BUILD_DIR)/mdec_rsp.dfs: $(wildcard filesystem/imagens/*)
$(BUILD_DIR)/mdec_rsp.elf: $(BUILD_DIR)/main.o $(BUILD_DIR)/mdec64.o $(BUILD_DIR)/rsp_mdec64.o
mdec_rsp.z64: N64_ROM_TITLE = "MDEC"
mdec_rsp.z64: $(BUILD_DIR)/mdec_rsp.dfs
clean:
	rm -rf $(BUILD_DIR) rsp_*.S *.z64
.PHONY: all clean
