#ifndef INSTRUCTION_HPP
#define INSTRUCTION_HPP

#include <cstdint>
#include <iostream>
#include <variant>

enum class Opcode : uint8_t {
  R_TYPE = 0b000,
  I_TYPE = 0b001,
  L_TYPE = 0b010,
  S_TYPE = 0b011,
  B_TYPE = 0b100,
  JAL = 0b101,
  JALR = 0b110,
  LUI = 0b111,
};

enum class AluFunct : uint16_t {
  AND = 0b0000,
  OR = 0b0001,
  XOR = 0b0010,
  SLL = 0b0011,
  SRL = 0b0100,
  SRA = 0b0101,
  SLT = 0b0110,
  ADD = 0b0111,
  SUB = 0b1000,
  ECALL = 0b1111,  // Not an ALU function, but placed here for readability
};

enum class BranchFunct : uint8_t {
  BEQZ = 0b00,
  BNEZ = 0b01,
  BLTZ = 0b10,
  BGEZ = 0b11,
};

enum class RegisterId : uint8_t {
  x0 = 0b000,
  x1 = 0b001,
  x2 = 0b010,
  x3 = 0b011,
  x4 = 0b100,
  x5 = 0b101,
  x6 = 0b110,
  x7 = 0b111,
};

struct Instruction {
  Opcode opcode;

  std::variant<std::monostate, AluFunct, BranchFunct> funct;

  std::variant<std::monostate, RegisterId> src1;
  std::variant<std::monostate, RegisterId> src2;
  std::variant<std::monostate, RegisterId> dest;

  uint16_t imm;
  uint16_t raw;
};

std::ostream& operator<<(std::ostream& os, const RegisterId& id);
std::ostream& operator<<(std::ostream& os, const Instruction& ins);

#endif
