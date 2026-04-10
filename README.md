# 16-Bit CPU Emulator

![16-bit CPU Emulator](./16-bit-cpu-emulator.svg)

Emulator for a custom-designed 16-bit CPU ISA.

Built with C++23. Utilizes GTest for unit testing, cxxopts for the CLI, and spdlog for logging.

## About

This project features a custom-designed 16-bit RISC ISA (~25 instructions), with defined opcode encodings, conditional/unconditional branching semantics, and a flat 64 KiB memory model capable of running 32,000+ instructions. It includes a C++ emulator built around a fetch-decode-execute pipeline with execution tracing and CPU state dumps, enabling users to write, run, and debug programs directly in raw machine code.

For the complete ISA specification, see [ISA_SPEC.pdf](./ISA_SPEC.pdf).

## Setup

### Prerequisites

- Clang 17+
- CMake 3.21+
- Ninja

### Build

Windows:

```bash
cmake --preset windows-clang-release
cmake --build --preset windows-clang-release
```

Unix-like (Linux/macOS):

```bash
cmake --preset unixlike-clang-release
cmake --build --preset unixlike-clang-release
```

## Usage

Run the emulator with the following command:

```bash
emulator [OPTIONS]
```

Options:

```text
  -f, --file [PATH]                         Set program file path
  -c, --console-level [LOG LEVEL]           Configure console log level [debug, info, warn, error, off] (default: info)
  -l, --file-level [LOG LEVEL]              Configure file log level [debug, info, warn, error, off] (default: debug)
  --version                                 Print version information
  --help                                    Print usage information
```

Examples:

The following command runs the sample program with info logging to the console:

```bash
emulator -f sample_program.bin -c info
```

For an explanation of the sample program, see [SAMPLE_PROGRAM.md](./SAMPLE_PROGRAM.md).

## License

This project is licensed under the MIT License.
