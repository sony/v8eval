#include "v8eval.h"

#include <thread>

#include "gtest/gtest.h"

namespace {

// V8 is disposed in TearDown, before main returns, because V8's own static
// objects may already be destroyed when a static destructor runs.
class V8EvalEnvironment : public ::testing::Environment {
 public:
  void SetUp() override {
    v8eval::initialize();
  }

  void TearDown() override {
    v8eval::dispose();
  }
};

::testing::Environment* const v8eval_environment =
    ::testing::AddGlobalTestEnvironment(new V8EvalEnvironment);

}  // namespace

void test_eval() {
  v8eval::_V8 v8;

  ASSERT_STREQ("undefined", v8.eval("").c_str());
  ASSERT_STREQ("3", v8.eval("1 + 2").c_str());
  ASSERT_STREQ("\"𩸽\"", v8.eval("'\\ud867\\ude3d'").c_str());
  ASSERT_STREQ("undefined", v8.eval("function inc(x) { return x + 1; }").c_str());
  ASSERT_STREQ("8", v8.eval("inc(7)").c_str());
  ASSERT_STREQ("{\"a\":1,\"b\":2}", v8.eval("var x = { a: 1 }; x['b'] = 2; x").c_str());

  ASSERT_STREQ("ReferenceError: foo is not defined\n    at v8eval:1:1", v8.eval("foo").c_str());
  ASSERT_STREQ("SyntaxError: Invalid or unexpected token", v8.eval("@").c_str());
}

void test_call() {
  v8eval::_V8 v8;

  ASSERT_STREQ("undefined", v8.eval("function inc(x) { return x + 1; }").c_str());
  ASSERT_STREQ("9", v8.call("inc", "[8]").c_str());

  ASSERT_STREQ("TypeError: '[' is not an array", v8.call("inc", "[").c_str());
  ASSERT_STREQ("TypeError: 'foo' is not a function", v8.call("foo", "[]").c_str());

  ASSERT_STREQ("undefined", v8.eval("function fail() { return foo; }").c_str());
  ASSERT_STREQ("ReferenceError: foo is not defined", v8.call("fail", "[]").c_str());
}

TEST(V8EvalTest, Eval) {
  test_eval();
}

TEST(V8EvalTest, Call) {
  test_call();
}

void test_eval_repeatedly() {
  for (int i = 0; i < 20; i++) {
    test_eval();
    std::cout << "." << std::flush;
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
}

void test_call_repeatedly() {
  for (int i = 0; i < 20; i++) {
    test_call();
    std::cout << "." << std::flush;
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
}

TEST(V8EvalTest, Multithreading) {
  std::thread eval(test_eval_repeatedly);
  std::thread call(test_call_repeatedly);
  eval.join();
  call.join();
  std::cout << std::endl;
}
