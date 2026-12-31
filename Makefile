SHELL := /bin/bash
PYTHON ?= python3
BUILD := $(CURDIR)/build
BIN := $(BUILD)/bloodstudio

.PHONY: all studio check test bench example
all: studio

studio:
	mkdir -p "$(BUILD)"
	cd studio && blood build --release bloodstudio.main --opt 3 -o "$(BIN)"
	cd studio && blood build --release studio_audio.main --opt 3 -o "$(BUILD)/bloodstudio-audio"

check:
	cd studio && blood check && blood lint && blood test && blood test --engine native --release
	$(PYTHON) tools/bench.py --check-only

test: studio check sculta
	$(PYTHON) -m unittest discover -s tests -v
	$(PYTHON) studio/xml_stats/verify.py "$(BIN)"
	$(PYTHON) studio/inspect/check_cli.py "$(BIN)" $(if $(FIXTURES),"$(FIXTURES)")
	$(PYTHON) studio/inspect/check_typed.py --blood $(if $(RUSTUDIO),--rustudio "$(RUSTUDIO)")
ifdef FIXTURES
	$(PYTHON) studio/inspect/check_classes.py "$(FIXTURES)" "$(BIN)" --classes
	$(PYTHON) studio/inspect/check_hierarchy.py "$(FIXTURES)" $(if $(RUSTUDIO),--rustudio "$(RUSTUDIO)")
endif
	$(PYTHON) studio/scene/verify.py "$(BIN)" $(if $(RUSTUDIO),--rustudio "$(RUSTUDIO)")

ifdef RUSTUDIO
	$(PYTHON) studio/import_scene/verify_color.py "$(BIN)" --rustudio "$(RUSTUDIO)"
endif

bench:
	$(PYTHON) tools/bench.py --rust-release --output "$(BUILD)/release.json" $(BENCH_ARGS)
	$(PYTHON) tools/bench.py --output "$(BUILD)/checked.json" $(BENCH_ARGS)

example: studio
	"$(BIN)" --export studio/scene/examples/skybridge.scene > "$(BUILD)/skybridge.rbxlx"
	"$(BIN)" --stats "$(BUILD)/skybridge.rbxlx"
	"$(BIN)" --preview studio/scene/examples/skybridge.scene > "$(BUILD)/skybridge.svg"

.PHONY: desktop dashboard sculta test-fusion photo
desktop: studio dashboard native sculta photo
	chmod +x BloodStudio.desktop BloodStudio-Tools.desktop BloodPhoto.desktop

photo:
	$(PYTHON) tools/build_photo.py

sculta:
	$(PYTHON) tools/build_sculta.py

test-fusion: desktop luau
	$(CC) -std=c17 -O2 tests/wayland_test.c -o "$(BUILD)/test-display"
	GSK_RENDERER=cairo GTK_A11Y=none GSETTINGS_BACKEND=memory G_DEBUG=fatal-criticals \
	    "$(BUILD)/test-display" "$(BUILD)/BloodStudio" --fusion-test "$(BUILD)"

dashboard:
	$(PYTHON) tools/dashboard.py --output build/Comparatif.html

.PHONY: native luau test-desktop
native:
	$(PYTHON) tools/build_native.py

luau:
	$(PYTHON) tools/build_luau.py "$(LUAU_SRC)"

test-desktop: desktop luau
	$(PYTHON) tools/check_desktop.py $(if $(RUSTUDIO),--rustudio "$(RUSTUDIO)") $(if $(DISPLAY_WRAPPER),--display-wrapper "$(DISPLAY_WRAPPER)")

.PHONY: test-binary-preview
test-binary-preview: native
	mkdir -p "$(BUILD)"
	$(CC) -std=c17 -O2 tests/wayland_test.c -o "$(BUILD)/test-display"
	BLOODSTUDIO_PREVIEW_TEST=1 BLOODSTUDIO_TEST_DISPLAY="$(BUILD)/test-display" $(PYTHON) -B -m unittest discover -s tests -p 'test_binary_*.py' -v
