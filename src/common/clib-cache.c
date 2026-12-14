//
// clib-cache.c
//
// Copyright (c) 2016-2020 clib authors
// MIT licensed
//

#include "clib-cache.h"
#include "copy/copy.h"
#include "fs/fs.h"
#include "rimraf/rimraf.h"
#include <limits.h>
#include <mkdirp/mkdirp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define GET_PKG_CACHE(a, n, v, err)                                            \
  char pkg_cache[BUFSIZ];                                                      \
  if (0 != package_cache_path(pkg_cache, sizeof(pkg_cache), a, n, v)) {        \
    return err;                                                                \
  }

#define GET_JSON_CACHE(a, n, v, err)                                           \
  char json_cache[BUFSIZ];                                                     \
  if (0 != json_cache_path(json_cache, sizeof(json_cache), a, n, v)) {         \
    return err;                                                                \
  }

#ifdef _WIN32
#define BASE_DIR getenv("AppData")
#else
#define BASE_DIR getenv("HOME")
#endif

#define BASE_CACHE_PATTERN "%s/.cache/clib"
#define PKG_CACHE_PATTERN "%s/%s_%s_%s"
#define JSON_CACHE_PATTERN "%s/%s_%s_%s.json"

/** Portable PATH_MAX ? */
static char package_cache_dir[BUFSIZ];
static char search_cache[BUFSIZ];
static char json_cache_dir[BUFSIZ];
static char meta_cache_dir[BUFSIZ];
static time_t expiration;

/**
 * Format a cache path into `dest`, failing instead of truncating or writing
 * past the end of the buffer.
 */
static int cache_path(char *dest, size_t size, const char *format, ...) {
  va_list args;
  int rc;

  va_start(args, format);
  rc = vsnprintf(dest, size, format, args);
  va_end(args);

  if (rc < 0 || (size_t)rc >= size) {
    return -1;
  }

  return 0;
}

static int json_cache_path(char *pkg_cache, size_t size, char *author,
                           char *name, char *version) {
  return cache_path(pkg_cache, size, JSON_CACHE_PATTERN, json_cache_dir, author,
                    name, version);
}

static int package_cache_path(char *json_cache, size_t size, char *author,
                              char *name, char *version) {
  return cache_path(json_cache, size, PKG_CACHE_PATTERN, package_cache_dir,
                    author, name, version);
}

const char *clib_cache_dir(void) { return package_cache_dir; }

static int check_dir(char *dir) {
  if (0 != (fs_exists(dir))) {
    return mkdirp(dir, 0700);
  }
  return 0;
}

int clib_cache_meta_init(void) {
  if (0 != cache_path(meta_cache_dir, sizeof(meta_cache_dir),
                      BASE_CACHE_PATTERN "/meta", BASE_DIR)) {
    return -1;
  }

  if (0 != check_dir(meta_cache_dir)) {
    return -1;
  }

  return 0;
}

const char *clib_cache_meta_dir(void) { return meta_cache_dir; }

int clib_cache_init(time_t exp) {
  expiration = exp;

  if (0 != cache_path(package_cache_dir, sizeof(package_cache_dir),
                      BASE_CACHE_PATTERN "/packages", BASE_DIR) ||
      0 != cache_path(json_cache_dir, sizeof(json_cache_dir),
                      BASE_CACHE_PATTERN "/json", BASE_DIR) ||
      0 != cache_path(search_cache, sizeof(search_cache),
                      BASE_CACHE_PATTERN "/search.html", BASE_DIR)) {
    return -1;
  }

  if (0 != check_dir(package_cache_dir)) {
    return -1;
  }
  if (0 != check_dir(json_cache_dir)) {
    return -1;
  }

  return 0;
}

static int is_expired(char *cache) {
  fs_stats *stat = fs_stat(cache);

  if (!stat) {
    return -1;
  }

  time_t modified = stat->st_mtime;
  time_t now = time(NULL);
  free(stat);

  return now - modified >= expiration;
}

int clib_cache_has_json(char *author, char *name, char *version) {
  GET_JSON_CACHE(author, name, version, 0);

  return 0 == fs_exists(json_cache) && !is_expired(json_cache);
}

char *clib_cache_read_json(char *author, char *name, char *version) {
  GET_JSON_CACHE(author, name, version, NULL);

  if (is_expired(json_cache)) {
    return NULL;
  }

  return fs_read(json_cache);
}

int clib_cache_save_json(char *author, char *name, char *version,
                         char *content) {
  GET_JSON_CACHE(author, name, version, -1);

  return fs_write(json_cache, content);
}

int clib_cache_delete_json(char *author, char *name, char *version) {
  GET_JSON_CACHE(author, name, version, -1);

  return unlink(json_cache);
}

int clib_cache_has_search(void) {
  return 0 == fs_exists(search_cache) && !is_expired(search_cache);
}

char *clib_cache_read_search(void) {
  if (!clib_cache_has_search()) {
    return NULL;
  }
  return fs_read(search_cache);
}

int clib_cache_save_search(char *content) {
  return fs_write(search_cache, content);
}

int clib_cache_delete_search(void) { return unlink(search_cache); }

int clib_cache_has_package(char *author, char *name, char *version) {
  GET_PKG_CACHE(author, name, version, 0);

  return 0 == fs_exists(pkg_cache) && !is_expired(pkg_cache);
}

int clib_cache_is_expired_package(char *author, char *name, char *version) {
  GET_PKG_CACHE(author, name, version, -1);

  return is_expired(pkg_cache);
}

int clib_cache_save_package(char *author, char *name, char *version,
                            char *pkg_dir) {
  GET_PKG_CACHE(author, name, version, -1);

  if (0 == fs_exists(pkg_cache)) {
    rimraf(pkg_cache);
  }

  return copy_dir(pkg_dir, pkg_cache);
}

int clib_cache_load_package(char *author, char *name, char *version,
                            char *target_dir) {
  GET_PKG_CACHE(author, name, version, -1);

  if (-1 == fs_exists(pkg_cache)) {
    return -1;
  }

  if (is_expired(pkg_cache)) {
    rimraf(pkg_cache);

    return -2;
  }

  return copy_dir(pkg_cache, target_dir);
}

int clib_cache_delete_package(char *author, char *name, char *version) {
  GET_PKG_CACHE(author, name, version, -1);

  return rimraf(pkg_cache);
}
