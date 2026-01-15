CC = gcc
CFLAGS = -g -Wall
LEX = flex
YACC = bison

OBJS = bminor.o encoder.o scanner.o parser.o expr.o stmt.o type.o param_list.o decl.o resolve.o scope.o hash_table.o symbol.o typecheck.o codegen.o scratch.o label.o

all: bminor 

bminor: $(OBJS)
	$(CC) $(CFLAGS) -o bminor $(OBJS)

bminor.o: bminor.c encoder.h token.h decl.h resolve.h typecheck.h codegen.h
	$(CC) $(CFLAGS) -c bminor.c

encoder.o: encoder.c encoder.h
	$(CC) $(CFLAGS) -c encoder.c

scanner.o: scanner.c token.h
	$(CC) $(CFLAGS) -c scanner.c

scanner.c: scanner.l token.h
	$(LEX) -o scanner.c scanner.l

parser.o: parser.c token.h decl.h stmt.h expr.h type.h param_list.h
	$(CC) $(CFLAGS) -c parser.c

parser.c parser.h: parser.y
	$(YACC) -d -o parser.c parser.y

expr.o: expr.c expr.h symbol.h
	$(CC) $(CFLAGS) -c expr.c

stmt.o: stmt.c stmt.h decl.h expr.h
	$(CC) $(CFLAGS) -c stmt.c

type.o: type.c type.h param_list.h
	$(CC) $(CFLAGS) -c type.c

param_list.o: param_list.c param_list.h type.h
	$(CC) $(CFLAGS) -c param_list.c

decl.o: decl.c decl.h type.h stmt.h expr.h
	$(CC) $(CFLAGS) -c decl.c

resolve.o: resolve.c resolve.h decl.h stmt.h expr.h scope.h
	$(CC) $(CFLAGS) -c resolve.c

scope.o: scope.c scope.h symbol.h hash_table.h
	$(CC) $(CFLAGS) -c scope.c

hash_table.o: hash_table.c hash_table.h
	$(CC) $(CFLAGS) -c hash_table.c

symbol.o: symbol.c symbol.h
	$(CC) $(CFLAGS) -c symbol.c

typecheck.o: typecheck.c typecheck.h decl.h stmt.h expr.h type.h
	$(CC) $(CFLAGS) -c typecheck.c

codegen.o: codegen.c codegen.h decl.h stmt.h expr.h scratch.h label.h
	$(CC) $(CFLAGS) -c codegen.c

scratch.o: scratch.c scratch.h
	$(CC) $(CFLAGS) -c scratch.c

label.o: label.c label.h
	$(CC) $(CFLAGS) -c label.c
	
clean:
	rm -f bminor $(OBJS) scanner.c parser.c parser.h
	rm -f test/*/*.out test/*/*.s test/*/*.err
	rm -f parser.tab.c
	rm -f test/codegen/good{0..30} 
	rm -f *.s 
	rm -f *.o
	rm -f myprogram


test: bminor
	@echo "Running encoder tests..."
	@chmod +x runtests.sh
	@./runtests.sh
	@echo ""
	@echo "Running scanner tests..."
	@chmod +x runtests_scanner.sh
	@./runtests_scanner.sh
	@echo ""
	@echo "Running parser tests..."
	@chmod +x runtests_parser.sh
	@./runtests_parser.sh
	@echo ""
	@echo "Running printer tests..."
	@chmod +x runtests_printer.sh
	@./runtests_printer.sh
	@echo ""
	@echo "Running resolver tests..."
	@chmod +x runtests_resolver.sh
	@./runtests_resolver.sh
	@echo ""
	@echo "Running typechecker tests..."
	@chmod +x runtests_typecheck.sh
	@./runtests_typecheck.sh
	@echo ""
	@echo "Running codegen tests..."
	@chmod +x runtests_codegen.sh
	@./runtests_codegen.sh

.PHONY: all clean test