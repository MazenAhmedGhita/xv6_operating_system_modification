#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define MAXLINE 1024

static char line1[MAXLINE];
static char line2[MAXLINE];

static void
usage(int fd)
{
  fprintf(fd, "Usage: diff file1 file2\n");
  fprintf(fd, "       diff ?    show this help\n");
}

// Open a file for reading. Returns -1 (with a message) on failure.
static int
openfile(char *path)
{
  int fd;
  struct stat st;

  if((fd = open(path, O_RDONLY)) < 0){
    fprintf(2, "diff: cannot open %s\n", path);
    return -1;
  }
  if(fstat(fd, &st) < 0 || st.type == T_DIR){
    fprintf(2, "diff: %s is not a readable file\n", path);
    close(fd);
    return -1;
  }
  return fd;
}

// Read one line (without the '\n') into line and store its length.
// Returns 1 if a line was read, 0 at end of file, -1 on error.
static int
readline(int fd, char *line, int *len)
{
  char c;
  int n;
  int i = 0;

  while((n = read(fd, &c, 1)) == 1){
    if(c == '\n'){
      line[i] = 0;
      *len = i;
      return 1;
    }
    if(i >= MAXLINE - 1){
      fprintf(2, "diff: line too long\n");
      return -1;
    }
    line[i++] = c;
  }

  if(n < 0){
    fprintf(2, "diff: read error\n");
    return -1;
  }

  // The last line may not end with a newline.
  line[i] = 0;
  *len = i;
  return i > 0;
}

int
main(int argc, char *argv[])
{
  int fd1, fd2;
  int r1, r2;
  int len1, len2;
  int lineno = 0;
  int different = 0;

  if(argc == 2 && strcmp(argv[1], "?") == 0){
    usage(1);
    exit(0);
  }

  if(argc != 3){
    fprintf(2, "diff: wrong number of arguments\n");
    usage(2);
    exit(2);
  }

  if((fd1 = openfile(argv[1])) < 0)
    exit(2);
  if((fd2 = openfile(argv[2])) < 0){
    close(fd1);
    exit(2);
  }

  for(;;){
    r1 = readline(fd1, line1, &len1);
    r2 = readline(fd2, line2, &len2);

    if(r1 < 0 || r2 < 0){
      close(fd1);
      close(fd2);
      exit(2);
    }
    if(r1 == 0 && r2 == 0)
      break;

    lineno++;

    // Both files have this line and it matches.
    if(r1 && r2 && len1 == len2 && memcmp(line1, line2, len1) == 0)
      continue;

    different = 1;
    if(r1)
      printf("%d < %s\n", lineno, line1);
    if(r2)
      printf("%d > %s\n", lineno, line2);
  }

  if(!different)
    printf("Files are identical\n");

  close(fd1);
  close(fd2);
  exit(different);
}