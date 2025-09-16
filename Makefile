#Variable for gcc flags
CFLAGS = -Wall -ansi -std=c99 -g
#default target to compile 
fs_emulator: fs_emulator.c 
	gcc ${CFLAGS} fs_emulator.c -o fs_emulator
run: #run program
	./fs_emulator	
clean: 
	rm -f fs_emulator
	rm -r fs_emulator.dSYM