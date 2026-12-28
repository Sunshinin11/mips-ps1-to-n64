# make N64_INST=/caminho/da/libdragon
BUILD_DIR = build
include $(N64_INST)/include/n64.mk
PYTHON ?= python3
ROOT = ../..
CFLAGS += -I$(ROOT)/runtime -I$(ROOT)/gte -I$(BUILD_DIR) -DGTE64_PS1
# A RAM do jogo ocupa 0x80000000-0x801FFFFF, no endereco do PS1; o programa do N64 fica logo acima.
N64_LDFLAGS := $(patsubst -Tn64.ld,-T$(BUILD_DIR)/ps1aot.ld,$(N64_LDFLAGS))

all: hello.z64
hello.z64: N64_ROM_TITLE = "ps1aot hello"
hello.z64: $(BUILD_DIR)/hello.elf
$(BUILD_DIR)/hello.elf: $(BUILD_DIR)/main.o $(BUILD_DIR)/ps1aot.o $(BUILD_DIR)/ps1aot_rt.o $(BUILD_DIR)/hello.o $(BUILD_DIR)/data.o $(BUILD_DIR)/gte64.o $(BUILD_DIR)/gte_ops.o $(BUILD_DIR)/gte_ops_s.o | $(BUILD_DIR)/ps1aot.ld

$(BUILD_DIR)/ps1aot.ld: $(N64_LIBDIR)/n64.ld
	@mkdir -p $(BUILD_DIR)
	sed 's/0x80000400/0x80200000/g' $< > $@
# o "jogo": MIPS I little-endian, como no PS1
$(BUILD_DIR)/game.bin: game.s
	@mkdir -p $(BUILD_DIR)
	$(N64_GCCPREFIX_TRIPLET)as -EL -mips1 -mabi=32 -G0 $< -o $(BUILD_DIR)/game.o
	$(N64_GCCPREFIX_TRIPLET)ld -EL -Ttext 0x80010000 -e start $(BUILD_DIR)/game.o -o $(BUILD_DIR)/game.elf
	$(N64_GCCPREFIX_TRIPLET)objcopy -O binary -j .text -j .data $(BUILD_DIR)/game.elf $@
$(BUILD_DIR)/hello.json: hello.json.in $(BUILD_DIR)/game.bin
	@sym() { $(N64_GCCPREFIX_TRIPLET)nm $(BUILD_DIR)/game.elf | awk -v n=$$1 '$$3==n{print "0x" substr($$1,length($$1)-7)}'; }; \
	sed "s/@start@/$$(sym start)/; s/@teste_gte@/$$(sym teste_gte)/; s/@print@/$$(sym print)/; s/@square@/$$(sym square)/" $< > $@; \
	printf '#define GAME_BASE 0x80010000u\n#define GAME_START %su\n#define GAME_BYTES %su\n#define GAME_GTE %su\n' $$(sym start) $$(sym bytes) $$(sym teste_gte) > $(BUILD_DIR)/symbols.h
$(BUILD_DIR)/hello.S: $(BUILD_DIR)/hello.json $(ROOT)/ps1aot.py $(ROOT)/translate.py
	$(PYTHON) $(ROOT)/translate.py $< $(BUILD_DIR)
$(BUILD_DIR)/hello.o: $(BUILD_DIR)/hello.S
	$(N64_CC) -march=vr4300 -mabi=o64 -G 0 -c $< -o $@
# GTE: as contas usadas pelo jogo (gte_ops.c, gte_ops.S). O codigo do jogo conta que elas nao mexem em registrador nenhum
$(BUILD_DIR)/gte_ops.c $(BUILD_DIR)/gte_ops.S: $(BUILD_DIR)/hello.S
$(BUILD_DIR)/gte_ops.o: $(BUILD_DIR)/gte_ops.c
	$(CC) $(CFLAGS) $(foreach r,2 3 4 5 6 7 8 9 10 11 12 13 14 15 24 25,-fcall-saved-$(r)) -c $< -o $@
$(BUILD_DIR)/gte_ops_s.o: $(BUILD_DIR)/gte_ops.S
	$(N64_CC) -march=vr4300 -mabi=o64 -G 0 -I$(ROOT)/gte -c $< -o $@
$(BUILD_DIR)/gte64.o: $(ROOT)/gte/gte64.c
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD_DIR)/ps1aot_rt.o: $(ROOT)/runtime/ps1aot_rt.S
	$(N64_CC) -march=vr4300 -mabi=o64 -G 0 -c $< -o $@
$(BUILD_DIR)/ps1aot.o: $(ROOT)/runtime/ps1aot.c
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD_DIR)/main.o: main.c $(BUILD_DIR)/hello.json
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD_DIR)/data.o: $(BUILD_DIR)/game.bin
	printf '.section .rodata\n.align 4\n.globl game_bin,game_bin_end\ngame_bin: .incbin "$<"\ngame_bin_end:\n' > $(BUILD_DIR)/data.S
	$(N64_CC) -march=vr4300 -mabi=o64 -G 0 -c $(BUILD_DIR)/data.S -o $@

clean:
	rm -rf $(BUILD_DIR) *.z64
.PHONY: all clean
