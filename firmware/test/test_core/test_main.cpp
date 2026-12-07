// Placeholder so `pio test -e native` runs in CI. Replace with real
// timer and history tests in milestone 2.
#include <unity.h>

void setUp() {}
void tearDown() {}

static void test_skeleton_builds() { TEST_ASSERT_TRUE(true); }

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_skeleton_builds);
  return UNITY_END();
}
