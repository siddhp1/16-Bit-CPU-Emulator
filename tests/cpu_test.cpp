#include "emulator/cpu.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <tuple>
#include <variant>

#include "emulator/instruction.hpp"
#include "emulator/memory.hpp"
#include "gtest/gtest.h"

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers,hicpp-signed-bitwise)

namespace {

uint16_t EncodeRType(AluFunct funct, RegisterId src2, RegisterId src1,
                     RegisterId dest) {
  return (static_cast<uint16_t>(funct) << 12U) |
         (static_cast<uint16_t>(src2) << 9U) |
         (static_cast<uint16_t>(src1) << 6U) |
         (static_cast<uint16_t>(dest) << 3U) |
         static_cast<uint16_t>(Opcode::R_TYPE);
}

uint16_t EncodeIType(AluFunct funct, RegisterId src1, uint16_t imm7) {
  return ((imm7 & 0x7FU) << 9U) | (static_cast<uint16_t>(funct) << 6U) |
         (static_cast<uint16_t>(src1) << 3U) |
         static_cast<uint16_t>(Opcode::I_TYPE);
}

uint16_t EncodeLType(Opcode opcode, RegisterId src1, RegisterId dest,
                     uint16_t imm7) {
  return ((imm7 & 0x7FU) << 9U) | (static_cast<uint16_t>(src1) << 6U) |
         (static_cast<uint16_t>(dest) << 3U) | static_cast<uint16_t>(opcode);
}

uint16_t EncodeSType(RegisterId src1, RegisterId src2, uint16_t imm7) {
  return ((imm7 & 0x7FU) << 9U) | (static_cast<uint16_t>(src1) << 6U) |
         (static_cast<uint16_t>(src2) << 3U) |
         static_cast<uint16_t>(Opcode::S_TYPE);
}

uint16_t EncodeBType(BranchFunct funct, RegisterId src1, uint16_t imm8) {
  return ((imm8 & 0xFFU) << 8U) | (static_cast<uint16_t>(funct) << 6U) |
         (static_cast<uint16_t>(src1) << 3U) |
         static_cast<uint16_t>(Opcode::B_TYPE);
}

uint16_t EncodeJType(Opcode opcode, RegisterId dest, uint16_t imm10) {
  return ((imm10 & 0x3FFU) << 6U) | (static_cast<uint16_t>(dest) << 3U) |
         static_cast<uint16_t>(opcode);
}

}  // namespace

TEST(CpuDecodeTest, DecodesAllOpcodeFormats) {
  {
    const uint16_t raw = EncodeRType(AluFunct::SUB, RegisterId::x3,
                                     RegisterId::x2, RegisterId::x1);
    const Instruction instruction = Cpu{{}, raw, 0, false}.Decode();
    EXPECT_EQ(instruction.opcode, Opcode::R_TYPE);
    EXPECT_EQ(std::get<AluFunct>(instruction.funct), AluFunct::SUB);
    EXPECT_EQ(std::get<RegisterId>(instruction.src1), RegisterId::x2);
    EXPECT_EQ(std::get<RegisterId>(instruction.src2), RegisterId::x3);
    EXPECT_EQ(std::get<RegisterId>(instruction.dest), RegisterId::x1);
  }

  {
    const uint16_t raw = EncodeIType(AluFunct::ADD, RegisterId::x4, 0x7FU);
    const Instruction instruction = Cpu{{}, raw, 0, false}.Decode();
    EXPECT_EQ(instruction.opcode, Opcode::I_TYPE);
    EXPECT_EQ(std::get<AluFunct>(instruction.funct), AluFunct::ADD);
    EXPECT_EQ(std::get<RegisterId>(instruction.src1), RegisterId::x4);
    EXPECT_EQ(static_cast<int16_t>(instruction.imm), -1);
  }

  {
    const uint16_t raw =
        EncodeLType(Opcode::L_TYPE, RegisterId::x2, RegisterId::x5, 0x40);
    const Instruction instruction = Cpu{{}, raw, 0, false}.Decode();
    EXPECT_EQ(instruction.opcode, Opcode::L_TYPE);
    EXPECT_EQ(std::get<RegisterId>(instruction.src1), RegisterId::x2);
    EXPECT_EQ(std::get<RegisterId>(instruction.dest), RegisterId::x5);
    EXPECT_EQ(static_cast<int16_t>(instruction.imm), -64);
  }

  {
    const uint16_t raw = EncodeSType(RegisterId::x6, RegisterId::x1, 0x3F);
    const Instruction instruction = Cpu{{}, raw, 0, false}.Decode();
    EXPECT_EQ(instruction.opcode, Opcode::S_TYPE);
    EXPECT_EQ(std::get<RegisterId>(instruction.src1), RegisterId::x6);
    EXPECT_EQ(std::get<RegisterId>(instruction.src2), RegisterId::x1);
    EXPECT_EQ(instruction.imm, 63);
  }

  {
    const uint16_t raw = EncodeBType(BranchFunct::BLTZ, RegisterId::x7, 0x80);
    const Instruction instruction = Cpu{{}, raw, 0, false}.Decode();
    EXPECT_EQ(instruction.opcode, Opcode::B_TYPE);
    EXPECT_EQ(std::get<BranchFunct>(instruction.funct), BranchFunct::BLTZ);
    EXPECT_EQ(std::get<RegisterId>(instruction.src1), RegisterId::x7);
    EXPECT_EQ(static_cast<int16_t>(instruction.imm), -128);
  }

  {
    const uint16_t raw = EncodeJType(Opcode::JAL, RegisterId::x3, 0x3FF);
    const Instruction instruction = Cpu{{}, raw, 0, false}.Decode();
    EXPECT_EQ(instruction.opcode, Opcode::JAL);
    EXPECT_EQ(std::get<RegisterId>(instruction.dest), RegisterId::x3);
    EXPECT_EQ(static_cast<int16_t>(instruction.imm), -1);
  }

  {
    const uint16_t raw =
        EncodeLType(Opcode::JALR, RegisterId::x1, RegisterId::x0, 0x7E);
    const Instruction instruction = Cpu{{}, raw, 0, false}.Decode();
    EXPECT_EQ(instruction.opcode, Opcode::JALR);
    EXPECT_EQ(std::get<RegisterId>(instruction.src1), RegisterId::x1);
    EXPECT_EQ(std::get<RegisterId>(instruction.dest), RegisterId::x0);
    EXPECT_EQ(static_cast<int16_t>(instruction.imm), -2);
  }

  {
    const uint16_t raw = EncodeJType(Opcode::LUI, RegisterId::x2, 0x155);
    const Instruction instruction = Cpu{{}, raw, 0, false}.Decode();
    EXPECT_EQ(instruction.opcode, Opcode::LUI);
    EXPECT_EQ(std::get<RegisterId>(instruction.dest), RegisterId::x2);
    EXPECT_EQ(instruction.imm, 0x155);
  }
}

