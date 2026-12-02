#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

void run_curl(char *line, int linenum) {
	char *argv[8];
	char *file = strtok(line, " \r\n");
	char *url = strtok(NULL, " \r\n");
	char *seconds = strtok(NULL, " \r\n");
	int argc = 0;

	if (file == NULL || url == NULL) {
		fprintf(stderr, "line %d", linenum);
		exit(1);
	}

	argv[argc++] = "curl";
	if (seconds != NULL) {
		argv[argc++] = "-m";
		argv[argc++] = seconds;
	}
	argv[argc++] = "-o";
	argv[argc++] = file;
	argv[argc++] = "-s";
	argv[argc++] = url;
	argv[argc] = NULL;

	execvp("curl", argv);
	perror("execvp");
	exit(1);
}

int spawn(char *line, int linenum) {
	pid_t pid = fork();

	if (pid < 0) {
		perror("fork");
		return -1;
	}
	else if (pid == 0) {
		run_curl(line, linenum);
	}
	else {
		printf("process %d processing line#%d\n", (int)pid, linenum);
	}
	fflush(stdout);
	return 0;
}

void process_file(FILE *fp, int processmax) {
	char *line = NULL;
	size_t size = 0;
	int active = 0;
	int linenum = 0;

	while (getline(&line, &size, fp) != -1) {
		linenum++;
		if (active == processmax) {
			wait(NULL);
			active--;
		}
		if (spawn(line, linenum) == 0) {
			active++;
		}
	}
	free(line);
	while (active > 0){
		wait(NULL);
		active--;
	}
}
	

long convertstrtoint(char *str) {
	char *end;
	errno = 0;
	long val = strtol(str, &end, 10);
	if (errno != 0 || end == str || val <= 0) {
		return -1;
	}
	return val;
}

int main(int argc, char *argv[]) {
	FILE *fp;
	long processmax;

	if (argc != 3) {
		fprintf(stderr, "not enough arguments");
		exit(1);
	}
	processmax = convertstrtoint(argv[2]);
	if (processmax == -1) {
		fprintf(stderr, "number of processes must be positive");
		exit(1);
	}
	fp = fopen(argv[1], "r");
	if (fp == NULL) {
		perror(argv[1]);
		exit(1);
	}
	process_file(fp, (int)processmax);
	fclose(fp);
	return 0;

}
