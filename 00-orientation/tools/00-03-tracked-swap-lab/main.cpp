// Tracked swap lab — see the problem statement in README.md#problem-00-03.
#include "../../../harness/tracked.hpp"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

int main() {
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
    dsa_test::Tracked first{std::stoi(nums[0])};
    dsa_test::Tracked second{std::stoi(nums[1])};
    first.reset_counts();
    second.reset_counts();
    std::swap(first, second);
    auto first_counts = first.counts;
    auto second_counts = second.counts;
    std::cout << "first=" << first.value << '\n'
              << "second=" << second.value << '\n'
              << "copy-constructions=" << first_counts.copied << '\n'
              << "move-constructions=" << first_counts.moved << '\n'
              << "copy-assignments=" << second_counts.copy_assigned << '\n'
              << "move-assignments=" << second_counts.move_assigned << '\n';
    return 0;
  } catch (...) {
    std::cerr << "Invalid integers\n";
    return 2;
  }
  return 0;
}
