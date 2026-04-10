#include "emulator/memory.hpp"

#include "gtest/gtest.h"

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

TEST(MemoryReadWriteTest, ReadWriteByte) {
  Memory memory{};
  memory.WriteByte(1024, 25);
  EXPECT_EQ(memory.ReadByte(1024), 25);
}

TEST(MemoryReadWriteTest, ReadWriteWord) {
  Memory memory{};
  memory.WriteWord(1024, 512);
  EXPECT_EQ(memory.ReadWord(1024), 512);
}

// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
