CC      = gcc
CFLAGS  = -Wall -Wextra -Wno-unused-parameter -g
LDFLAGS =

SRCS    = main.c header.c sections.c symbols.c segments.c
OBJS    = $(SRCS:.c=.o)
TARGET  = vparser

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

# Header dependencies
main.o:     main.c     vparser.h header.h sections.h symbols.h segments.h
header.o:   header.c   header.h  vparser.h
sections.o: sections.c sections.h vparser.h
symbols.o:  symbols.c  symbols.h  vparser.h
segments.o: segments.c segments.h vparser.h

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
