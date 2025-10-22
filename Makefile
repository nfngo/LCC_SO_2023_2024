CC = gcc
CFLAGS = -Wall -g -Iinclude
LDFLAGS =
all: folders orchestrator client
orchestrator: bin/orchestrator
client: bin/client
utils: bin/utils
task: bin/task
folders:
	@mkdir -p src include obj bin tmp
bin/orchestrator: obj/orchestrator.o obj/utils.o obj/task.o
	$(CC) $(LDFLAGS) $^ -o $@
bin/client: obj/client.o
	$(CC) $(LDFLAGS) $^ -o $@
bin/utils: obj/utils.o
	$(CC) -o bin/utils -g obj/utils.o
bin/task: obj/task.o
	$(CC) -o bin/task -g obj/task.o
obj/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@
clean:
	rm -f obj/* tmp/* bin/*