all: parent child
parent: parent.c  child
	gcc -o parent parent.c -lrt
child: child.c
	gcc -o child child.c -lrt
clean:
	rm parent
	rm child
	rm *.o
run:
	./parent
