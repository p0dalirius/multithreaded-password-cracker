.PHONY: all compile clean

CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic
CPPFLAGS ?=
LDFLAGS ?=
LDLIBS ?=

DIR_SRC := src
DIR_BIN := bin
DIR_BUILD := build
OUTPUT := $(DIR_BIN)/multithreaded-password-cracker

SRCS := $(wildcard \
	$(DIR_SRC)/*.c \
	$(DIR_SRC)/candidates_queue/*.c \
	$(DIR_SRC)/logger/*.c \
	$(DIR_SRC)/producer/*.c \
	$(DIR_SRC)/utils/*.c \
	$(DIR_SRC)/worker/*.c)
OBJS := $(patsubst $(DIR_SRC)/%.c,$(DIR_BUILD)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

PROJECT_CPPFLAGS := -D_POSIX_C_SOURCE=200809L \
	-I$(DIR_SRC) \
	-I$(DIR_SRC)/candidates_queue \
	-I$(DIR_SRC)/logger \
	-I$(DIR_SRC)/producer \
	-I$(DIR_SRC)/utils \
	-I$(DIR_SRC)/worker
PROJECT_CFLAGS := -MMD -MP -pthread
PROJECT_LDFLAGS := -pthread
PROJECT_LDLIBS := -lcrypto

all: $(OUTPUT)

compile: all

$(OUTPUT): $(OBJS) | $(DIR_BIN)
	$(CC) $(LDFLAGS) $(PROJECT_LDFLAGS) -o $@ $(OBJS) $(LDLIBS) $(PROJECT_LDLIBS)

$(DIR_BUILD)/%.o: $(DIR_SRC)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CFLAGS) $(PROJECT_CFLAGS) -c $< -o $@

$(DIR_BIN):
	@mkdir -p $@

clean:
	$(RM) -r $(DIR_BUILD) $(OUTPUT)

-include $(DEPS)
