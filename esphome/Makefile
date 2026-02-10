
DEVICE=--device esp-daikin-ctrl-8160cc.local

.PHONY: all compile run logs

all: compile

compile:
	venv/bin/esphome compile esp-daikin-ctrl.yaml

run:
	venv/bin/esphome run $(DEVICE) esp-daikin-ctrl.yaml

logs:
	venv/bin/esphome logs $(DEVICE) esp-daikin-ctrl.yaml
