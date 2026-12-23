CC ?= cc
CFLAGS ?= -O3 -march=native
WARN = -Wall -Wextra -Werror -std=gnu17
CPPFLAGS += -I../fast -I../lanes/crossing
PRICE = ../lanes/crossing/price.h
GATE = gates.c gates.h ../fast/stage.h
BASE = $(CC) $(CPPFLAGS) $(WARN) $(CFLAGS)
TOOLS = gateaudit observe prefix
CONTROLS = gates_bench native_check selector_check rows_check prefix_check

.PHONY: all clean test fuzz bench
all: $(TOOLS) libreuse.a
gates.o: $(GATE)
	$(BASE) -c gates.c
prefix.o: prefix.c prefix.h
	$(BASE) -c prefix.c
libreuse.a: gates.o prefix.o
	$(AR) rcs $@ $^
gateaudit: gateaudit.c $(GATE) libreuse.a
	$(BASE) $< libreuse.a -o $@
observe: observe.c
	$(BASE) $< -o $@
prefix: prefix_main.c prefix.h $(PRICE) libreuse.a
	$(BASE) -Wno-unused-function $< libreuse.a -o $@
prefix_check: prefix_check.c prefix_main.c $(PRICE) prefix.h libreuse.a
	$(BASE) -Wno-unused-function $< libreuse.a -lm -o $@
rows_check: rows_check.c row_dag.h $(GATE) libreuse.a
	$(BASE) $< libreuse.a -lgmp -o $@
native_check selector_check: %: %.c
	$(BASE) $< -lgmp -o $@
gates_bench: gates_bench.c $(GATE) libreuse.a ../fast/stage.c
	$(BASE) $< ../fast/stage.c libreuse.a -o $@
test fuzz: all native_check selector_check rows_check prefix_check
	sh check_math.sh
	sh check_gates.sh
	sh check_observe.sh
bench: gates_bench prefix_check
	./gates_bench
	./prefix_check bench
clean:
	$(RM) $(TOOLS) $(CONTROLS) gates.o prefix.o libreuse.a
