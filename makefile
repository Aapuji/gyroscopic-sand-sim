# Path macros
BIN_PATH := bin
OBJ_PATH := obj
SRC_PATH := src
DBG_PATH := debug
INC_PATH := include
OUT_PATH := out

# Tool macros
CC := gcc
CFLAGS := -I $(INC_PATH)
DBGFLAGS := -g
COBJFLAGS := $(CFLAGS) -c

# Compile macros
TARGET_NAME := sand_sim.exe
TARGET := $(BIN_PATH)/$(TARGET_NAME)
TARGET_DEBUG := $(DBG_PATH)/$(TARGET_NAME)

# Source files & object files
SRC := $(foreach x,$(SRC_PATH),$(wildcard $(addprefix $(x)/*,.c*)))
OBJ := $(addprefix $(OBJ_PATH)/,$(addsuffix .o,$(notdir $(basename $(SRC)))))
OBJ_DEBUG := $(addprefix $(DBG_PATH)/,$(addsuffix .o,$(notdir $(basename $(SRC)))))

# Clean files list
DISTCLEAN_LIST := $(OBJ) $(OBJ_DEBUG)
CLEAN_LIST := $(TARGET) $(TARGET_DEBUG) $(DISTCLEAN_LIST)

# Default rule
.PHONY: default
default: makedir all

# Executable
$(TARGET): $(OBJ)
	$(CC) -o $@ $(OBJ) $(CFLAGS)

# Object files
$(OBJ_PATH)/%.o: $(SRC_PATH)/%.c
	$(CC) $(COBJFLAGS) -o $@ $<

$(DBG_PATH)/%.o: $(SRC_PATH)/%.c
	$(CC) $(COBJFLAGS) $(DBGFLAGS) -o $@ $<

# Debug executable
$(TARGET_DEBUG): $(OBJ_DEBUG)
	$(CC) $(CFLAGS) $(DBGFLAGS) $(OBJ_DEBUG) -o $@

.PHONY: makedir
makedir:
	@if not exist "$(BIN_PATH)" mkdir "$(BIN_PATH)"
	@if not exist "$(OBJ_PATH)" mkdir "$(OBJ_PATH)"
	@if not exist "$(DBG_PATH)" mkdir "$(DBG_PATH)"
	@if not exist "$(OUT_PATH)" mkdir "$(OUT_PATH)"

$(TARGET): | makedir
$(TARGET_DEBUG): | makedir

# Build
.PHONY: all
all: makedir $(TARGET)

# Debug build
.PHONY: debug
debug: makedir $(TARGET_DEBUG)

.PHONY: clean
clean:
	@if exist "$(BIN_PATH)" rmdir /S /Q "$(BIN_PATH)"
	@if exist "$(OBJ_PATH)" rmdir /S /Q "$(OBJ_PATH)"
	@if exist "$(DBG_PATH)" rmdir /S /Q "$(DBG_PATH)"
