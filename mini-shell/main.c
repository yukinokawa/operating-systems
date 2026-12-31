
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

#define MAX_TOKEN 64
#define MAX_ALIAS 20
#define MAX_LEN 1024
#define MAX_COMMAND 3

typedef struct {
  char name[128];
  char command[MAX_LEN];
} Alias;

Alias alias[MAX_ALIAS];
int alias_count = 0;

char* trim(char* str){
  if(!str) 
    return str;
  while(*str == ' ' || *str == '\t')
    str++;
  if(*str == 0)
    return str;
  char* end = str + strlen(str) -1;
  while (end > str && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')){
    *end = 0;
    end--;
  }
  return str;
}

int ali_parse(char* line) {
  char* p = line + 5;
  p = trim(p);
  if (*p == 0)
    return -1;

  char *equal = strchr(p, '=');
  if (!equal) 
    return -1; 

  char namebuffer[128];
  int lenname = equal - p;
  while (lenname > 0 && (p[lenname-1] == ' ' || p[lenname-1]=='\t')) 
    lenname--;
  if (lenname <= 0 || lenname >= (int)sizeof(namebuffer)) 
    return -1;

  strncpy(namebuffer, p, lenname);
  namebuffer[lenname] = 0;
  char *rs = equal + 1;
  rs = trim(rs);
  if (*rs != '\'') 
    return -1;                 
    
  char *ends = strrchr(rs+1, '\'');
  if (!ends)
   return -1;

  int cmdlen = ends - (rs+1);
  if (cmdlen <= 0 || cmdlen >= (int)sizeof(alias[0].command)) 
    return -1;

  int idx = -1;
  for (int i = 0; i < alias_count; i++) {
      if (strcmp(alias[i].name, namebuffer) == 0) {
        idx = i;
        break; 
      }
  }

  if (idx == -1) {
    if (alias_count >= MAX_ALIAS) {
      return -1;
    }
      idx = alias_count++;
  }
    strcpy(alias[idx].name, namebuffer);
    strncpy(alias[idx].command, rs+1, cmdlen);
    alias[idx].command[cmdlen] = 0;
    return 0;
}

int find_ali(const char* name) {
  for (int i = 0; i < alias_count; i++){
    if(strcmp(alias[i].name, name) == 0)
      return i;
  }
  return -1;
}

int token_argv(char* segment, char** argv) {
  int argc = 0;
  char* tok = strtok(segment, " ");
  while(tok && argc < MAX_TOKEN -1) {
    argv[argc++] = tok;
    tok = strtok(NULL, " ");
  }
  argv[argc] = NULL;
  return argc;
}

char** exp_ali(char** argv, int argc, int *out_argc) {
  if (argc == 0) {
    *out_argc = 0;
    return NULL;
  }

  int idx = find_ali(argv[0]);
  if (idx == -1) {
    char** result = malloc((argc+1)*sizeof(char*));
    for (int i=0;i<argc;i++) 
      result[i] = strdup(argv[i]);
    result[argc] = NULL;
    *out_argc = argc;
    return result;
  }

  char tmp[MAX_LEN];
  strncpy(tmp, alias[idx].command, sizeof(tmp)-1);
  tmp[sizeof(tmp)-1] = 0;
  char* tokens[MAX_TOKEN];
  int arg_c = 0;
  char* t = strtok(tmp, " ");
  while (t && arg_c < MAX_TOKEN -1) {
    tokens[arg_c++] = t;
    t = strtok(NULL, " ");
  }

  int newargc = arg_c + (argc - 1);
  char** result = malloc((newargc+1)*sizeof(char*));
  int pos = 0;

  for (int i = 0; i < arg_c; i++) 
    result[pos++] = strdup(tokens[i]);
  for (int i = 1; i < argc; i++) 
    result[pos++] = strdup(argv[i]);

  result[pos] = NULL;
  *out_argc = newargc;
  return result;
}

