#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void check_mode(int fd, mode_t mode)
{
    struct stat st;
    assert(fd >= 0);
    assert(fstat(fd, &st) == 0);
    assert((st.st_mode & 0777) == mode);
    assert(close(fd) == 0);
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    assert(chdir(argv[1]) == 0);
    umask(0);

    check_mode(open("created", O_CREAT | O_RDWR, 0640), 0640);
    check_mode(open("created", O_RDONLY), 0640);
    check_mode(openat(AT_FDCWD, "at-created", O_CREAT | O_RDWR, 0604), 0604);
    check_mode(openat(AT_FDCWD, "at-created", O_RDONLY), 0604);

    int dir = open(".", O_RDONLY);
    assert(dir >= 0);
    assert(chdir("/") == 0);
    check_mode(openat(dir, "dir-created", O_CREAT | O_RDWR, 0620), 0620);
    check_mode(openat(dir, "dir-created", O_RDONLY), 0620);
    assert(symlinkat("dir-created", dir, "link") == 0);
    char target[32] = {0};
    assert(readlinkat(dir, "link", target, sizeof(target)) == sizeof("dir-created") - 1);
    assert(strcmp(target, "dir-created") == 0);

    struct stat st;
    assert(symlinkat(argv[1], dir, "absolute-link") == 0);
    assert(fstatat(dir, "absolute-link/created", &st, AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISREG(st.st_mode));
    assert(fstatat(dir, "link", &st, AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISLNK(st.st_mode));
    struct timespec times[2] = { { 1234567890, 0 }, { 1234567890, 0 } };
    assert(utimensat(dir, "link", times, AT_SYMLINK_NOFOLLOW) == 0);
    assert(fstatat(dir, "link", &st, AT_SYMLINK_NOFOLLOW) == 0);
    assert(st.st_mtime == times[1].tv_sec);
    assert(fchdir(dir) == 0);
    assert(utimensat(AT_FDCWD, "dir-created", times, 0) == 0);
    assert(stat("dir-created", &st) == 0);
    assert(st.st_mtime == times[1].tv_sec);

    // An absolute fake path exercises timestamp rewriting, as used by Nix.
    assert(utimensat(AT_FDCWD, argv[1], times, 0) == 0);
    assert(stat(argv[1], &st) == 0);
    assert(st.st_mtime == times[1].tv_sec);
    assert(close(dir) == 0);
    puts("fakedir tests passed");
}
