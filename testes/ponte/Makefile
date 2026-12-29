# teste da ponte: um programa de PS1 usa todos os modulos do kit pelo tradutor.  make N64_INST=/caminho/da/libdragon  (com som/sdk/aplica.sh ja aplicado)
BUILD_DIR = build
SOURCE_DIR = .
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
KIT = ../..
MODULOS = gte desenho som seq sistema dados mdec ponte
KIT_RAM_PS1 = 1
JOGO_JSON = $(BUILD_DIR)/teste.json
include $(KIT)/kit.mk
HOSTCC ?= cc
B = $(BUILD_DIR)
X = $(N64_GCCPREFIX_TRIPLET)
PS1 = $(X)gcc -EL -mips1 -mabi=32 -mno-abicalls -msoft-float -G0 -O1 -ffreestanding -fno-builtin -fno-pic -w -std=gnu99
all: ponte.z64
$(B)/%.o1: %.c
	@mkdir -p $(B); $(PS1) -c $< -o $@
$(B)/varre.c: faz_varre.py $(KIT)/ponte/tabela.txt
	@mkdir -p $(B); python3 faz_varre.py > $@
$(B)/varre.o1: $(B)/varre.c
	$(PS1) -c $< -o $@
$(B)/lib.s: $(B)/jogo.o1 $(B)/varre.o1 faz_lib.py
	python3 faz_lib.py $(X)nm $(B)/jogo.o1 $(B)/varre.o1 > $@
$(B)/jogo.elf1: $(B)/jogo.o1 $(B)/lib.s
	$(X)as -EL -mips1 -mabi=32 -G0 $(B)/lib.s -o $(B)/lib.o1; $(X)ld -EL -T jogo.ld -e principal $(B)/jogo.o1 $(B)/varre.o1 $(B)/lib.o1 -o $@
	$(X)objcopy -O binary -j .text $@ $(B)/jogo.bin
	$(X)nm $@ | awk '$$3=="principal"{print substr($$1,length($$1)-7)}' > $(B)/entrada.txt
	$(X)nm $@ | awk '{print substr($$1,length($$1)-7), $$2, $$3}' > $(B)/nomes.txt
$(B)/filho.bin: $(B)/filho.o1
	sed 's/0x80100000/0x80140000/' modulo.ld > $(B)/filho.ld; $(X)ld -EL -T $(B)/filho.ld $< -o $(B)/filho.elf1 2>/dev/null; $(X)objcopy -O binary -j .text -j .data -j .rodata $(B)/filho.elf1 $@
$(B)/%.bin: $(B)/%.o1
	$(X)ld -EL -T modulo.ld $< -o $(B)/$*.elf1 2>/dev/null; $(X)objcopy -O binary -j .text -j .data -j .rodata $(B)/$*.elf1 $@
$(B)/disco.cue: $(B)/jogo.elf1 $(B)/mod1.bin $(B)/mod2.bin $(B)/filho.bin faz_disco.py
	python3 $(KIT)/examples/som/faz_banco.py $(B)/banco.vab; python3 $(KIT)/examples/sequencia/faz_musica.py $(B); python3 faz_disco.py $(B) $(B)/disco.bin
	printf 'FILE "disco.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n' > $@
filesystem/d/disco.tab: $(B)/disco.cue $(KIT)/sistema/disco.c
	@mkdir -p filesystem $(B)/arq; $(HOSTCC) -O2 -w -o $(B)/disco $(KIT)/sistema/disco.c; $(B)/disco $< $(dir $@); cp -r $(dir $@). $(B)/arq
	python3 $(KIT)/som/vab.py filesystem/s $(B)/banco.vab --soltas $(B)/arq/SOM/SOLTAS.VB
	python3 $(KIT)/dados/xa.py $< filesystem/x
$(B)/teste.json: teste.json.in filesystem/d/disco.tab
	cp $< $@; cp $(B)/arq/TESTE.EXE $(B)/teste.exe; cp $(B)/arq/FILHO.EXE $(B)/filho.exe

$(B)/ponte.dfs: filesystem/d/disco.tab $(KIT_DADOS)
$(B)/ponte.elf: $(B)/main.o $(KIT_OBJ)
$(B)/ponte.elf: N64_LDFLAGS += --wrap=audio_write_begin --wrap=audio_write_end
ponte.z64: N64_ROM_TITLE = "PONTE64"
ponte.z64: N64_ROM_CONTROLLER1 = n64,pak=controller
ponte.z64: $(B)/ponte.dfs
# o $$sp nunca pode ficar pela metade fora da entrada de excecao: uma interrupcao ali estraga a memoria
all: confere
confere: $(B)/ponte.elf
	@$(X)objdump -d $< | awk '/^[0-9a-f]+ </{f=$$2} /\tlui\tsp,/ && f !~ /ps1aot_int|_start|entry/{print "  ERRO: $$sp montado em duas partes em " f; r=1} END{exit r}'
clean:
	rm -rf $(B) filesystem *.z64
.PHONY: all clean confere
