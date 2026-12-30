SHELL := /bin/bash
PYTHON ?= python3
BUILD := $(CURDIR)/build
BIN := $(BUILD)/bloodstudio

.PHONY: all studio check test bench example
all: studio

studio:
	mkdir -p "$(BUILD)"
	cd studio && blood build --release bloodstudio.main --opt 3 -o "$(BIN)"

check:
	cd studio && blood check && blood lint && blood test && blood test --engine native --release
	$(PYTHON) tools/bench.py --check-only

test: studio check
	$(PYTHON) -m unittest discover -s tests -v
	$(PYTHON) studio/xml_stats/verify.py "$(BIN)"
	$(PYTHON) studio/inspect/check_cli.py "$(BIN)" $(if $(FIXTURES),"$(FIXTURES)")
ifdef FIXTURES
	$(PYTHON) studio/inspect/check_classes.py "$(FIXTURES)" "$(BIN)" --classes
endif
	$(PYTHON) studio/scene/verify.py "$(BIN)" $(if $(RUSTUDIO),--rustudio "$(RUSTUDIO)")

bench:
	$(PYTHON) tools/bench.py --rust-release --output "$(BUILD)/release.json" $(BENCH_ARGS)
	$(PYTHON) tools/bench.py --output "$(BUILD)/checked.json" $(BENCH_ARGS)

example: studio
	"$(BIN)" --export studio/scene/examples/skybridge.scene > "$(BUILD)/skybridge.rbxlx"
	"$(BIN)" --stats "$(BUILD)/skybridge.rbxlx"
	"$(BIN)" --preview studio/scene/examples/skybridge.scene > "$(BUILD)/skybridge.svg"

.PHONY: desktop dashboard
desktop: studio dashboard
	chmod +x BloodStudio.desktop

dashboard:
	$(PYTHON) tools/dashboard.py --output build/Comparatif.html
