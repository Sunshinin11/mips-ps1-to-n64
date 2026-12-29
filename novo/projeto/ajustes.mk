# Seus ajustes. Nada aqui vem comprimido: cada escolha e sua.

# tamanho do cartucho, em MB
ROM_MB = 64

# ---- som do CD (falas e musicas): quais WAV entram na ROM e como
# audio/lista.txt diz o que e cada um. Para escolher: AUDIO_ENTRA = audio/000.wav audio/007.wav
AUDIO_ENTRA = $(wildcard audio/*.wav)
# 0 = sem compressao    vadpcm,search=true = 1/4 do tamanho    opus,space=2 = menor, gasta processador    ulc,quality=80
AUDIO = --wav-compress 0
# so para um arquivo (o 012.wav, por exemplo):
# AUDIO_012 = --wav-compress vadpcm,search=true

# ---- medidor: -DPONTE_MEDE escreve no log quantos quadros o jogo entregou a cada 5 segundos
EXTRA =
