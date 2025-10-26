SUBDIR = ../../include


WS = dir_monitor
DEPEND = dll_loader

CC = g++

CFLAGS = -std=c++11 -pedantic-errors -Wall -Wextra -g -I$(SUBDIR)

DEBUG = gcc -ansi -pedantic-errors -Wall -Wextra -g
RELEASE = -ansi -pedantic-errors -Wall -Wextra -DNDEBUG -O3 -I$(SUBDIR)

	
comp  :  
	$(CC) $(CFLAGS) ../../test/$(WS)_test.cpp $(WS).cpp ../dll_loader/$(DEPEND).cpp -o $(WS).out 
	
createlibar  :  createlib 
	ar rcs ./lib/lib_$(WS).a ./obj/$(WS).o 

createlib  :   
	cc $(CFLAGS) $(WS).c -c 
	mv $(WS).o obj   
	
run_relise : comp_relise
	./$(WS)_rel.out 
	
comp_relise: 
	cc $(RELEASE) ../../test/$(WS)_test.c $(WS).c ../$(DEPEND).c  $(SUBDIR)/tests.c -o $(WS)_rel.out	
clean : 
	rm *.out *.o *.ar 
