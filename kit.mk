# kit.mk: liga os modulos do kit a um projeto da libdragon. Use depois de n64.mk:
#     KIT = /caminho/deste/repositorio
#     MODULOS = gte desenho malha som seq sistema dados mdec
#     include $(KIT)/kit.mk
#     $(BUILD_DIR)/jogo.elf: $(MEUS_OBJETOS) $(KIT_OBJ)
# Os cabecalhos com os nomes do PS1 (libgpu.h, libgte.h, libsnd.h...) entram junto: <libgpu.h> e <psxsdk/libgpu.h> funcionam.
# ponte e para jogo SEM C: traduz o executavel descrito em JOGO_JSON (padrao: jogo.json) e liga cada biblioteca dele aos modulos acima. Pede KIT_RAM_PS1 = 1.
# malha pede T3D = pasta do Tiny3D ja compilado, e LIBDRAGON_PREVIEW = 2 antes do n64.mk. desenho tambem pede LIBDRAGON_PREVIEW = 2.
all:                                    # para o primeiro alvo continuar sendo o do projeto
kit_tem = $(filter $(1),$(MODULOS))
KIT_FONTES :=
KIT_FONTES += $(if $(call kit_tem,gte),gte/gte64.c gte/gte64_lote.c gte/psyq_gte.c)
KIT_FONTES += $(if $(call kit_tem,desenho),desenho/tela64.c desenho/psyq_gpu.c)
KIT_FONTES += $(if $(and $(call kit_tem,desenho),$(call kit_tem,gte)),desenho/psyq_divide.c desenho/psyq_gs.c)
KIT_FONTES += $(if $(call kit_tem,malha),malha/malha64.c $(if $(call kit_tem,gte),,gte/gte64.c gte/psyq_gte.c))
KIT_FONTES += $(if $(call kit_tem,som),som/som64.c som/eco64.c som/psyq_som.c som/psyq_som2.c)
KIT_FONTES += $(if $(call kit_tem,seq),som/seq64.c)
KIT_FONTES += $(if $(call kit_tem,sistema),sistema/disco64.c sistema/controle64.c sistema/cartao64.c sistema/psyq64.c sistema/ds64.c sistema/bios64.c sistema/tarefa64.c sistema/mcrd64.c sistema/st64.c sistema/libc64.c sistema/extra64.c $(if $(KIT_RAM_PS1),sistema/ram64.c))
# abertura do dragao da libdragon, em todo projeto. KIT_LOGO = 0 tira; KIT_FS e a pasta que vira o sistema de arquivos da ROM
KIT_LOGO ?= 1
KIT_FS ?= $(N64_MKDFS_ROOT)
ifeq ($(KIT_LOGO),1)
KIT_FONTES += sistema/logo64.c
CFLAGS += -DKIT_LOGO -I$(KIT)/sistema
KIT_INTRO := $(patsubst %.png,$(KIT_FS)/intro/%.sprite,$(notdir $(wildcard $(KIT)/sistema/intro/*.png)))
ifneq ($(filter-out $(wildcard $(KIT_INTRO)),$(KIT_INTRO)),)
KIT_NADA := $(shell mkdir -p $(KIT_FS)/intro && $(N64_MKSPRITE) -f I8 -o $(KIT_FS)/intro $(KIT)/sistema/intro/*.png >&2; touch $(KIT_FS)/intro)
endif
endif
KIT_FONTES += $(if $(call kit_tem,mdec),dados/mdec64.c dados/encspu64.c)
KIT_FONTES += $(if $(call kit_tem,dados),dados/filme64.c dados/xa64.c)
KIT_FONTES += $(if $(call kit_tem,ponte),ponte/ponte64.c ponte/aparelho64.c runtime/ps1aot.c)
KIT_OBJ := $(patsubst %.c,$(BUILD_DIR)/kit/%.o,$(strip $(KIT_FONTES))) $(if $(call kit_tem,som),$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_eco64.o $(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_viva64.o) $(if $(call kit_tem,desenho),$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_tela64.o $(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_poli64.o $(if $(call kit_tem,ponte),$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_pac64.o)) $(if $(call kit_tem,sistema),$(BUILD_DIR)/kit/sistema/tarefa64_troca.o) $(if $(call kit_tem,mdec),$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_mdec64.o)
CFLAGS += $(addprefix -I$(KIT)/,psx gte desenho malha som sistema dados $(if $(call kit_tem,ponte),ponte runtime)) $(foreach m,$(MODULOS),-DKIT_$(m))
ifneq ($(call kit_tem,malha),)
ifeq ($(T3D),)
$(error o modulo malha precisa de T3D = pasta do Tiny3D compilado)
endif
include $(T3D)/t3d.mk
endif
$(BUILD_DIR)/kit/som/psyq_som.o $(BUILD_DIR)/kit/som/psyq_som2.o: CFLAGS += $(if $(call kit_tem,seq),-DCOM_SEQ)
# jogo com enderecos fixos do PS1: o programa vai para cima dos 2 MB dele (ver sistema/ram64.h)
ifneq ($(KIT_RAM_PS1),)
CFLAGS += -DKIT_RAM_PS1
N64_LDFLAGS := $(patsubst -Tn64.ld,-T$(BUILD_DIR)/kit/ram_ps1.ld,$(N64_LDFLAGS))
$(KIT_OBJ): | $(BUILD_DIR)/kit/ram_ps1.ld
$(BUILD_DIR)/kit/ram_ps1.ld: $(N64_LIBDIR)/n64.ld
	@mkdir -p $(dir $@); sed 's/0x80000400/0x80200000/g' $< > $@
endif
ifneq ($(call kit_tem,ponte),)
PYTHON ?= python3
JOGO_JSON ?= jogo.json
# o codigo do jogo traduzido (.S e .c) fica em KIT_AOT; os objetos, em KIT_AOTO. Num projeto feito por converte.py, KIT_AOT = codigo: os arquivos sao seus,
# podem ser mexidos a mao, e so "make traduz" escreve por cima deles
KIT_AOT ?= $(BUILD_DIR)/aot
KIT_AOTO = $(BUILD_DIR)/aot
KIT_OBJ += $(KIT_AOTO)/tudo.o $(KIT_AOTO)/importa.o $(KIT_AOTO)/ponte_nat.o $(KIT_AOTO)/gte_ops.o $(KIT_AOTO)/gte_ops_s.o $(BUILD_DIR)/kit/runtime/ps1aot_rt.o
CFLAGS += -DTELA64_PALAVRAS -DGTE64_PS1 -I$(KIT_AOT)
KIT_AS = $(N64_GCCPREFIX_TRIPLET)gcc -march=vr4300 -mabi=o64 -G 0 -I$(KIT)/gte -c
KIT_TRADUZ = $(PYTHON) $(KIT)/translate.py $(JOGO_JSON) $(KIT_AOT)
ifeq ($(KIT_AOT),$(KIT_AOTO))
$(KIT_AOT)/imagens.txt: $(JOGO_JSON) $(wildcard $(KIT)/*.py $(KIT)/laco/laco.py $(KIT)/laco/*.inc $(KIT)/ponte/*.py $(KIT)/ponte/tabela.txt)
	@mkdir -p $(dir $@); $(KIT_TRADUZ) || test "$(ACEITA_FALTAS)"
endif
traduz:
	@mkdir -p $(KIT_AOT); $(KIT_TRADUZ) || test "$(ACEITA_FALTAS)"
.PHONY: traduz
# os modulos do jogo (imagens sem "resident") ficam na ROM e entram na memoria quando o jogo os carrega (ponte/modulos.py)
$(KIT_AOTO)/tudo.o: $(KIT_AOT)/imagens.txt $(wildcard $(KIT_AOT)/*.S)
	@mkdir -p $(dir $@)
	for i in $$(cat $<); do $(KIT_AS) $(KIT_AOT)/$$i.S -o $(KIT_AOTO)/$$i.o || exit 1; done; $(N64_GCCPREFIX_TRIPLET)ld -r $$(grep -vxFf $(KIT_AOT)/modulos.txt $< | sed 's|.*|$(KIT_AOTO)/&.o|') -o $@
$(KIT_FS)/m/lista.txt: $(KIT_AOTO)/tudo.o $(KIT)/ponte/modulos.py
	$(PYTHON) $(KIT)/ponte/modulos.py $(KIT_AOT) $(KIT_FS)/m $(N64_INST)/bin/mkasset $(KIT_AOTO)
$(KIT_AOTO)/importa.o: $(KIT_FS)/m/lista.txt
	$(CC) -c $(CFLAGS) -w -o $@ $(KIT_AOTO)/importa.c
KIT_DADOS += $(KIT_FS)/m/lista.txt
$(KIT_AOTO)/ponte_nat.o: $(KIT_AOT)/imagens.txt $(KIT)/ponte/ponte64_nat.h $(wildcard $(KIT_AOT)/ponte_nat.c)
	@mkdir -p $(dir $@); $(CC) -c $(CFLAGS) -w -o $@ $(KIT_AOT)/ponte_nat.c
# as contas do GTE: quem chama ja guardou os registradores que importam (gteseq em ps1aot.py)
$(KIT_AOTO)/gte_ops.o: $(KIT_AOT)/imagens.txt $(KIT)/gte/gte64_aot.h $(KIT)/gte/gte64_ops.h $(KIT)/gte/gte64.h
	@mkdir -p $(dir $@); if test -f $(KIT_AOT)/gte_ops.c; then cp $(KIT_AOT)/gte_ops.c $(KIT_AOTO)/gte_op.c; else : > $(KIT_AOTO)/gte_op.c; fi; $(CC) -c $(CFLAGS) -o $@ $(KIT_AOTO)/gte_op.c
# "rsp" no JSON: lacos de desenho do jogo traduzidos para o RSP (laco/laco.py). Quantos microcodigos sao so se sabe depois da traducao: uma segunda chamada do make monta cada um
ifneq ($(shell grep -l '"rsp"' $(JOGO_JSON) 2>/dev/null),)
KIT_OBJ += $(BUILD_DIR)/kit/laco/laco64.o $(KIT_AOTO)/laco_t.o $(KIT_AOTO)/rsp_lacos.o
CFLAGS += -I$(KIT)/laco
$(KIT_AOTO)/laco_t.o: $(KIT_AOT)/imagens.txt
	@mkdir -p $(dir $@); $(CC) -c $(CFLAGS) -o $@ $(KIT_AOT)/laco_t.c
$(KIT_AOTO)/rsp_lacos.o: $(KIT_AOT)/imagens.txt $(wildcard $(KIT_AOT)/rsp_laco*.S)
	@mkdir -p $(dir $@); $(MAKE) --no-print-directory $$(sed 's|.*|$(BUILD_DIR)/$(KIT_AOT)/&.o|' $(KIT_AOT)/lacos.txt)
	$(N64_GCCPREFIX_TRIPLET)ld -r $$(sed 's|.*|$(BUILD_DIR)/$(KIT_AOT)/&.o|' $(KIT_AOT)/lacos.txt) -o $@
$(BUILD_DIR)/$(KIT_AOT)/rsp_laco%.o: $(KIT_AOT)/rsp_laco%.S
endif
$(KIT_AOTO)/gte_ops_s.o: $(KIT_AOT)/imagens.txt $(KIT)/gte/gte64_aot.inc
	@mkdir -p $(dir $@); if test -f $(KIT_AOT)/gte_ops.S; then $(KIT_AS) $(KIT_AOT)/gte_ops.S -o $@; else : | $(KIT_AS) -x assembler - -o $@; fi
$(BUILD_DIR)/kit/runtime/ps1aot_rt.o: $(KIT)/runtime/ps1aot_rt.S
	@mkdir -p $(dir $@); $(KIT_AS) $< -o $@
endif
$(BUILD_DIR)/kit/sistema/tarefa64_troca.o: $(KIT)/sistema/tarefa64_troca.S
	@mkdir -p $(dir $@); $(CC) -c $(filter-out -std=% -Wa$(comma)%,$(CFLAGS)) -o $@ $<
$(BUILD_DIR)/kit/%.o: $(KIT)/%.c
	@mkdir -p $(dir $@)
	@echo "    [KIT] $*"
	$(CC) -c $(CFLAGS) -Wno-error -Wno-misleading-indentation -o $@ $<
# a regra de microcodigo do SDK procura o fonte dentro do projeto (SOURCE_DIR, que tem de ser "."): vai uma copia para a pasta de montagem
$(BUILD_DIR)/kit/rsp_eco64.S $(BUILD_DIR)/kit/rsp_viva64.S: $(BUILD_DIR)/kit/%.S: $(KIT)/som/%.S
	@mkdir -p $(dir $@); cp $< $@
$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_eco64.o: $(BUILD_DIR)/kit/rsp_eco64.S
$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_viva64.o: $(BUILD_DIR)/kit/rsp_viva64.S
$(BUILD_DIR)/kit/rsp_tela64.S $(BUILD_DIR)/kit/rsp_poli64.S $(BUILD_DIR)/kit/rsp_pac64.S: $(BUILD_DIR)/kit/%.S: $(KIT)/desenho/%.S
	@mkdir -p $(dir $@); cp $< $@
$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_tela64.o: $(BUILD_DIR)/kit/rsp_tela64.S
$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_poli64.o: $(BUILD_DIR)/kit/rsp_poli64.S
$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_pac64.o: $(BUILD_DIR)/kit/rsp_pac64.S
$(BUILD_DIR)/kit/rsp_mdec64.S: $(BUILD_DIR)/kit/%.S: $(KIT)/dados/%.S
	@mkdir -p $(dir $@); cp $< $@
$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_mdec64.o: $(BUILD_DIR)/kit/rsp_mdec64.S
# ordem das funcoes na memoria achada por ordem/ordem.py: menos brigas pelo cache de codigo
# sem ordem.ld no projeto vale a padrao, que so arruma as funcoes do conversor
KIT_ORDEM ?= $(or $(wildcard ordem.ld),$(wildcard $(KIT)/ordem/padrao.ld))
ifneq ($(KIT_ORDEM),)
N64_LDFLAGS += --section-ordering-file=$(KIT_ORDEM)
$(KIT_OBJ): | $(KIT_ORDEM)
endif
