.PHONY: all compile configure
 
CC := gcc
CFLAGS := -g -Wall -Wextra -Wpedantic -D_GNU_SOURCE -pthread
CPPFLAGS :=
LDFLAGS :=
LDLIBS := -lcrypto -lpthread
 
DIR_SRC := ./src/
DIR_BIN := ./bin/
OBJ_DIR := ./build/
 
OUTPUT_FILE := multithreaded-password-cracker
 
SRCS := $(wildcard \
	$(DIR_SRC)*.c \
	$(DIR_SRC)candidates_queue/*.c \
	$(DIR_SRC)logger/*.c \
	$(DIR_SRC)utils/*.c \
	$(DIR_SRC)producer/*.c \
	$(DIR_SRC)worker/*.c)
OBJS := $(patsubst $(DIR_SRC)%.c,$(OBJ_DIR)%.o,$(SRCS))
 
CPPFLAGS += \
	-I $(DIR_SRC) \
	-I $(DIR_SRC)candidates_queue/ \
	-I $(DIR_SRC)logger/ \
	-I $(DIR_SRC)utils/ \
	-I $(DIR_SRC)producer/ \
	-I $(DIR_SRC)worker/
 
$(eval NCORES := $(shell lscpu | grep "^CPU(s):" | awk '{split($$0,a," "); print a[2]}'))
 
all : configure compile
 
configure :
	@echo "[CONFIGURE] Detected ${NCORES} CPU. Compiling for ${NCORES} threads."
	@#
	@sed -i "s/^#define _NUM_THREADS.*/#define _NUM_THREADS ${NCORES}/g" "$(DIR_SRC)/main.c"
	@#
	@if [ ! -d $(DIR_BIN) ]; then mkdir -p $(DIR_BIN); fi
	@if [ ! -d $(OBJ_DIR) ]; then mkdir -p $(OBJ_DIR); fi
 
$(DIR_BIN)$(OUTPUT_FILE): $(OBJS) | $(DIR_BIN)
	$(CC) $(LDFLAGS) -o $@ $(OBJS) $(LDLIBS)
 
$(OBJ_DIR)%.o: $(DIR_SRC)%.c | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
 
$(DIR_BIN):
	@mkdir -p $(DIR_BIN)
 
$(OBJ_DIR):
	@mkdir -p $(OBJ_DIR)
 
compile : configure $(DIR_BIN)$(OUTPUT_FILE)
 
clean:
	@rm -rf "$(OBJ_DIR)" "$(DIR_BIN)$(OUTPUT_FILE)"
