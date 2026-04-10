#include "emulator/instruction.hpp"

#include <algorithm>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

#include "emulator/helpers.hpp"

std::ostream& operator<<(std::ostream& os, const Opcode& opcode) {
  switch (opcode) {
    case Opcode::R_TYPE:
      return os << "REGISTER";
    case Opcode::I_TYPE:
      return os << "IMMEDIATE";
    case Opcode::L_TYPE:
      return os << "LOAD";
    case Opcode::S_TYPE:
      return os << "STORE";
    case Opcode::B_TYPE:
      return os << "BRANCH";
    case Opcode::JAL:
      return os << "JAL";
    case Opcode::JALR:
      return os << "JALR";
    case Opcode::LUI:
      return os << "LUI";
    default:
      return os << "UNKNOWN";
  }
}

std::ostream& operator<<(std::ostream& os, const AluFunct& funct) {
  switch (funct) {
    case AluFunct::AND:
      return os << "AND";
    case AluFunct::OR:
      return os << "OR";
    case AluFunct::XOR:
      return os << "XOR";
    case AluFunct::SLL:
      return os << "SLL";
    case AluFunct::SRL:
      return os << "SRL";
    case AluFunct::SRA:
      return os << "SRA";
    case AluFunct::SLT:
      return os << "SLT";
    case AluFunct::ADD:
      return os << "ADD";
    case AluFunct::SUB:
      return os << "SUB";
    case AluFunct::ECALL:
      return os << "ECALL";
    default:
      return os << "UNKNOWN";
  }
}

std::ostream& operator<<(std::ostream& os, const BranchFunct& funct) {
  switch (funct) {
    case BranchFunct::BEQZ:
      return os << "BEQZ";
    case BranchFunct::BNEZ:
      return os << "BNEZ";
    case BranchFunct::BLTZ:
      return os << "BLTZ";
    case BranchFunct::BGEZ:
      return os << "BGEZ";
    default:
      return os << "UNKNOWN";
  }
}

std::ostream& operator<<(std::ostream& os, const RegisterId& id) {
  switch (id) {
    case RegisterId::x0:
      return os << "x0";
    case RegisterId::x1:
      return os << "x1";
    case RegisterId::x2:
      return os << "x2";
    case RegisterId::x3:
      return os << "x3";
    case RegisterId::x4:
      return os << "x4";
    case RegisterId::x5:
      return os << "x5";
    case RegisterId::x6:
      return os << "x6";
    case RegisterId::x7:
      return os << "x7";
    default:
      return os << "UNKNOWN";
  }
}

std::ostream& operator<<(std::ostream& os, const Instruction& ins) {
  std::vector<std::string> lines;

  {
    std::ostringstream oss;
    // NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
    oss << "Raw: ";
    insert_hex(oss, ins.raw, 4, true);
    oss << " 0b" << std::dec << std::bitset<16>(ins.raw);
    // NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
    lines.push_back(oss.str());
  }

  {
    std::ostringstream oss;
    oss << "Opcode: " << ins.opcode;
    lines.push_back(oss.str());
  }

  const auto append_reg =
      [&lines](const std::string& label,
               const std::variant<std::monostate, RegisterId>& reg) {
        std::ostringstream oss;
        oss << label;
        if (const auto* value = std::get_if<RegisterId>(&reg)) {
          oss << *value;
        } else {
          oss << "N/A";
        }
        lines.push_back(oss.str());
      };

  const auto append_funct =
      [&lines](
          const std::variant<std::monostate, AluFunct, BranchFunct>& funct) {
        std::ostringstream oss;
        oss << "Funct: ";
        if (const auto* alu_funct = std::get_if<AluFunct>(&funct)) {
          oss << *alu_funct;
        } else if (const auto* branch_funct =
                       std::get_if<BranchFunct>(&funct)) {
          oss << *branch_funct;
        } else {
          oss << "N/A";
        }
        lines.push_back(oss.str());
      };

  const auto append_imm = [&lines](const std::string& label,
                                   const uint16_t value) {
    std::ostringstream oss;
    oss << label << static_cast<int16_t>(value);
    lines.push_back(oss.str());
  };

  switch (ins.opcode) {
    case Opcode::R_TYPE:
      append_funct(ins.funct);
      append_reg("Rd: ", ins.dest);
      append_reg("Rs1: ", ins.src1);
      append_reg("Rs2: ", ins.src2);
      break;
    case Opcode::I_TYPE:
      append_funct(ins.funct);
      append_reg("Rs1: ", ins.src1);
      append_imm("Imm7: ", ins.imm);
      break;
    case Opcode::L_TYPE:
    case Opcode::JALR:
      append_reg("Rd: ", ins.dest);
      append_reg("Rs1: ", ins.src1);
      append_imm("Imm7: ", ins.imm);
      break;
    case Opcode::S_TYPE:
      append_reg("Rs1: ", ins.src1);
      append_reg("Rs2: ", ins.src2);
      append_imm("Imm7: ", ins.imm);
      break;
    case Opcode::B_TYPE:
      append_funct(ins.funct);
      append_reg("Rs1: ", ins.src1);
      append_imm("Imm8: ", ins.imm);
      break;
    case Opcode::JAL:
    case Opcode::LUI:
      append_reg("Rd: ", ins.dest);
      append_imm("Imm10: ", ins.imm);
      break;
    default:
      break;
  }

  // Calculate the maximum line length for proper padding
  size_t max_length = 0;
  for (const auto& line : lines) {
    max_length = std::max(line.size(), max_length);
  }

  // Top border
  os << "+" << std::string(max_length + 2, '-') << "+\n";

  // CPU state content with left/right padding
  for (const auto& line : lines) {
    os << "| " << line << std::string(max_length - line.size(), ' ') << " |\n";
  }

  // Bottom border
  os << "+" << std::string(max_length + 2, '-') << "+";

  return os;
}
