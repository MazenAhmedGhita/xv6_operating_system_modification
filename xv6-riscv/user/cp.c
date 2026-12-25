#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define BUFSIZE 512

static char buf[BUFSIZE];

static void
usage(int fd)
{
  fprintf(fd, "Usage: cp source destination\n");
  fprintf(fd, "       cp ?    show this help\n");
}

// Copy everything from src to dst.
// Returns 0 on success, -1 on a read or write error.
static int
copy(int src, int dst)
{
  int n;

  while((n = read(src, buf, sizeof(buf))) > 0){
    int written = 0;

    // write() may write fewer bytes than requested,
    // so keep going until the whole chunk is out.
    while(written < n){
      int w = write(dst, buf + written, n - written);
      if(w <= 0){
        fprintf(2, "cp: write error\n");
        return -1;
      }
      written += w;
    }
  }

  if(n < 0){
    fprintf(2, "cp: read error\n");
    return -1;
  }
  return 0;
}

int
main(int argc, char *argv[])
{
  int src, dst, result;
  struct stat sst, dstat;

  if(argc == 2 && strcmp(argv[1], "?") == 0){
    usage(1);
    exit(0);
  }

  if(argc != 3){
    fprintf(2, "cp: wrong number of arguments\n");
    usage(2);
    exit(1);
  }

  if((src = open(argv[1], O_RDONLY)) < 0){
    fprintf(2, "cp: cannot open %s\n", argv[1]);
    exit(1);
  }

  if(fstat(src, &sst) < 0){
    fprintf(2, "cp: cannot stat %s\n", argv[1]);
    close(src);
    exit(1);
  }

  if(sst.type == T_DIR){
    fprintf(2, "cp: %s is a directory\n", argv[1]);
    close(src);
    exit(1);
  }

  // Opening the destination with O_TRUNC would erase the source
  // if both names refer to the same file, so check first.
  if(stat(argv[2], &dstat) == 0 &&
     dstat.dev == sst.dev && dstat.ino == sst.ino){
    fprintf(2, "cp: %s and %s are the same file\n", argv[1], argv[2]);
    close(src);
    exit(1);
  }

  if((dst = open(argv[2], O_WRONLY | O_CREATE | O_TRUNC)) < 0){
    fprintf(2, "cp: cannot create %s\n", argv[2]);
    close(src);
    exit(1);
  }

  result = copy(src, dst);

  close(src);
  close(dst);
  exit(result == 0 ? 0 : 1);
}