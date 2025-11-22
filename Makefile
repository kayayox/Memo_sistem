# Compilador y flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g -D_POSIX_C_SOURCE=200112L
LDFLAGS = -lpthread -lm

# Targets
TARGET = ecosystem_demo
LIBRARY = libmemory_ecosystem.a

# Fuentes
SOURCES = memory_ecosystem.c ecosystem_demo.c
OBJECTS = $(SOURCES:.c=.o)
LIB_OBJECTS = memory_ecosystem.o

# Reglas principales
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS) $(LDFLAGS)

# Biblioteca estática
$(LIBRARY): $(LIB_OBJECTS)
	ar rcs $(LIBRARY) $(LIB_OBJECTS)

# Objetos
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Tests y demos
test: $(TARGET)
	./$(TARGET)

demo: $(TARGET)
	./$(TARGET)

# Limpieza
clean:
	rm -f $(TARGET) $(LIBRARY) $(OBJECTS)

# Instalación (simbólica)
install: $(LIBRARY)
	cp $(LIBRARY) /usr/local/lib/
	cp memory_ecosystem.h /usr/local/include/

.PHONY: all test demo clean install
