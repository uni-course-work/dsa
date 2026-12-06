// Toolchain doctor — see the problem statement in README.md#problem-00-01.
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

namespace fs = std::filesystem;

int main(int argc, char** /*argv*/) {
  if (argc > 1) {
    std::cerr << "Error: unexpected arguments\n";
    return 1;
  }

  const char *env_var = std::getenv("CXX");
  std::string compiler = env_var ? env_var : "";
  if (compiler.find_first_not_of(" \t\r\n") == std::string::npos) {
    compiler = "c++";
  }
  struct TempDir {
    fs::path path;
    TempDir() {
      path = fs::temp_directory_path() /
             ("cxx20_probe_" + std::to_string(getpid()));
      fs::create_directories(path);
    }
    ~TempDir() {
      std::error_code ec;
      fs::remove_all(path, ec);
    }
  };

  TempDir tmp;
  fs::path src_path = tmp.path / "probe.cpp";
  fs::path out_path = tmp.path / "probe";

  std::ofstream out(src_path);
  out << "#include <compare>\n"
         "#include <version>\n"
         "#if !defined(__cplusplus) || __cplusplus < 202002L\n"
         "#error Not C++20\n"
         "#endif\n"
         "int main() { auto x = 1 <=> 2; return 0; }\n";
  out.close();

  std::string cmd = compiler + " -std=c++20 \"" + src_path.string() +
                    "\" -o \"" + out_path.string() + "\" >/dev/null 2>&1";

  int status = std::system(cmd.c_str());
  if (status == -1 || !WIFEXITED(status)) {
    std::cerr << "Error: failed to execute shell\n";
    return 1;
  }

  int code = WEXITSTATUS(status);
  if (code == 0) {
    std::cout << "C++20: available\n";
    return 0;
  } else if (code == 126 || code == 127) {
    std::cerr << "Error: compiler not found or unlaunchable\n";
    return 1;
  } else {
    std::cout << "C++20: unavailable\n";
    return 0;
  }
}
