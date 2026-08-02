CC = gcc

CFLAGS = -Wall -Wextra -O2 -std=c11

TARGET = logfollow

OBJ = \
	main.o \
	follower.o \
	linebuf.o \
	checkpoint.o


$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)


main.o: main.c follower.h
	$(CC) $(CFLAGS) -c main.c


follower.o: follower.c follower.h linebuf.h checkpoint.h
	$(CC) $(CFLAGS) -c follower.c


linebuf.o: linebuf.c linebuf.h
	$(CC) $(CFLAGS) -c linebuf.c


checkpoint.o: checkpoint.c checkpoint.h
	$(CC) $(CFLAGS) -c checkpoint.c


clean:
	rm -f $(OBJ) $(TARGET)


install:
	install -m 755 $(TARGET) /usr/local/bin/$(TARGET)


.PHONY: clean install