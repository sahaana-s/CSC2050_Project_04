#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

// splits the line into arguments and runs curl through exec
// this should not return anything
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

// spawn a child for each line - called by process_file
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

// processes every line - if more download requests made, additional requests made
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

// takes in command line inputs and opens file to beginning processing lines and urls
int main(int argc, char *argv[]) {
	FILE *fp;
	long processmax;

	if (argc != 3) {
		fprintf(stderr, "not enough arguments");
		exit(1);
	}
	char *end;
	processmax = strtol(argv[2], &end, 10);
	
	fp = fopen(argv[1], "r");
	if (fp == NULL) {
		perror(argv[1]);
		exit(1);
	}
	process_file(fp, (int)processmax);
	fclose(fp);
	return 0;

}
