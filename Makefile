CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -fPIC -O2

TARGET = clinic
LIBRARY = libclinic.so
LIB_OBJECT = clinic.o

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
RPATH = -Wl,-rpath,@executable_path
else
RPATH = -Wl,-rpath,'$$ORIGIN'
endif

.PHONY: all clean

all: $(LIBRARY) $(TARGET)

$(LIB_OBJECT): clinic.c clinic.h
	$(CC) $(CFLAGS) -c clinic.c -o $(LIB_OBJECT)

$(LIBRARY): $(LIB_OBJECT)
	$(CC) -shared -o $(LIBRARY) $(LIB_OBJECT)

$(TARGET): main.c clinic.h $(LIBRARY)
	$(CC) -Wall -Wextra -std=c11 -O2 main.c -L. -lclinic $(RPATH) -o $(TARGET)

clean:
	rm -f $(TARGET) $(LIBRARY) $(LIB_OBJECT)
