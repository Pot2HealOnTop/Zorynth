NAME    := zorynth
SRC_DIR := src
OBJ_DIR := obj
BIN_DIR := bin

CXX      ?= g++
CXXSTD   := -std=c++20
WARNINGS := -Wfatal-errors -Wextra -Wpedantic -Wshadow -Wconversion
CPPFLAGS := -I$(SRC_DIR)
DEPFLAGS := -MMD -MP

SFML_MODULES := graphics window system audio
YAML_CFLAGS  := $(shell pkg-config --cflags yaml-0.1 2>/dev/null)
YAML_LIBS    := $(shell pkg-config --libs yaml-0.1 2>/dev/null || echo -lyaml)
CPPFLAGS     += $(YAML_CFLAGS)
LDLIBS       := $(addprefix -lsfml-,$(SFML_MODULES)) $(YAML_LIBS)
LDFLAGS      :=

MODE ?= release

ifeq ($(MODE),debug)
    CXXFLAGS := $(CXXSTD) $(WARNINGS) -g -O0 -fsanitize=address,undefined \
                -DZORYNTH_DEBUG
    LDFLAGS  += -fsanitize=address,undefined
    TARGET   := $(BIN_DIR)/$(NAME)-debug
else ifeq ($(MODE),editor)
    CXXFLAGS := $(CXXSTD) $(WARNINGS) -g -O0 -fsanitize=address,undefined \
                -DZORYNTH_DEBUG -DZORYNTH_EDITOR
    LDFLAGS  += -fsanitize=address,undefined
    TARGET   := $(BIN_DIR)/$(NAME)-editor
else
    CXXFLAGS := $(CXXSTD) $(WARNINGS) -O2 -DNDEBUG
    TARGET   := $(BIN_DIR)/$(NAME)
endif

BUILD_DIR := $(OBJ_DIR)/$(MODE)

ASSET_DIR    := assets
CATALOG      := $(SRC_DIR)/generated/AssetCatalog.h
CATALOG_SRC  := tools/AssetCatalogGenerator.cpp
CATALOG_TOOL := $(OBJ_DIR)/tools/AssetCatalogGenerator

ASSET_FILES := $(shell find $(ASSET_DIR) -type f)
VALIDATED   := $(BUILD_DIR)/assets.validated

# Tous les .cpp de src/ et de ses sous-dossiers sont compilés automatiquement,
# sauf src/debug/ en release et src/editor/ hors de l'éditeur
SRCS := $(shell find $(SRC_DIR) -type f -name '*.cpp')
ifeq ($(MODE),release)
    SRCS := $(filter-out $(SRC_DIR)/debug/%,$(SRCS))
endif
ifneq ($(MODE),editor)
    SRCS := $(filter-out $(SRC_DIR)/editor/%,$(SRCS))
endif
OBJS := $(SRCS:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)
DEPS := $(OBJS:.o=.d)

.PHONY: all debug editor run run-debug run-editor catalog clean re info \
        check-libyaml FORCE

all: $(TARGET) $(VALIDATED)

debug:
	@$(MAKE) --no-print-directory MODE=debug

editor:
	@$(MAKE) --no-print-directory MODE=editor

run: all
	./$(TARGET)

run-debug:
	@$(MAKE) --no-print-directory MODE=debug run

run-editor:
	@$(MAKE) --no-print-directory MODE=editor run

$(TARGET): $(OBJS) | check-libyaml
	@mkdir -p $(@D)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(CATALOG) check-libyaml
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(VALIDATED): $(TARGET) $(ASSET_FILES)
	@./$(TARGET) --validate
	@touch $@

check-libyaml:
	@sh ./tools/CheckLibyaml.sh

$(CATALOG_TOOL): $(CATALOG_SRC) $(SRC_DIR)/assets/AssetKey.h
	@mkdir -p $(@D)
	$(CXX) $(CXXSTD) $(CPPFLAGS) $(WARNINGS) -O2 $< -o $@

$(CATALOG): $(CATALOG_TOOL) FORCE
	@./$(CATALOG_TOOL) $@ $(ASSET_DIR)

catalog: $(CATALOG)

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR) $(SRC_DIR)/generated

re: clean
	@$(MAKE) --no-print-directory

info:
	@echo "Mode    : $(MODE)"
	@echo "Cible   : $(TARGET)"
	@echo "Sources : $(SRCS)"
	@echo "Objets  : $(OBJS)"

-include $(DEPS)
