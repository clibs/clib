#include "clib-validate.h"
#include "describe/describe.h"

int main() {
  describe("clib_validate_name") {
    it("should accept a plain package name") {
      assert_equal(1, clib_validate_name("copy"));
      assert_equal(1, clib_validate_name("list"));
      assert_equal(1, clib_validate_name("gumbo-parser"));
    }

    it("should reject a NULL or empty name") {
      assert_equal(0, clib_validate_name(NULL));
      assert_equal(0, clib_validate_name(""));
    }

    it("should reject names with a path separator") {
      assert_equal(0, clib_validate_name("foo/bar"));
      assert_equal(0, clib_validate_name("foo\\bar"));
    }

    it("should reject parent-directory traversal") {
      assert_equal(0, clib_validate_name(".."));
      assert_equal(0, clib_validate_name("../../../../tmp/pwn"));
      assert_equal(0, clib_validate_name("..\\..\\Windows\\Temp\\pwn"));
    }
  }

  return assert_failures();
}
