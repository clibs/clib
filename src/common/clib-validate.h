//
// clib-validate.h
//
// Copyright (c) 2014-2021 clib authors
// MIT licensed
//

#ifndef CLIB_VALIDATE_H
#define CLIB_VALIDATE_H

/**
 * @return 0 if the file is valid
 */
int clib_validate(const char *file);

/**
 * Validate that `name` is safe to use as a single path component when building
 * an install or cache directory (i.e. it cannot escape the parent directory).
 *
 * @return 1 if `name` is safe, 0 otherwise
 */
int clib_validate_name(const char *name);

#endif
