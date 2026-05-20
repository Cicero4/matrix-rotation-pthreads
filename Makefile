# ===========================================================
# Makefile - Projeto Rotaciona Matriz
# Disciplina: TT304 - Sistemas Operacionais
# Prof. Andre Leon S. Gradvohl, Dr.
#
# Uso:
#   make           - Compila o programa
#   make gera      - Gera arquivo de teste matriz.dat (1000x1000)
#   make testa1    - Executa com 1 thread
#   make testa2    - Executa com 2 threads
#   make testa4    - Executa com 4 threads
#   make testa8    - Executa com 8 threads
#   make limpa     - Remove binarios e arquivos gerados
# ===========================================================

CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=c99
LIBS    = -lpthread -lrt

TARGET  = rotacionaMat
SRC     = rotacionaMat.c

N       = 1000
ENTRADA = matriz.dat
SAIDA   = matriz.rot

# --- Alvo padrao: compilar o programa ---
all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LIBS)

# --- Gerador de matriz de teste ---
# Cria um arquivo matriz.dat com N x N inteiros aleatorios (entre -9999 e 9999)
gera: geraMatriz
	./geraMatriz $(N) $(ENTRADA)

geraMatriz: geraMatriz.c
	$(CC) $(CFLAGS) -o geraMatriz geraMatriz.c

# --- Execucoes dos experimentos ---
testa1: $(TARGET)
	./$(TARGET) $(N) 1 $(ENTRADA) $(SAIDA)

testa2: $(TARGET)
	./$(TARGET) $(N) 2 $(ENTRADA) $(SAIDA)

testa4: $(TARGET)
	./$(TARGET) $(N) 4 $(ENTRADA) $(SAIDA)

testa8: $(TARGET)
	./$(TARGET) $(N) 8 $(ENTRADA) $(SAIDA)

# --- Limpeza ---
limpa:
	rm -f $(TARGET) geraMatriz *.rot *.o

.PHONY: all gera testa1 testa2 testa4 testa8 limpa
