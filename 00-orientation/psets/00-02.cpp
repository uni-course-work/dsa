// First check — see README.md#problem-00-02 for the problem statement.
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

std::int64_t add(std::int64_t left, std::int64_t right) { return left + right; }
int main(int argc, char ** /*argv*/) {
  std::string line;
  std::vector<std::string> nums;
  std::getline(std::cin, line);
  std::istringstream iss(line);
  
  std::string input;
  while (iss >> input) {
    nums.push_back(input);
  }
  if (nums.size() != 2) {
    std::cerr << "Error: Invalid no of inputs\n";
    return 2;
  }
  try {
    std::cout << add(std::stoll(nums[0]), std::stoll(nums[1])) << '\n';
    return 0;
  } catch (...) {
    std::cerr << "Invalid long long integers\n";
    return 3;
  }
  return 0;
}
