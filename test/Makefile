TARGETS:=$(shell find . -type f -name "*.c" -exec basename -s .c -a {} \;)

all: ${TARGETS}

%: %.c
	clang -emit-llvm -S -fno-discard-value-names -c -o $@.ll $< -g

	# control flow graph

	# generate cfg dot files
	opt -dot-cfg $@.ll

	# comment out above command and uncomment below command for clean version of flow charts
	# opt -dot-cfg-only $@.ll
	
	# renaming dot file to match source file
	@if [ -f .main.dot ]; then \
		mv .main.dot $@.cfg.dot; \
	else \
		echo "Error: .main.dot not found for $<"; \
	fi
	
	# generate PNG image from dot file
	@if [ -f $@.cfg.dot ]; then \
		dot -Tpng $@.cfg.dot -o $@.cfg.png; \
	else \
		echo "Error: $@.cfg.dot not found"; \
	fi

	opt -load ../build/InstrumentPass.so -Instrument -S $@.ll -o $@.instrumented.ll
	opt -load ../build/CBIInstrumentPass.so -CBIInstrument -S $@.instrumented.ll -o $@.cbi.instrumented.ll
	opt -load ../build/ProfileInstrumentPass.so -ProfileInstrument -S $@.cbi.instrumented.ll -o $@.prof.instrumented.ll
	clang -o $@ -L${PWD}/../build -lruntime -lm $@.prof.instrumented.ll

fuzz-%: %
	@./test.sh $< 10s

clean:
	rm -rf *.ll *.cov *.jsonl *.json core.* fuzz_output_* ${TARGETS} *.dot .*.dot *.png
