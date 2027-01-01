SHELL := /bin/bash
PYTHON ?= python3
BUILD := $(CURDIR)/build
BIN := $(BUILD)/bloodstudio
ART := $(BUILD)/bloodstudio-art
LUAU_SRC ?= $(HOME)/.blood-studio/luau0-src
TOOLS := $(BUILD)/tools
# studio/workspace.blood pins 0.0.29, but tools/ and modules/ sit outside that
# workspace. Export the pin so a newer default compiler cannot fail `make test`.
BLOOD_TOOLCHAIN ?= 0.0.29
export BLOOD_TOOLCHAIN
export PATH := $(TOOLS):$(PATH)

.PHONY: all fetch studio check test bench example tools art pipeline
all: studio

# Official packages used by the audio and art tools. Run once while online.
# Later builds also work with BLOOD_OFFLINE=1.
fetch:
	cd studio && blood pkg fetch
	cd art && blood pkg fetch
	cd studio/cloud/https && blood pkg fetch
	cd tests/cloud/witness && blood pkg fetch

# One line a step, « 3 sur 45 », with the time: tools/leger/etapes.blood counts them.
ETAPE = @"$(BUILD)/leger/leger" etape "$(BUILD)"
# The steps of `studio` beside those of build-tools.sh, then those that game-tools adds.
ETAPES := 4
game-tools: ETAPES := 9

# `studio` first, with what plays a game: it can be tried while the rest is made.
studio: fetch
	@mkdir -p "$(BUILD)/leger"
	@cd tools/leger && blood build --release leger.main --opt 2 -o "$(BUILD)/leger/leger" >/dev/null
	@"$(BUILD)/leger/leger" etapes "$(BUILD)" $$(($$(bash tools/build-tools.sh --combien) + $(ETAPES)))
	$(ETAPE) "studio, la commande"
	@cd studio && blood build --release forge.main --opt 3 -o "$(BUILD)/studio" >/dev/null
	$(ETAPE) "sculta-blood, les modèles"
	@cd sculta && blood build --release scultab.main --opt 3 -o "$(BUILD)/sculta-blood" >/dev/null
	@bash tools/build-tools.sh
	$(ETAPE) "bloodstudio-https"
	@cd studio/cloud/https && blood build --release https.main --opt 2 -o "$(BUILD)/bloodstudio-https" >/dev/null
	$(ETAPE) "references"
	@cd references && blood build --release references.main --opt 2 -o "$(BUILD)/references" >/dev/null

art: fetch
	mkdir -p "$(BUILD)"
	@if [ -x "$(BUILD)/leger/leger" ]; then "$(BUILD)/leger/leger" etape "$(BUILD)" "bloodstudio-art"; fi
	@cd art && blood build --release art.main --opt 2 -o "$(ART)" >/dev/null

tools:
	bash tools/install-rojo-lune.sh "$(TOOLS)"

# Parts that share nothing, side by side: two `blood test` in one workspace wait for
# each other, so studio/ is one part. A real program is slower beside others: 90 s.
CHECK_PARTS := studio art studio/cloud/https tests/cloud/witness references agents kits/tests/mesures/passage sculta tools/mesure tools/outils tools/leger
CHECK_ALONE := $(addprefix check-in/,$(CHECK_PARTS))
.PHONY: $(CHECK_ALONE)
check: fetch
	$(MAKE) --no-print-directory --output-sync=target -j3 $(CHECK_ALONE)

$(CHECK_ALONE): check-in/%:
	cd $* && blood check && blood lint
	cd $* && $(CHECK_RUN)
check-in/%: CHECK_RUN = blood test --timeout 90
check-in/studio: CHECK_RUN = blood test --timeout 90 && blood test --engine native --release --timeout 90
check-in/tests/cloud/witness: CHECK_RUN = true
check-in/sculta: CHECK_RUN = blood test --engine native --release
check-in/tools/mesure: CHECK_RUN = blood test && blood run --release -- --check-only

# Each one has its own folder, or makes one for itself.
TEST_SHELLS := film styles ux robot sons attaques anim render
TEST_ALONE := $(addprefix check-in/,docs/epreuve kits/tests/ressenti/epreuve tests/pieges/epreuve tests/pieges-deux/epreuve) $(addprefix shell-in/,$(TEST_SHELLS))
.PHONY: $(TEST_ALONE)
$(filter check-in/%,$(TEST_ALONE)): check-in/%:
	cd $* && blood check && blood lint
	cd $* && $(CHECK_RUN)
