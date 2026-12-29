# make N64_INST=/caminho/da/libdragon
BUILD_DIR = build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
KIT = @KIT@
MODULOS = @MODULOS@
include $(KIT)/kit.mk
# codigo do PS1 costuma quebrar as regras de ponteiro do C moderno e avisar de quase tudo
N64_CFLAGS += -fno-strict-aliasing -fwrapv -funsigned-char -Wno-error -Wno-misleading-indentation -Wno-implicit-function-declaration -Wno-int-conversion -Wno-incompatible-pointer-types
FONTES = $(wildcard src/*.c)
all: @ARQ@.z64
$(BUILD_DIR)/@ARQ@.elf: $(FONTES:%.c=$(BUILD_DIR)/%.o) $(KIT_OBJ)
# dados convertidos do SEU disco: descomente e ajuste. Nada disto vai para o repositorio
# filesystem/d/disco.tab: jogo.cue
#	mkdir -p filesystem $(BUILD_DIR); cc -O2 -o $(BUILD_DIR)/disco $(KIT)/sistema/disco.c; $(BUILD_DIR)/disco $< filesystem/d
# filesystem/s/bancos.tab: bancos
#	python3 $(KIT)/som/vab.py filesystem/s $<
filesystem/leia.txt:
	@mkdir -p filesystem; echo "@NOME@" > $@
$(BUILD_DIR)/@ARQ@.dfs: filesystem/leia.txt $(KIT_DADOS) $(shell find filesystem -type f 2>/dev/null)
@ARQ@.z64: N64_ROM_TITLE = "@NOME@"
@ARQ@.z64: N64_ROM_CONTROLLER1 = n64,pak=controller
@ARQ@.z64: $(BUILD_DIR)/@ARQ@.dfs
clean:
	rm -rf $(BUILD_DIR) *.z64
-include $(wildcard $(BUILD_DIR)/src/*.d $(BUILD_DIR)/kit/*/*.d)
.PHONY: all clean
