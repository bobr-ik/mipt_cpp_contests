#include <exception>
#include <iostream>
#include <string>

class RAIIGuard {
 private:
  bool acquired_;
  std::string name_;
  static int total_acquired_num_;

 public:
  RAIIGuard(std::string name) : acquired_(true), name_(name) {
    ++total_acquired_num_;
    std::cout << "acquired " << name << '\n';
  }
  ~RAIIGuard() {
    --total_acquired_num_;
    acquired_ = false;
    std::cout << "released " << name_ << '\n';
    name_.clear();
  }

  RAIIGuard(const RAIIGuard&) = delete;
  RAIIGuard& operator=(const RAIIGuard&) = delete;

  RAIIGuard(RAIIGuard&&) = delete;
  RAIIGuard& operator=(RAIIGuard&&) = delete;

  void use() { std::cout << "using " << name_ << '\n'; }

  void rename(std::string name) {
    std::cout << "renaming " << name_ << " to " << name << '\n';
    name_ = name;
  }

  static void CheckIsFree() {
    if (total_acquired_num_ == 0) {
      std::cout << "free\n";
      return;
    }
    std::cout << "busy\n";
  }
};

int RAIIGuard::total_acquired_num_ = 0;

int main() {
  {
    RAIIGuard chelik_1{"CHELIK_1"};
    chelik_1.use();
  }

  RAIIGuard::CheckIsFree();

  try {
    RAIIGuard chelik_2{"CHELIK_2"};
    chelik_2.use();
    throw std::runtime_error("simulated failure");
  } catch (const std::exception& e) {
    std::cout << e.what() << '\n';
  }
  RAIIGuard::CheckIsFree();

  {
    RAIIGuard chelik_3{"CHELIK_3"};
    chelik_3.use();
    chelik_3.rename("CHELIK_3_RENAMED");
    chelik_3.use();
  }

  RAIIGuard::CheckIsFree();

  return 0;
}
