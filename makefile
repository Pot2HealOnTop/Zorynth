NAME    := zorynth
SRC_DIR := src
OBJ_DIR := obj
BIN_DIR := bin

CXX      ?= g++
CXXSTD   := -std=c++20
WARNINGS := -Wfatal-errors -Wextra -Wpedantic -Wshadow -Wconversion
CPPFLAGS := -I$(SRC_DIR)
DEPFLAGS := -MMD -MP

SFML_MODULES := graphics window system
LDLIBS       := $(addprefix -lsfml-,$(SFML_MODULES))
LDFLAGS      :=

MODE ?= release

ifeq ($(MODE),debug)
    CXXFLAGS := $(CXXSTD) $(WARNINGS) -g -O0 -fsanitize=address,undefined
    LDFLAGS  += -fsanitize=address,undefined
    TARGET   := $(BIN_DIR)/$(NAME)-debug
else
    CXXFLAGS := $(CXXSTD) $(WARNINGS) -O2 -DNDEBUG
    TARGET   := $(BIN_DIR)/$(NAME)
endif

BUILD_DIR := $(OBJ_DIR)/$(MODE)

# Tous les .cpp de src/ et de ses sous-dossiers sont compilés automatiquement
SRCS := $(shell find $(SRC_DIR) -type f -name '*.cpp')
OBJS := $(SRCS:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)
DEPS := $(OBJS:.o=.d)

.PHONY: all debug run run-debug clean re info

all: $(TARGET)

debug:
	@$(MAKE) --no-print-directory MODE=debug

run: all
	./$(TARGET)

run-debug:
	@$(MAKE) --no-print-directory MODE=debug run

$(TARGET): $(OBJS)
	@mkdir -p $(@D)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

re: clean
	@$(MAKE) --no-print-directory

info:
	@echo "Mode    : $(MODE)"
	@echo "Cible   : $(TARGET)"
	@echo "Sources : $(SRCS)"
	@echo "Objets  : $(OBJS)"

-include $(DEPS)
