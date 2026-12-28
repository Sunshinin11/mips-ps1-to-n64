# make N64_INST=/caminho/da/libdragon
BUILD_DIR = build
include $(N64_INST)/include/n64.mk
GTE = ../../gte
CFLAGS += -I$(GTE) $(EXTRA)
all: gte.z64
$(BUILD_DIR)/main.o: esperado.inc casos.h libgte.h
$(BUILD_DIR)/%.o: $(GTE)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD_DIR)/gte.elf: $(BUILD_DIR)/main.o $(BUILD_DIR)/gte64.o $(BUILD_DIR)/gte64_lote.o $(BUILD_DIR)/psyq_gte.o
gte.z64: N64_ROM_TITLE = "GTE64"
clean:
	rm -rf $(BUILD_DIR) *.z64
.PHONY: all clean
