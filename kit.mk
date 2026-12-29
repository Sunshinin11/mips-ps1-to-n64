# kit.mk: liga os modulos do kit a um projeto da libdragon. Use depois de n64.mk:
#     KIT = /caminho/deste/repositorio
#     MODULOS = gte desenho malha som seq sistema dados mdec
#     include $(KIT)/kit.mk
#     $(BUILD_DIR)/jogo.elf: $(MEUS_OBJETOS) $(KIT_OBJ)
# Os cabecalhos com os nomes do PS1 (libgpu.h, libgte.h, libsnd.h...) entram junto: <libgpu.h> e <psxsdk/libgpu.h> funcionam.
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
KIT_FONTES += $(if $(call kit_tem,mdec),dados/mdec64.c dados/encspu64.c)
KIT_FONTES += $(if $(call kit_tem,dados),dados/filme64.c dados/xa64.c)
KIT_OBJ := $(patsubst %.c,$(BUILD_DIR)/kit/%.o,$(strip $(KIT_FONTES))) $(if $(call kit_tem,som),$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_eco64.o) $(if $(call kit_tem,sistema),$(BUILD_DIR)/kit/sistema/tarefa64_troca.o)
CFLAGS += $(addprefix -I$(KIT)/,psx gte desenho malha som sistema dados) $(foreach m,$(MODULOS),-DKIT_$(m))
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
KIT_OBJ += $(BUILD_DIR)/kit/ram_ps1.ld.ok
$(BUILD_DIR)/kit/ram_ps1.ld: $(N64_LIBDIR)/n64.ld
	@mkdir -p $(dir $@); sed 's/0x80000400/0x80200000/g' $< > $@
endif
$(BUILD_DIR)/kit/sistema/tarefa64_troca.o: $(KIT)/sistema/tarefa64_troca.S
	@mkdir -p $(dir $@); $(CC) -c $(filter-out -std=% -Wa$(comma)%,$(CFLAGS)) -o $@ $<
$(BUILD_DIR)/kit/%.o: $(KIT)/%.c
	@mkdir -p $(dir $@)
	@echo "    [KIT] $*"
	$(CC) -c $(CFLAGS) -o $@ $<
# a regra de microcodigo do SDK procura o fonte dentro do projeto (SOURCE_DIR, que tem de ser "."): vai uma copia para a pasta de montagem
$(BUILD_DIR)/kit/rsp_eco64.S: $(KIT)/som/rsp_eco64.S
	@mkdir -p $(dir $@); cp $< $@
$(BUILD_DIR)/$(BUILD_DIR)/kit/rsp_eco64.o: $(BUILD_DIR)/kit/rsp_eco64.S
