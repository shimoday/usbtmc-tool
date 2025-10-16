CC = gcc
TARGET = usbtmc-tool
OBJ = $(TARGET).o

CFLAGS =
LDFLAGS = 

all: $(OBJ)
	$(CC) $(LDFLAGS) -o $(TARGET) $^

.c.o:
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o $(TARGET)
