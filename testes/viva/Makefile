BUILD_DIR = build
SOURCE_DIR = .
include $(N64_INST)/include/n64.mk
SOM = ../../som
CFLAGS += -I$(SOM) -Wno-error -Wno-misleading-indentation
all: viva.z64
rsp_eco64.S rsp_viva64.S: %: $(SOM)/%
	cp $< $@
$(BUILD_DIR)/%.o: $(SOM)/%.c
	@mkdir -p $(dir $@); $(CC) -c $(CFLAGS) -o $@ $<
$(BUILD_DIR)/rsp_eco64.o: rsp_eco64.S
$(BUILD_DIR)/rsp_viva64.o: rsp_viva64.S
$(BUILD_DIR)/main.o: $(SOM)/som64.c
$(BUILD_DIR)/viva.elf: $(BUILD_DIR)/main.o $(BUILD_DIR)/eco64.o $(BUILD_DIR)/rsp_eco64.o $(BUILD_DIR)/rsp_viva64.o
viva.z64: N64_ROM_TITLE = "VIVA"
clean:
	rm -rf $(BUILD_DIR) rsp_*.S *.z64
.PHONY: all clean
