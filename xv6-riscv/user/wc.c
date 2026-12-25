#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

static char buf[512];

static void
usage(void)
{
  printf("Usage: wc [-l] [-w] [-c] [-L] [file ...]\n");
}

static void
print_counts(int l, int w, int c, int max_len, int flag_l, int flag_w,
             int flag_c, int flag_L, char *name)
{
  int first = 1;

  if (flag_l) {
    printf("%d", l);
    first = 0;
  }
  if (flag_w) {
    printf("%s%d", first ? "" : " ", w);
    first = 0;
  }
  if (flag_c) {
    printf("%s%d", first ? "" : " ", c);
    first = 0;
  }
  if (flag_L) {
    printf("%s%d", first ? "" : " ", max_len);
    first = 0;
  }
  if (name[0] != '\0')
    printf(" %s", name);
  printf("\n");
}

static int
wc(int fd, char *name, int flag_l, int flag_w, int flag_c, int flag_L,
   int *out_l, int *out_w, int *out_c, int *out_L)
{
  int i, n;
  int l, w, c, inword;
  int cur_len, max_len;

  l = w = c = 0;
  inword = 0;
  cur_len = 0;
  max_len = 0;

  while ((n = read(fd, buf, sizeof(buf))) > 0) {
    for (i = 0; i < n; i++) {
      c++;
      if (buf[i] == '\n') {
        l++;
        if (cur_len > max_len)
          max_len = cur_len;
        cur_len = 0;
      } else {
        cur_len++;
      }
      if (strchr(" \r\t\n\v", buf[i]))
        inword = 0;
      else if (!inword) {
        w++;
        inword = 1;
      }
    }
  }
  if (n < 0) {
    fprintf(2, "wc: read error\n");
    return -1;
  }
  if (cur_len > max_len)
    max_len = cur_len;

  print_counts(l, w, c, max_len, flag_l, flag_w, flag_c, flag_L, name);

  *out_l = l;
  *out_w = w;
  *out_c = c;
  *out_L = max_len;
  return 0;
}

int
main(int argc, char *argv[])
{
  int i, j, fd;
  int flag_l = 0, flag_w = 0, flag_c = 0, flag_L = 0;
  int nfiles = 0;
  int err = 0;
  int tot_l = 0, tot_w = 0, tot_c = 0, tot_L = 0;

  if (argc == 2 && strcmp(argv[1], "?") == 0) {
    usage();
    exit(0);
  }

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "?") == 0) {
      usage();
      exit(0);
    }
    if (argv[i][0] == '-') {
      if (argv[i][1] == '\0') {
        fprintf(2, "wc: invalid option -\n");
        usage();
        exit(1);
      }
      for (j = 1; argv[i][j] != '\0'; j++) {
        switch (argv[i][j]) {
        case 'l':
          flag_l = 1;
          break;
        case 'w':
          flag_w = 1;
          break;
        case 'c':
          flag_c = 1;
          break;
        case 'L':
          flag_L = 1;
          break;
        default:
          fprintf(2, "wc: invalid option -%c\n", argv[i][j]);
          usage();
          exit(1);
        }
      }
    } else {
      nfiles++;
    }
  }

  if (!flag_l && !flag_w && !flag_c && !flag_L) {
    flag_l = 1;
    flag_w = 1;
    flag_c = 1;
  }

  if (nfiles == 0) {
    int l, w, c, L;
    if (wc(0, "", flag_l, flag_w, flag_c, flag_L, &l, &w, &c, &L) < 0)
      exit(1);
    exit(0);
  }

  for (i = 1; i < argc; i++) {
    int l, w, c, L;
    if (argv[i][0] == '-')
      continue;
    if ((fd = open(argv[i], O_RDONLY)) < 0) {
      fprintf(2, "wc: cannot open %s\n", argv[i]);
      err = 1;
      continue;
    }
    if (wc(fd, argv[i], flag_l, flag_w, flag_c, flag_L, &l, &w, &c, &L) < 0) {
      err = 1;
    } else {
      tot_l += l;
      tot_w += w;
      tot_c += c;
      if (L > tot_L)
        tot_L = L;
    }
    close(fd);
  }

  if (nfiles > 1)
    print_counts(tot_l, tot_w, tot_c, tot_L, flag_l, flag_w, flag_c, flag_L,
                 "total");

  exit(err);
}
