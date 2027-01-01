
// Build Executable
gcc -c src/util.c -o build/util.o

gcc -c src/mp3.c -o build/mp3.o

gcc -c src/sync.c -o build/sync.o

gcc src/main.c build/mp3.o build/util.o build/sync.o

// Command
./a SYNC -m (MasterDirectory) -s (SlaveDirectory) (SlaveDirectory)
