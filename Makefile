CC = gcc
LEX = flex
BISON = bison
CFLAGS = -Wall -Wextra -Werror=implicit-function-declaration -g -Isrc/include -Ibuild

SRCDIR = src
BUILDDIR = build

COMPILER_SRC_FILES = $(wildcard $(SRCDIR)/compiler/main.c $(SRCDIR)/lib/*.c $(SRCDIR)/lib/t_code/*.c)
AVM_SRC_FILES = $(wildcard $(SRCDIR)/avm/main.c $(SRCDIR)/lib/*.c $(SRCDIR)/lib/t_code/*.c)

al: $(BUILDDIR)/parser.c $(BUILDDIR)/scanner.yy.c $(COMPILER_SRC_FILES) | $(BUILDDIR)
	$(CC) $(CFLAGS) -o $(BUILDDIR)/al $^

avm: $(AVM_SRC_FILES) | $(BUILDDIR)
	$(CC) $(CFLAGS) -o $(BUILDDIR)/avm $^

$(BUILDDIR)/parser.c $(BUILDDIR)/parser.h: $(SRCDIR)/compiler/parser.y | $(BUILDDIR)
	$(BISON) --defines=$(BUILDDIR)/parser.h -o $(BUILDDIR)/parser.c $<

$(BUILDDIR)/scanner.yy.c: $(SRCDIR)/compiler/scanner.l $(BUILDDIR)/parser.h | $(BUILDDIR)
	$(LEX) -o $@ $<

clean:
	rm -rf $(BUILDDIR)

test: al
	@for phase in phase2 phase3; do \
		mkdir -p test/$$phase/results; \
		for file in test/$$phase/*.txt; do \
			echo "$$file"; \
			./$(BUILDDIR)/al "$$file" > test/$$phase/results/$$(basename "$$file") 2>&1; \
			echo "---------"; \
		done; \
	done

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

.PHONY: clean test avm