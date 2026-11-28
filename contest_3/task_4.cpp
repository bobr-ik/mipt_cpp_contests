#include <algorithm>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

// Добавил операцию filter_last_course которая оставляет только студентов с того же курса, что и
// студент, добавивший последнюю заявку

struct Request {
  int id;
  int course;
  int priority;

  friend std::ostream& operator<<(std::ostream& os, const Request& request) {
    return os << request.id << ':' << request.course << ':' << request.priority;
  }
};

class IsCourse {
 private:
  int course_;

 public:
  explicit IsCourse(int course) : course_(course) {}

  bool operator()(const Request& request) const { return request.course == course_; }
};

void filter(std::vector<Request>& requests, std::function<bool(const Request&)> predicate) {
  std::vector<Request> new_requests{};
  for (const auto& request : requests) {
    if (predicate(request)) {
      new_requests.push_back(request);
    }
  }
  requests = std::move(new_requests);
}

int main() {
  std::vector<Request> requests;
  int last_course = -1;
  while (true) {
    std::string cmd{};
    std::cin >> cmd;

    if (cmd == "add") {
      int id{};
      int course{};
      int priority{};
      std::cin >> id >> course >> priority;

      if (course < 0) {
        std::cout << "Course has to be >= 0\n";
        continue;
      }
      last_course = course;
      requests.emplace_back(id, course, priority);
    } else if (cmd == "print") {
      if (requests.empty()) {
        std::cout << "(empty)\n";
        continue;
      }
      for (const Request& request : requests) {
        std::cout << request << ' ';
      }
      std::cout << '\n';
    } else if (cmd == "filter_course") {
      int course{};
      std::cin >> course;

      filter(requests, IsCourse{course});
    } else if (cmd == "sort_priority") {
      std::sort(requests.begin(), requests.end(), [](const Request& req1, const Request& req2) {
        return req1.priority > req2.priority;
      });
    } else if (cmd == "filter_last_course") {
      if (last_course == -1) {
        std::cout << "No courses added\n";
        continue;
      }
      filter(requests, [last_course](const Request& req) { return req.course == last_course; });
    } else if (cmd == "quit") {
      break;
    } else {
      std::cout << "error\n";
      continue;
    }
  }
  return 0;
}