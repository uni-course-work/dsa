#include "benchmark.hpp"
#include <dsa/01-07-shared_ptr.hpp>
#include <dsa/01-07-weak_ptr.hpp>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
struct Payload {
  int value;
  explicit Payload(int value) : value(value) {}
};

template <typename Shared, typename Weak, typename Factory>
std::uint64_t ownership_workload(const std::string& label,
                                std::size_t fanout, std::size_t rounds,
                                Factory factory) {
  std::uint64_t checksum = 0;
  dsa_harness::benchmark(label, fanout * rounds * 3, [&] {
    for (std::size_t round = 0; round < rounds; ++round) {
      Shared owner = factory(static_cast<int>(round));
      std::vector<Shared> copies;
      std::vector<Weak> observers;
      copies.reserve(fanout);
      observers.reserve(fanout);

      for (std::size_t i = 0; i < fanout; ++i) {
        copies.push_back(owner);
        observers.emplace_back(owner);
      }
      for (const auto& observer : observers) {
        auto locked = observer.lock();
        if (!locked) {
          throw std::runtime_error("weak lock expired before owner reset");
        }
        checksum += static_cast<std::uint64_t>(locked->value);
      }

      copies.clear();
      owner.reset();
      for (const auto& observer : observers) {
        if (!observer.expired()) {
          throw std::runtime_error("weak observer survived the last owner");
        }
        checksum += observer.use_count();
      }
    }
  });
  return checksum;
}
} // namespace

int main() {
  auto custom_factory = [](int value) { return dsa::make_shared<Payload>(value); };
  auto standard_factory = [](int value) {
    return std::make_shared<Payload>(value);
  };

  bool matches = true;
  auto custom = ownership_workload<dsa::shared_ptr<Payload>,
                                   dsa::weak_ptr<Payload>>(
      "dsa shared/weak; fanout=32", 32, 2'000, custom_factory);
  auto standard = ownership_workload<std::shared_ptr<Payload>,
                                     std::weak_ptr<Payload>>(
      "std shared/weak; fanout=32", 32, 2'000, standard_factory);
  matches &= dsa_harness::check_equal("shared/weak light fanout", custom,
                                      standard);

  custom = ownership_workload<dsa::shared_ptr<Payload>,
                              dsa::weak_ptr<Payload>>(
      "dsa shared/weak; fanout=1024", 1'024, 100, custom_factory);
  standard = ownership_workload<std::shared_ptr<Payload>,
                                std::weak_ptr<Payload>>(
      "std shared/weak; fanout=1024", 1'024, 100, standard_factory);
  matches &= dsa_harness::check_equal("shared/weak high fanout", custom,
                                      standard);
  return matches ? 0 : 1;
}
