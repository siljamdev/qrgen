# Tools
AS = nasm
ASFLAGS = -f win64
CC = gcc
CPPFLAGS = -Iinclude -DWINDOWS
CFLAGS = -Wall -Wextra
LDFLAGS =
LDLIBS =

# Utility functions
rmdir = cmd /c if exist "$(subst /,\,$(1))" rmdir /s /q "$(subst /,\,$(1))"
mkdir = cmd /c if not exist "$(subst /,\,$(1))" mkdir "$(subst /,\,$(1))"
run = cmd /c "$(subst /,\,$(1)) $(2) & echo Exit code: %ERRORLEVEL% & exit /b 0"

# Directories
SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = bin
RELEASE_DIR = releases

# Output
PROGRAM = $(BIN_DIR)/qrgenAs
PROGRAM_RELEASE = $(RELEASE_DIR)/$(VERSION)/argenAs

# Recursive wildcard from https://stackoverflow.com/questions/2483182/recursive-wildcards-in-gnu-make/18258352#18258352
rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))
# rwildcard = $(foreach d,$(wildcard $(1)/*),$(call rwildcard,$d,$(2))) $(wildcard $(1)/$(2)) # Alternative definition

# Find src files
C_SOURCES = $(call rwildcard,$(SRC_DIR),*.c)
ASM_SOURCES = $(call rwildcard,$(SRC_DIR),*.asm)

# Build
BUILD = $(if $(filter publish,$(MAKECMDGOALS)),release,$(if $(filter debug,$(MAKECMDGOALS)),debug,default))
BUILD_DIR = $(OBJ_DIR)/$(BUILD)
C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(C_SOURCES))
ASM_OBJECTS = $(patsubst $(SRC_DIR)/%.asm,$(BUILD_DIR)/%.o,$(ASM_SOURCES))
OBJECTS = $(C_OBJECTS) $(ASM_OBJECTS)
DEPS = $(C_OBJECTS:.o=.d)

.DEFAULT_GOAL := build

VERSION ?= 0.0.0

-include $(DEPS)

.PHONY: build run debug publish cleanup

# Default target
build: $(PROGRAM)

debug: CPPFLAGS += -DDEBUG
debug: CFLAGS += -O0 -g
debug: ASFLAGS += -g
debug: $(PROGRAM)
	$(call run,$(PROGRAM),$(ARGS))

run: build
	$(call run,$(PROGRAM),$(ARGS))

publish: CPPFLAGS += -DNDEBUG -DRELEASE -DVERSION=\"$(VERSION)\"
publish: CFLAGS += -O3 -ffunction-sections -fdata-sections
publish: LDFLAGS += -Wl,--gc-sections -s
publish: $(PROGRAM_RELEASE)

cleanup:
	$(call rmdir,$(OBJ_DIR))
	$(call rmdir,$(BIN_DIR))

# Link
$(PROGRAM): $(OBJECTS) 
	$(call mkdir,$(BIN_DIR))
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Link on publish
$(PROGRAM_RELEASE): $(OBJECTS)
	$(call mkdir,$(RELEASE_DIR)/$(VERSION))
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Build C
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	$(call mkdir,$(dir $@))
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

# Build ASM
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.asm
	$(call mkdir,$(dir $@))
	$(AS) $(ASFLAGS) $< -o $@


