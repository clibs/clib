#include "../../src/common/clib-cache.h"
#include <describe/describe.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
  char name[BUFSIZ * 2];

  memset(name, 'a', sizeof(name) - 1);
  name[sizeof(name) - 1] = '\0';

  describe("clib-cache with a package name longer than the path buffer") {

    it("should initialize succesfully") {
      assert_equal(0, clib_cache_init(30));
    }

    it("should refuse the json cache instead of writing past the buffer") {
      assert_equal(0, clib_cache_has_json("author", name, "1.0.0"));
      assert_null(clib_cache_read_json("author", name, "1.0.0"));
      assert_equal(-1, clib_cache_save_json("author", name, "1.0.0", "{}"));
      assert_equal(-1, clib_cache_delete_json("author", name, "1.0.0"));
    }

    it("should refuse the package cache instead of writing past the buffer") {
      assert_equal(0, clib_cache_has_package("author", name, "1.0.0"));
      assert_equal(-1, clib_cache_is_expired_package("author", name, "1.0.0"));
      assert_equal(-1, clib_cache_save_package("author", name, "1.0.0",
                                               "../../deps/copy"));
      assert_equal(-1, clib_cache_load_package("author", name, "1.0.0",
                                               "./fixtures/long-slug"));
      assert_equal(-1, clib_cache_delete_package("author", name, "1.0.0"));
    }
  }

  return assert_failures();
}
