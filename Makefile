CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -Isrc
LDFLAGS = -lraylib -lopengl32 -lgdi32 -lwinmm
SRCS = src/main.c \
       src/stringManager.c \
       src/fileManager.c \
       src/logger.c \
       src/difficulte.c \
       src/coureurs.c \
       src/evenements.c \
       src/pitStop.c \
       src/course.c \
       src/sauvegarde.c \
       src/ui.c \
       src/gui.c
TARGET = PistonCup.exe

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

test: $(TARGET)
	./$(TARGET) --test

clean:
	del /Q $(TARGET) 2>nul
