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

studio: fetch
	mkdir -p "$(BUILD)"
	cd studio && blood build --release bloodstudio.main --opt 3 -o "$(BIN)"
	cd studio && blood build --release studio_audio.main --opt 3 -o "$(BUILD)/bloodstudio-audio"
	cd studio && blood build --release ux.main --opt 3 -o "$(BUILD)/bloodstudio-ux"
	bash studio/styles/build.sh
	cd studio && blood build --release vfx.main --opt 3 -o "$(BUILD)/bloodstudio-vfx"
	cd studio && blood build --release anim_cli.main --opt 2 -o "$(BUILD)/bloodstudio-anim"
	cd studio && blood build --release model_view.main --opt 2 -o "$(BUILD)/bloodstudio-model"
	bash tools/build-tools.sh
	cd sculta && blood build --release scultab.main --opt 3 -o "$(BUILD)/sculta-blood"
	cd studio && blood build --release forge.main --opt 3 -o "$(BUILD)/studio"
	cd studio/cloud/https && blood build --release https.main --opt 2 -o "$(BUILD)/bloodstudio-https"
	cd references && blood build --release references.main --opt 2 -o "$(BUILD)/references"

art: fetch
	mkdir -p "$(BUILD)"
	cd art && blood build --release art.main --opt 2 -o "$(ART)"

tools:
	bash tools/install-rojo-lune.sh "$(TOOLS)"

check: fetch
	cd studio && blood check && blood lint && blood test && blood test --engine native --release
	cd art && blood check && blood lint && blood test
	cd studio/cloud/https && blood check && blood lint && blood test
	cd tests/cloud/witness && blood check && blood lint
	cd references && blood check && blood lint && blood test
	cd kits/tests/mesures/passage && blood check && blood lint && blood test
	cd sculta && blood check && blood lint && blood test --engine native --release
	cd tools/mesure && blood check && blood lint && blood test && blood run --release -- --check-only

test: game-tools art check
	"$(BUILD)/studio" proof --all --strict
	bash tests/studio_roblox.sh
	cd kits/tests/ressenti/epreuve && blood check && blood lint && blood test --timeout 90
	cd tests/pieges/epreuve && blood test
	cd tests/pieges-deux/epreuve && blood test
	cd docs/epreuve && blood check && blood lint && blood test --timeout 300
	bash tests/studio_sons.sh
	bash tests/studio_stats.sh
	bash tests/studio_ux.sh
	bash tests/studio_robot.sh
	bash tests/studio_styles.sh
	bash tests/studio_find.sh
	bash tests/studio_attaques.sh
	bash tests/studio_anim.sh
	bash tests/studio_models.sh
	bash tests/studio_assets.sh
	bash tests/studio_render.sh
	bash tests/studio_film.sh
	bash tests/convert/run.sh
	bash studio/rbxlx/verify.sh
	bash tests/sim/run.sh
	bash tests/roblox/run.sh "$(BUILD)/studio"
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
	$(PYTHON) tools/run_pipeline.py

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
	@test -x "$(BUILD)/bloodstudio-luau" || $(MAKE) luau

smoke: game-tools tools
	"$(BUILD)/studio" proof recipe smoke kits context convert --strict
	bash tests/studio_roblox.sh
	bash tests/studio_assets.sh
	bash tests/studio_render.sh
	bash tests/convert/run.sh
	bash studio/rbxlx/verify.sh
	bash tests/sim/run.sh
	bash tests/roblox/run.sh "$(BUILD)/studio"

# Put each known fault back in a copy of the studio: every one must be seen.
.PHONY: proof-faults
proof-faults: game-tools
	"$(BUILD)/studio" proof faults

.PHONY: desktop dashboard sculta test-fusion photo
desktop: studio dashboard native sculta photo
	chmod +x BloodStudio.desktop BloodStudio-Tools.desktop BloodPhoto.desktop

photo: studio
	"$(BUILD)/bloodstudio-proof" build photo

sculta: studio
	"$(BUILD)/bloodstudio-proof" build sculta-blood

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
