CC ?= cc
CFLAGS ?= -O3
WARN = -std=c17 -Wall -Wextra -Wpedantic -fopenmp-simd
JSON_LIBS ?= -ljson-c
LD = $(LDFLAGS) $(JSON_LIBS) -lcrypto -lm
.PHONY: all test demo clean native sanitize
all: forge-lf libforgelf.a lfetch lf-audit

src/%.o: src/%.c src/lf.h src/internal.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -c -o $@ $<
libforgelf.a: src/map.o src/scan.o
	$(AR) rcs $@ $^
forge-lf: src/main.o src/pack.o src/probe.o libforgelf.a
	$(CC) $(CFLAGS) -o $@ $^ $(LD)
lfetch: src/fetch.o
	$(CC) $(CFLAGS) -o $@ $^ -lcurl $(LD)
tests/fetch_validate: tests/fetch_validate.c src/fetch.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -o $@ $< -lcurl $(LD)
example: examples/scan.c libforgelf.a
	$(CC) -Isrc $(CPPFLAGS) $(CFLAGS) $(WARN) -o $@ $^ $(LDFLAGS) -lcrypto
tests/rank: tests/rank.c src/probe.c src/lf.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -o $@ $< $(LDFLAGS) -lm
control: examples/control.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -o $@ $< $(LDFLAGS)
test: all tests/fetch_validate example tests/rank control scale lf-audit
	sh tests/fetch.sh
	./tests/fetch_validate
	sh tests/core.sh
	sh tests/precision.sh
	sh tests/workflow.sh
	sh tests/probe.sh
	sh tests/control.sh
	./tests/rank
	sh kb/test.sh
demo: all
	sh examples/run.sh
native:
	$(MAKE) clean
	$(MAKE) CFLAGS='-O3 -march=native' test fuzz
sanitize:
	$(MAKE) clean
	ASAN_OPTIONS=detect_leaks=0:exitcode=86 UBSAN_OPTIONS=halt_on_error=1:exitcode=87 $(MAKE) CFLAGS='-O1 -g -fno-omit-frame-pointer -fno-pie -no-pie -fsanitize=address,undefined' test fuzz
clean:
	rm -f tests/rank src/*.o tests/fetch_validate forge-lf lfetch libforgelf.a example control tests/scale lf-audit tests/fuzz_io tests/fuzz_fetch tests/fuzz_probe tests/fuzz_decimal

tests/scale: tests/scale.c libforgelf.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -o $@ $^ $(LDFLAGS) -Wl,--wrap=mmap,--wrap=munmap -lcrypto

.PHONY: scale
scale: tests/scale forge-lf
	@set -eu; dir=$$(mktemp -d); trap 'rm -rf "$$dir"' EXIT; \
	root=$$(pwd); cd "$$dir"; "$$root/tests/scale"; \
	"$$root/forge-lf" pack control.lfm page-*.json; \
	"$$root/tests/scale" control.lfm; \
	"$$root/forge-lf" count control.lfm 3 8 2000

lf-audit: src/audit.o libforgelf.a
	$(CC) $(CFLAGS) -o $@ $^ -lgmp $(LD)

.PHONY: fuzz
tests/fuzz_io: tests/fuzz_io.c src/pack.o libforgelf.a
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -o $@ $^ $(LD)
tests/fuzz_fetch: tests/fuzz_fetch.c src/fetch.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -o $@ $< -lcurl $(LD)
tests/fuzz_probe: tests/fuzz_probe.c src/probe.o
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -DPROBE_QUAD -o $@ $^ -lquadmath $(LD)
fuzz: all tests/fuzz_io tests/fuzz_fetch tests/fuzz_probe decimals
	./tests/fuzz_fetch 100000
	./tests/fuzz_probe
	@set -eu; d=$$(mktemp -d); trap 'rm -rf "$$d"' EXIT; \
	./forge-lf pack "$$d/base.lfm" sample/zeta.json sample/dirichlet5.json; \
	root=$$(pwd); cd "$$d"; "$$root/tests/fuzz_io"
	sh tests/fuzz_kb.sh

.PHONY: bench
bench: all tests/scale
	@set -eu; d=$$(mktemp -d); trap 'rm -rf "$$d"' EXIT; \
	$(CC) -std=c17 -O3 -march=native -fno-tree-vectorize -Dlf_count=scalar_count -c src/scan.c -o "$$d/ref.o"; \
	$(CC) -std=c17 -O3 -march=native -fopenmp-simd -c src/scan.c -o "$$d/native.o"; \
	$(CC) -std=c17 -O3 tests/bench.c src/map.c "$$d/native.o" "$$d/ref.o" -o "$$d/bench" -lcrypto; \
	root=$$(pwd); cd "$$d"; "$$root/tests/scale"; ./bench "$$root/forge-lf" pack bench.lfm page-*.json

tests/fuzz_decimal: tests/fuzz_decimal.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -o $@ $< $(LDFLAGS)
.PHONY: decimals
decimals: forge-lf lf-audit tests/fuzz_decimal
	@set -eu; d=$$(mktemp -d); trap 'rm -rf "$$d"' EXIT; \
	./tests/fuzz_decimal > "$$d/gen.json"; \
	./forge-lf pack "$$d/gen.lfm" "$$d/gen.json"; \
	./lf-audit "$$d/gen.lfm" "$$d/gen.json" > "$$d/audit"; \
	jq -e '.ordinates==100000 and .rounding_errors==0 and .collapsed_gaps==0' "$$d/audit" >/dev/null; \
	cat "$$d/audit"

.PHONY: leaves-check leaves-build leaves-verify leaves-test
leaves-check leaves-build leaves-verify leaves-test:
	bash tools/four-leaves $(@:leaves-%=%)
