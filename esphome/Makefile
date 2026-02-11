
DEVICE=--device esp-daikin-ctrl-8160cc.local

.PHONY: all compile run logs test

all: compile

compile:
	venv/bin/esphome compile esp-daikin-ctrl.yaml

run:
	venv/bin/esphome run $(DEVICE) esp-daikin-ctrl.yaml

logs:
	venv/bin/esphome logs $(DEVICE) esp-daikin-ctrl.yaml

# --- Unit tests (native, GoogleTest) ---
TEST_SRCS := $(wildcard tests/test_*.cpp)
TEST_SRCS := $(filter-out tests/test_smoke.cpp, $(TEST_SRCS))
TEST_BINS := $(TEST_SRCS:.cpp=)
CXX      := g++
CXXFLAGS := -std=c++17 -I tests/mocks -I components/daikin_ducted -I tests
LDFLAGS  := -lgtest -lgtest_main -pthread

tests/%: tests/%.cpp tests/homebus_rmt_mock.cpp
	$(CXX) $(CXXFLAGS) $< tests/homebus_rmt_mock.cpp $(LDFLAGS) -o $@

test: $(TEST_BINS)
	@failures=0; \
	for t in $(TEST_BINS); do \
	  echo "=== $$t ==="; \
	  ./$$t || failures=$$((failures + 1)); \
	done; \
	if [ $$failures -ne 0 ]; then \
	  echo "$$failures test suite(s) FAILED"; exit 1; \
	else \
	  echo "All test suites PASSED"; \
	fi
