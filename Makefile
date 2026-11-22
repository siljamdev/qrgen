# Directories
SRC_DIR = src
OBJ_DIR = bin
OUT_DIR = .

# Output
PROGRAM = $(OUT_DIR)/$(notdir $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))).exe

# Compilers
CC = gcc
CCFLAGS = -Iinclude -ffunction-sections -fdata-sections -DWINDOWS
ASM = nasm
ASMFLAGS = -f win64

# Choose linker
USE_LLD = false

# utility
RM = C:/msys64/usr/bin/rm.exe
MKDIR = C:/msys64/usr/bin/mkdir.exe

ifeq ($(USE_LLD),false)
	LINKER = gcc
	LINKERFLAGS = -Wl,--gc-sections -s
else
	LINKER = lld-link
	LINKERFLAGS = -subsystem:console -entry:main -libpath:C:\msys64\ucrt64\lib libucrt.a libkernel32.a
endif

# Find src files
C_SRC = $(wildcard $(SRC_DIR)/*.c)
ASM_SRC = $(wildcard $(SRC_DIR)/*.asm)

# Generate obj filenames
C_OBJ = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.obj,$(C_SRC))
ASM_OBJ = $(patsubst $(SRC_DIR)/%.asm,$(OBJ_DIR)/%.obj,$(ASM_SRC))

# All required objects
OBJ = $(C_OBJ) $(ASM_OBJ)

# Find stale objs when src file no longer exists
EXISTING_OBJ = $(wildcard $(OBJ_DIR)/*.obj)
STALE_OBJ = $(filter-out $(OBJ),$(EXISTING_OBJ))

.PHONY: clean-stale build run clean

build: clean-stale $(PROGRAM)

clean-stale:
	$(RM) -fv $(STALE_OBJ)

run: build
	$(PROGRAM)

clean:
	$(RM) -r $(OBJ_DIR) $(PROGRAM)

# Linking
$(PROGRAM): $(OBJ) 
	$(MKDIR) -p $(OUT_DIR)
	$(LINKER) $(LINKERFLAGS) $^ -o $@

# Compile C
$(OBJ_DIR)/%.obj: $(SRC_DIR)/%.c
	$(MKDIR) -p $(OBJ_DIR)
	$(CC) $(CCFLAGS) -c $< -o $@

# Compile ASM
$(OBJ_DIR)/%.obj: $(SRC_DIR)/%.asm
	$(MKDIR) -p $(OBJ_DIR)
	$(ASM) $(ASMFLAGS) $< -o $@