void exe_cmd(char*** cmd_argvs, int* cmd_argcs, int ncmds) {
  if(ncmds == 0)
    return;

  if (ncmds == 1 && cmd_argcs[0] > 0 && strcmp(cmd_argvs[0][0], "cd") == 0) {
    if (cmd_argcs[0] < 2) {
      return;
    }

    char *arg = cmd_argvs[0][1];
    if (strcmp(arg, "~") == 0) {
      char *home = getenv("HOME");
      if (!home) 
        home = "";
      if (chdir(home) != 0) 
        perror("cd");
    } 
    else {
      if (chdir(arg) != 0)
      perror("cd");
    }
    return;
  }

    int pipes[MAX_COMMAND-1][2];
    for (int i = 0; i < ncmds-1; i++) {
      if (pipe(pipes[i]) < 0) {
        perror("pipe");
        return;
      }
    }

    pid_t pids[MAX_COMMAND];
    for (int i = 0; i < ncmds; i++) {
      pid_t pid = fork();
      if (pid < 0) {
        perror("fork");
        for (int j = 0; j < ncmds -1; j++) { 
          close(pipes[j][0]); 
          close(pipes[j][1]); 
        }
          return;
      } 
      else if (pid == 0) {
        if (i > 0) {
          if (dup2(pipes[i-1][0], STDIN_FILENO) < 0) { 
            perror("dup2"); 
            _exit(1); 
          }
        }

        if (i < ncmds -1) {
          if (dup2(pipes[i][1], STDOUT_FILENO) < 0) {
            perror("dup2");
            _exit(1); 
          }
        }

        for (int j = 0; j < ncmds -1; j++) {
          close(pipes[j][0]);
          close(pipes[j][1]);
        }
        execvp(cmd_argvs[i][0], cmd_argvs[i]);
        perror(cmd_argvs[i][0]);
        _exit(1);
      } 
      else {
        pids[i] = pid;
      }
    }

    for (int i = 0; i < ncmds -1; i++) {
      close(pipes[i][0]);
      close(pipes[i][1]);
    }

    for (int i = 0; i < ncmds; i++) {
      int status;
      waitpid(pids[i], &status, 0);
    }
}



int main(void){
  char *line = NULL; 
  size_t cap = 0;

  while(1){
    fflush(stdout);
    ssize_t n = getline(&line, &cap, stdin);
    if (n < 0) 
      break;
    if (n > 0 && line[n-1] == '\n')
      line[n-1] = '\0';
    char* trimmed = trim(line);
    if (strcmp(trimmed, "quit") == 0)
      break;
    if(strlen(trimmed) == 0)
      continue;

    char* segments[MAX_COMMAND];
    int segnum = 0;
    char* p = trimmed;

    while(1) {
      char *sep = strstr(p, " | ");
      if(!sep) {
        segments[segnum++] = strdup(trim(p));
        break;
      } 
      else {
        int len = sep - p;
        char* tmp = malloc(len +1);
        strncpy(tmp, p, len);
        tmp[len] = 0;
        segments[segnum++] = strdup(trim(tmp));
        free(tmp);
        p = sep + 3;
      }
      if (segnum >= MAX_COMMAND) 
        break;
    }

    if (segnum > MAX_COMMAND) 
      segnum = MAX_COMMAND;

    int alias_defined = 0;
    for (int i = 0; i < segnum; i++) {
      char strcopy[MAX_LEN];
      strncpy(strcopy, segments[i], sizeof(strcopy) - 1);
      strcopy[sizeof(strcopy) - 1] = 0;

      char* tok = strtok(strcopy, " ");
      if (tok && strcmp(tok, "alias") == 0) {
        ali_parse(segments[i]);
        for (int j = 0; j < segnum; j++) 
          free(segments[j]);
        alias_defined = 1;
        break;
      }
    }

    if (alias_defined)
      continue;

    char** cmd_argvs[MAX_COMMAND];
    int cmd_argcs[MAX_COMMAND];
    for (int i = 0; i < segnum; i++) {
      char* argv[MAX_TOKEN];
      int argc = token_argv(segments[i], argv);
      int outargc = 0;
      char** expand = exp_ali(argv, argc, &outargc);
      cmd_argvs[i] = expand;
      cmd_argcs[i] = outargc;
    }

    exe_cmd(cmd_argvs, cmd_argcs, segnum);
    
    for (int i = 0; i < segnum; i++) {
      for (int j = 0; j < cmd_argcs[i]; j++) 
        free(cmd_argvs[i][j]);
      free(cmd_argvs[i]);
      free(segments[i]);
    }
  }

  free(line);
  return 0;
}
