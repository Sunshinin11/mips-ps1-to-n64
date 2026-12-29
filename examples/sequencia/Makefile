BUILD_DIR = build
SOURCE_DIR = .
include $(N64_INST)/include/n64.mk
SOM = ../../som
CFLAGS += -I$(SOM)
all: sequencia.z64
filesystem/banco.vab: ../som/faz_banco.py
	@mkdir -p filesystem; python3 $< $@
filesystem/musica.seq: faz_musica.py
	@mkdir -p filesystem; python3 $< filesystem
filesystem/s/bancos.tab: filesystem/banco.vab $(SOM)/vab.py
	python3 $(SOM)/vab.py filesystem/s $<
$(BUILD_DIR)/sequencia.dfs: filesystem/s/bancos.tab filesystem/banco.vab filesystem/musica.seq
$(BUILD_DIR)/%.o: $(SOM)/%.c
	@mkdir -p $(dir $@); $(CC) -c $(CFLAGS) -o $@ $<
# o microcodigo precisa estar ao lado dos fontes para a regra do SDK
rsp_eco64.S rsp_viva64.S: %: $(SOM)/%
	cp $< $@
$(BUILD_DIR)/rsp_eco64.o: rsp_eco64.S
$(BUILD_DIR)/rsp_viva64.o: rsp_viva64.S
$(BUILD_DIR)/sequencia.elf: $(BUILD_DIR)/main.o $(BUILD_DIR)/som64.o $(BUILD_DIR)/seq64.o $(BUILD_DIR)/eco64.o $(BUILD_DIR)/rsp_eco64.o $(BUILD_DIR)/rsp_viva64.o
sequencia.z64: N64_ROM_TITLE = "SEQ64"
sequencia.z64: $(BUILD_DIR)/sequencia.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem rsp_eco64.S rsp_viva64.S *.z64
.PHONY: all clean
