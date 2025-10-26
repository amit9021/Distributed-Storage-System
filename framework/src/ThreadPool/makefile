SUBDIR = ../../include
CONCRETE_INCLUDE = ../../../concrete/include

WS = ThreadPool


CC = g++
CFLAGS = -std=c++11 -pedantic-errors -Wall -Wextra -g -I$(SUBDIR)

DEBUG = gcc -ansi -pedantic-errors -Wall -Wextra -g
RELEASE = -ansi -pedantic-errors -Wall -Wextra -DNDEBUG -O3 -I$(SUBDIR)


comp: 
	$(CC) $(CFLAGS) ../../test/$(WS)_test.cpp $(WS).cpp -o $(WS).out

createlibar: createlib
	ar rcs ./lib/lib_$(WS).a ./obj/$(WS).o

createlib:
	$(CC) $(CFLAGS) $(WS).c -c
	mv $(WS).o obj

run_release: comp_release
	./$(WS)_rel.out

comp_release:
	$(CC) $(RELEASE) ../../test/$(WS)_test.c $(WS).c ../$(DEPEND).c $(SUBDIR)/tests.c -o $(WS)_rel.out

clean:
	rm -f *.out *.o *.ar