check-in/docs/epreuve: CHECK_RUN = blood test --timeout 300
$(filter shell-in/%,$(TEST_ALONE)): shell-in/%:
	bash tests/studio_$*.sh

test: game-tools art check
	"$(BUILD)/studio" proof --all --strict
	$(MAKE) --no-print-directory --output-sync=target -j3 $(TEST_ALONE)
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

pipeline: tools studio art
	bash tools/build-tools.sh outils
	"$(BUILD)/bloodstudio-outils" jumplab

bench:
	cd tools/mesure && blood run --release -- --rust-release --output "$(BUILD)/release.json" $(BENCH_ARGS)
	cd tools/mesure && blood run --release -- --output "$(BUILD)/checked.json" $(BENCH_ARGS)

example: studio
	"$(BIN)" --export studio/scene/examples/skybridge.scene > "$(BUILD)/skybridge.rbxlx"
	"$(BIN)" --stats "$(BUILD)/skybridge.rbxlx"
	"$(BIN)" --preview studio/scene/examples/skybridge.scene > "$(BUILD)/skybridge.svg"

# Full path of one game: check, build twice, native tests, then reopen the place.
.PHONY: smoke smoke-editor
smoke-editor: game-tools native
	bash tests/studio_editor.sh
	bash tests/studio_roblox_editor.sh
	bash tests/studio_play.sh
	bash tests/studio_play_gui.sh
	bash tests/studio_boards.sh
	bash tests/studio_view.sh
	bash tests/studio_effects.sh

# Everything studio make needs. LUAU_SRC is set up by tools/cloud-setup.sh.
.PHONY: game-tools
game-tools: studio sculta photo art
	$(ETAPE) "bloodstudio-copies"
	@cd agents && blood build --release copies.main --opt 2 -o "$(BUILD)/bloodstudio-copies" >/dev/null
	$(ETAPE) "bloodstudio-luau, le témoin de Roblox"
	@test -x "$(BUILD)/bloodstudio-luau" || $(MAKE) luau

smoke: game-tools tools
	"$(BUILD)/studio" proof recipe smoke kits context convert roblox assets bench graft sim places --strict
	bash tests/studio_render.sh

# Put each known fault back in a copy of the studio: every one must be seen.
.PHONY: proof-faults
proof-faults: game-tools
	"$(BUILD)/studio" proof faults

.PHONY: desktop dashboard sculta test-fusion photo
desktop: studio dashboard native sculta photo
	chmod +x BloodStudio.desktop BloodStudio-Tools.desktop BloodPhoto.desktop

photo: studio
	$(ETAPE) "bloodstudio-photo"
	@"$(BUILD)/bloodstudio-proof" build photo

sculta: studio
	$(ETAPE) "sculta-blood, comme proof le construit"
	@"$(BUILD)/bloodstudio-proof" build sculta-blood

test-fusion: desktop luau
	$(CC) -std=c17 -O2 tests/wayland_test.c -o "$(BUILD)/test-display"
	GSK_RENDERER=cairo GTK_A11Y=none GSETTINGS_BACKEND=memory G_DEBUG=fatal-criticals \
	    "$(BUILD)/test-display" "$(BUILD)/BloodStudio" --fusion-test "$(BUILD)"

dashboard:
	bash tools/build-tools.sh outils
	"$(BUILD)/bloodstudio-outils" comparatif

.PHONY: native luau test-desktop
native:
	$(PYTHON) tools/build_native.py

luau:
	bash tools/build-tools.sh outils
	"$(BUILD)/bloodstudio-outils" luau "$(LUAU_SRC)"

test-desktop: desktop luau
	$(PYTHON) tools/check_desktop.py $(if $(RUSTUDIO),--rustudio "$(RUSTUDIO)") $(if $(DISPLAY_WRAPPER),--display-wrapper "$(DISPLAY_WRAPPER)")

.PHONY: test-binary-preview
test-binary-preview: native
	mkdir -p "$(BUILD)"
	$(CC) -std=c17 -O2 tests/wayland_test.c -o "$(BUILD)/test-display"
	BLOODSTUDIO_PREVIEW_TEST=1 BLOODSTUDIO_TEST_DISPLAY="$(BUILD)/test-display" $(PYTHON) -B -m unittest discover -s tests -p 'test_binary_*.py' -v
