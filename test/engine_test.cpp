#include <gtest/gtest.h>

#include <filesystem>
#include <string>

#include "core/config.hpp"
#include "engine/engine.hpp"

namespace fr = frankie;

namespace {

class EngineTest : public ::testing::Test {
 protected:
  void SetUp() override {
    dir_ = std::filesystem::path{::testing::TempDir()} /
           (std::string{"frankie_engine_"} + ::testing::UnitTest::GetInstance()->current_test_info()->name());
    std::filesystem::remove_all(dir_);
    std::filesystem::create_directories(dir_);
  }

  void TearDown() override { std::filesystem::remove_all(dir_); }

  [[nodiscard]] auto open(std::uint64_t memtable_capacity = fr::core::kDefaultMemtableCapacity) const {
    return fr::engine::engine::create({.root_dir_path_ = dir_, .memtable_capacity_ = memtable_capacity});
  }

  std::filesystem::path dir_;
};

TEST_F(EngineTest, PutOverwriteDelete) {
  auto engine = open();
  ASSERT_TRUE(engine);

  EXPECT_FALSE(engine->get("key"));

  ASSERT_TRUE(engine->put("key", "first"));
  EXPECT_EQ(engine->get("key").value(), "first");

  ASSERT_TRUE(engine->put("key", "second"));
  EXPECT_EQ(engine->get("key").value(), "second");

  ASSERT_TRUE(engine->del("key"));
  EXPECT_EQ(engine->get("key").error().code_, fr::core::status_code::not_found);
}

TEST_F(EngineTest, RecoversAcrossRestarts) {
  {
    auto engine = open();
    ASSERT_TRUE(engine);
    ASSERT_TRUE(engine->put("kept", "v1"));
    ASSERT_TRUE(engine->put("removed", "v1"));
    ASSERT_TRUE(engine->del("removed"));
  }
  {
    auto engine = open();
    ASSERT_TRUE(engine);
    EXPECT_EQ(engine->get("kept").value(), "v1");
    EXPECT_FALSE(engine->get("removed"));
    ASSERT_TRUE(engine->put("kept", "v2"));
  }

  auto engine = open();
  ASSERT_TRUE(engine);
  EXPECT_EQ(engine->get("kept").value(), "v2");
  EXPECT_FALSE(engine->get("removed"));
}

TEST_F(EngineTest, KeepsAllDataBeyondMemtableCapacity) {
  constexpr int kCount = 500;
  constexpr std::uint64_t kSmallCapacity = 1024;
  {
    auto engine = open(kSmallCapacity);
    ASSERT_TRUE(engine);
    for (int i = 0; i < kCount; i++) {
      ASSERT_TRUE(engine->put("key" + std::to_string(i), "value" + std::to_string(i))) << i;
    }
  }

  auto engine = open(kSmallCapacity);
  ASSERT_TRUE(engine);
  for (int i = 0; i < kCount; i++) {
    auto value = engine->get("key" + std::to_string(i));
    ASSERT_TRUE(value) << i;
    EXPECT_EQ(*value, "value" + std::to_string(i));
  }
}

}  // namespace