class CpuExecuteRTypeTest
    : public ::testing::TestWithParam<
          std::tuple<AluFunct, uint16_t, uint16_t, uint16_t>> {};

TEST_P(CpuExecuteRTypeTest, ExecutesAllRTypeAluFunctions) {
  const auto& [funct, lhs, rhs, expected] = GetParam();
  std::array<uint16_t, 8> regs{};
  regs[static_cast<std::size_t>(RegisterId::x1)] = lhs;
  regs[static_cast<std::size_t>(RegisterId::x2)] = rhs;

  Cpu cpu{regs, 0, 0, false};
  Memory memory{};

  const Instruction instruction{.opcode = Opcode::R_TYPE,
                                .funct = funct,
                                .src1 = RegisterId::x1,
                                .src2 = RegisterId::x2,
                                .dest = RegisterId::x3,
                                .imm = 0,
                                .raw = 0};
  cpu.Execute(instruction, memory);

  EXPECT_EQ(cpu.GetRegister(RegisterId::x3), expected);
}

INSTANTIATE_TEST_SUITE_P(
    AllAluFuncts, CpuExecuteRTypeTest,
    ::testing::Values(std::make_tuple(AluFunct::AND, 0x00F0, 0x0FF0, 0x00F0),
                      std::make_tuple(AluFunct::OR, 0x00F0, 0x0F00, 0x0FF0),
                      std::make_tuple(AluFunct::XOR, 0xAAAA, 0x0FF0, 0xA55A),
                      std::make_tuple(AluFunct::SLL, 0x0001, 0x0004, 0x0010),
                      std::make_tuple(AluFunct::SRL, 0x8000, 0x0001, 0x4000),
                      std::make_tuple(AluFunct::SRA, 0x8000, 0x0001, 0xC000),
                      std::make_tuple(AluFunct::SLT, 0xFFFF, 0x0000, 0x0001),
                      std::make_tuple(AluFunct::ADD, 0x0002, 0x0003, 0x0005),
                      std::make_tuple(AluFunct::SUB, 0x0002, 0x0003, 0xFFFF)));

TEST(CpuExecuteTest, ITypeAndEcall) {
  std::array<uint16_t, 8> regs{};
  regs[static_cast<std::size_t>(RegisterId::x4)] = 10;

  Cpu cpu{regs, 0, 0, false};
  Memory memory{};

  cpu.Execute(Instruction{.opcode = Opcode::I_TYPE,
                          .funct = AluFunct::ADD,
                          .src1 = RegisterId::x4,
                          .src2 = std::monostate{},
                          .dest = std::monostate{},
                          .imm = static_cast<uint16_t>(-3),
                          .raw = 0},
              memory);
  EXPECT_EQ(cpu.GetRegister(RegisterId::x4), 7);

  cpu.Execute(Instruction{.opcode = Opcode::I_TYPE,
                          .funct = AluFunct::ECALL,
                          .src1 = RegisterId::x0,
                          .src2 = std::monostate{},
                          .dest = std::monostate{},
                          .imm = 0,
                          .raw = 0},
              memory);
  EXPECT_TRUE(cpu.GetHalted());
}

