# @NOME@: projeto feito por converte.py. Os ajustes ficam em ajustes.mk e jogo.json; ver LEIAME.md
BUILD_DIR = build
SOURCE_DIR = .
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
include ajustes.mk
KIT = kit
KIT_AOT = codigo
KIT_RAM_PS1 = 1
MODULOS = gte desenho som seq sistema dados mdec ponte
include $(KIT)/kit.mk
CFLAGS += $(EXTRA)

# mudar EXTRA em ajustes.mk refaz os modulos que olham para ele
$(BUILD_DIR)/kit/ponte/ponte64.o $(BUILD_DIR)/kit/laco/laco64.o: ajustes.mk

SOM = $(patsubst audio/%.wav,filesystem/x/%.wav64,$(AUDIO_ENTRA))
$(SOM): filesystem/x/%.wav64: audio/%.wav ajustes.mk
	@echo "    [SOM] $<"; $(N64_AUDIOCONV) $(or $(AUDIO_$*),$(AUDIO)) -o $(dir $@) $<

all: @ARQ@.z64
$(BUILD_DIR)/@ARQ@.dfs: $(KIT_DADOS) $(SOM) | cabe
$(BUILD_DIR)/@ARQ@.elf: $(BUILD_DIR)/main.o $(KIT_OBJ)
@ARQ@.z64: N64_ROM_TITLE = "@NOME@"
@ARQ@.z64: N64_ROM_CONTROLLER1 = n64,pak=controller
@ARQ@.z64: $(BUILD_DIR)/@ARQ@.dfs

# para antes de montar uma ROM que nenhum cartucho aceita
cabe: $(KIT_DADOS) $(SOM)
	@t=$$(du -sk filesystem | cut -f1); echo "    pasta filesystem: $$((t / 1024)) MB de $(ROM_MB)"; test $$t -lt $$(($(ROM_MB) * 1024 - 2300)) || { echo "nao cabe em $(ROM_MB) MB: veja 'Fazer caber' no LEIAME.md. Os maiores:"; $(MAKE) --no-print-directory tamanhos; false; }
tamanhos:
	@find filesystem -type f -size +63k -exec du -k {} + | sort -rn | head -40
clean:
	rm -rf $(BUILD_DIR) *.z64 $(SOM) filesystem/m
.PHONY: all cabe tamanhos clean
