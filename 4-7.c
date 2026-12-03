//
// Created by 11135 on 2020/11/20.
//

#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <limits.h>
#include <errno.h>
#include "ourhdr.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

typedef int Myfunc(const char *, const struct stat *, int);
static Myfunc myfunc;
static int myftw(const char *, Myfunc *);
static int dopath(Myfunc *);

static long nreg, ndir, nblk, nchr, nfifo, nslink, nsock, ntot;
static char fullpath[PATH_MAX];

int main(int argc, char **argv)
{
    int ret;
    if (argc != 2)
        err_quit("usage: ftw <starting-pathname>");
    ret = myftw(argv[1], myfunc);
    if ((ntot = nreg + ndir + nblk + nchr + nfifo + nslink + nsock) == 0)
        ntot = 1;
    printf("regular files = %7ld, %5.2f %%\n", nreg, nreg*100.0/ntot);
    printf("directories = %7ld, %5.2f %%\n", ndir, ndir*100.0/ntot);
    printf("block special = %7ld, %5.2f %%\n", nblk, nblk*100.0/ntot);
    printf("char special = %7ld, %5.2f %%\n", nchr, nchr*100.0/ntot);
    printf("FIFOs = %7ld, %5.2f %%\n", nfifo, nfifo*100.0/ntot);
    printf("symbolic links = %7ld, %5.2f %%\n", nslink, nslink*100.0/ntot);
    printf("sockets = %7ld, %5.2f %%\n", nsock, nsock*100.0/ntot);
    return ret == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

#define FTW_F       1
#define FTW_D       2
#define FTW_DNR     3
#define FTW_NS      4

static int myftw(const char *pathname, Myfunc *func)
{
    size_t length = strlen(pathname);

    while (length > 1 && pathname[length - 1] == '/')
        --length;
    if (length >= sizeof(fullpath)) {
        errno = ENAMETOOLONG;
        err_ret("path too long: %s", pathname);
        return -1;
    }
    memcpy(fullpath, pathname, length);
    fullpath[length] = '\0';
    return dopath(func);
}

static int dopath(Myfunc *func)
{
    struct stat     statbuf;
    struct dirent   *dirp;
    DIR             *dp;
    int             ret;
    char            *ptr;
    size_t          base_len;
    int             is_root;

    if (lstat(fullpath, &statbuf) < 0)
        return (func(fullpath, &statbuf, FTW_NS));
    if (S_ISDIR(statbuf.st_mode) == 0)
        return (func(fullpath, &statbuf, FTW_F));

    if ((ret = func(fullpath, &statbuf, FTW_D)) != 0)
        return ret;
    base_len = strlen(fullpath);
    is_root = base_len == 1 && fullpath[0] == '/';
    if (!is_root && base_len + 1 >= sizeof(fullpath)) {
        errno = ENAMETOOLONG;
        err_ret("path too long: %s", fullpath);
        return -1;
    }
    ptr = fullpath + (is_root ? 1 : base_len + 1);
    if (!is_root)
        fullpath[base_len] = '/';
    *ptr = 0;

    if ((dp = opendir(fullpath)) == NULL) {
        if (is_root)
            fullpath[1] = '\0';
        else
            fullpath[base_len] = '\0';
        return func(fullpath, &statbuf, FTW_DNR);
    }

    ret = 0;
    while ((dirp = readdir(dp)) != NULL)
    {
        size_t name_len;

        if (strcmp(dirp->d_name, ".") == 0 ||
             strcmp(dirp->d_name, "..") == 0)
        {
            continue;
        }
        name_len = strlen(dirp->d_name);
        if (name_len >= sizeof(fullpath) - (size_t)(ptr - fullpath)) {
            errno = ENAMETOOLONG;
            err_ret("path too long below %s", fullpath);
            ret = -1;
            break;
        }
        memcpy(ptr, dirp->d_name, name_len + 1);
        if ((ret = dopath(func)) != 0)
            break;
    }
    if (closedir(dp) < 0)
    {
        if (ret == 0)
            ret = -1;
        err_ret("can't close directory %s", fullpath);
    }
    if (is_root)
        fullpath[1] = '\0';
    else
        fullpath[base_len] = '\0';

    return ret;

}


static int myfunc(const char *pathname, const struct stat *statptr, int type)
{
    switch(type)
    {
        case FTW_F:
            switch (statptr->st_mode & S_IFMT)
            {
                case S_IFREG:
                    nreg++;
                    break;
                case S_IFBLK:
                    nblk++;
                    break;
                case S_IFCHR:
                    nchr++;
                    break;
                case S_IFIFO:
                    nfifo++;
                    break;
                case S_IFLNK:
                    nslink++;
                    break;
                case S_IFSOCK:
                    nsock++;
                    break;
                case S_IFDIR:
                    err_dump("for S_IFDIR for %s", pathname);
            }
            break;
        case FTW_D:
            ndir++;
            break;
        case FTW_DNR:
            err_ret("cant't read directory %s", pathname);
            return -1;
        case FTW_NS:
            err_ret("stat error for %s", pathname);
            return -1;
        default:
            err_dump("unknown type %d for pathname %s", type, pathname);

    }
    return 0;
}
