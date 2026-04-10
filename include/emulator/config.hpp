#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>

struct Config {
  std::string program_file_path;

  void Validate() const;

 private:
  static void ValidateProgramFile(const std::string& file_path);
};

#endif