TEST(CpuExecuteTest, LoadStoreLui) {
  std::array<uint16_t, 8> regs{};
  regs[static_cast<std::size_t>(RegisterId::x1)] = 100;

  Cpu cpu{regs, 0, 40, false};
  Memory memory{};

  memory.WriteWord(92, 0xBEEF);
  cpu.Execute(Instruction{.opcode = Opcode::L_TYPE,
                          .funct = std::monostate{},
                          .src1 = RegisterId::x1,
                          .src2 = std::monostate{},
                          .dest = RegisterId::x2,
                          .imm = static_cast<uint16_t>(-8),
                          .raw = 0},
              memory);
  EXPECT_EQ(cpu.GetRegister(RegisterId::x2), 0xBEEF);

  cpu.Execute(Instruction{.opcode = Opcode::S_TYPE,
                          .funct = std::monostate{},
                          .src1 = RegisterId::x1,
                          .src2 = RegisterId::x2,
                          .dest = std::monostate{},
                          .imm = 6,
                          .raw = 0},
              memory);
  EXPECT_EQ(memory.ReadWord(106), 0xBEEF);

  cpu.Execute(Instruction{.opcode = Opcode::LUI,
                          .funct = std::monostate{},
                          .src1 = std::monostate{},
                          .src2 = std::monostate{},
                          .dest = RegisterId::x3,
                          .imm = 0x0123,
                          .raw = 0},
              memory);
  EXPECT_EQ(cpu.GetRegister(RegisterId::x3),
            static_cast<uint16_t>(0x0123 << 6U));
}

TEST(CpuExecuteTest, Jal) {
  std::array<uint16_t, 8> regs{};
  regs[static_cast<std::size_t>(RegisterId::x1)] = 100;

  Cpu cpu{regs, 0, 40, false};
  Memory memory{};

  cpu.Execute(Instruction{.opcode = Opcode::JAL,
                          .funct = std::monostate{},
                          .src1 = std::monostate{},
                          .src2 = std::monostate{},
                          .dest = RegisterId::x5,
                          .imm = 4,
                          .raw = 0},
              memory);
  EXPECT_EQ(cpu.GetRegister(RegisterId::x5), 42);
  EXPECT_EQ(cpu.GetPc(), 48);
}

TEST(CpuExecuteTest, Jalr) {
  std::array<uint16_t, 8> regs{};
  regs[static_cast<std::size_t>(RegisterId::x1)] = 100;

  Cpu cpu{regs, 0, 40, false};
  Memory memory{};

  cpu.Execute(Instruction{.opcode = Opcode::JALR,
                          .funct = std::monostate{},
                          .src1 = RegisterId::x1,
                          .src2 = std::monostate{},
                          .dest = RegisterId::x6,
                          .imm = 3,
                          .raw = 0},
              memory);
  EXPECT_EQ(cpu.GetRegister(RegisterId::x6), 42);
  EXPECT_EQ(cpu.GetPc(), 103);
}

class CpuExecuteBranchTest
    : public ::testing::TestWithParam<std::tuple<BranchFunct, uint16_t, bool>> {
};

TEST_P(CpuExecuteBranchTest, ExecutesAllBranchFunctions) {
  const auto& [funct, reg_value, should_branch] = GetParam();

  std::array<uint16_t, 8> regs{};
  regs[static_cast<std::size_t>(RegisterId::x2)] = reg_value;

  Cpu cpu{regs, 0, 100, false};
  Memory memory{};

  cpu.Execute(Instruction{.opcode = Opcode::B_TYPE,
                          .funct = funct,
                          .src1 = RegisterId::x2,
                          .src2 = std::monostate{},
                          .dest = std::monostate{},
                          .imm = 12,
                          .raw = 0},
              memory);

  EXPECT_EQ(cpu.GetPc(), should_branch ? 124 : 102);
}

INSTANTIATE_TEST_SUITE_P(
    AllBranchFuncts, CpuExecuteBranchTest,
    ::testing::Values(std::make_tuple(BranchFunct::BEQZ, 0, true),
                      std::make_tuple(BranchFunct::BNEZ, 0, false),
                      std::make_tuple(BranchFunct::BLTZ, 0xFFFF, true),
                      std::make_tuple(BranchFunct::BGEZ, 0x0001, true)));

TEST(CpuFetchTest, FetchInstructionAndHaltsAtEndOfMemory) {
  Cpu cpu;
  Memory memory{};

  memory.WriteByte(0, 0x7F);
  memory.WriteByte(1, 0x9F);
  cpu.Fetch(memory);

  EXPECT_EQ(cpu.GetIr(), 0x9F7F);
  EXPECT_EQ(cpu.GetPc(), 0);
  EXPECT_FALSE(cpu.GetHalted());

  Cpu near_end_cpu{{}, 0, static_cast<uint16_t>(MEM_SIZE - 2), false};
  near_end_cpu.Fetch(memory);
  EXPECT_TRUE(near_end_cpu.GetHalted());
}

// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers,hicpp-signed-bitwise)
