CC=cc
CCFLAGS=-Wall -O2
LDFLAGS=-lm
TARGET=gen_wav
SOURCES=wav.c
OBJECTS=$(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CCFLAGS) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	$(CC) $(CCFLAGS) -c $< -o $@

.PHONY: clean
clean:
	rm -f $(TARGET) $(OBJECTS)

.PHONY: run
run: $(TARGET)
	./$(TARGET)

