main: main.c
	cc -Wall -Wextra -o main -ggdb main.c

inspect: inspect.c
	cc -o inspect inspect.c

clean:
	rm data/** inspect main
