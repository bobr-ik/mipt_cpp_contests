#include <concepts>
#include <functional>
#include <iostream>
#include <ostream>
#include <string>
#include <unordered_map>
#include <vector>


// шаблон не долженкомпилироваться для Journal<std::vector<int>, int>, тк вектор нельзя вывести. 
// Из допов добавил специализацию для строк, чтобыони в кавычках выводились


class LabError : public std::exception {
 protected:
  std::string message;

 public:
  explicit LabError(const std::string& msg) : message(msg) {}

  const char* what() const noexcept override { return message.c_str(); }
};

class ParseError : public LabError {
 public:
  explicit ParseError(const std::string& more_info) : LabError("Parse error: " + more_info){};
};

class RangeError : public LabError {
 public:
  explicit RangeError(const std::string& more_info) : LabError("Range error: " + more_info){};
};

class StateError : public LabError {
 public:
  explicit StateError(const std::string& more_info) : LabError("State error: " + more_info){};
};

class ValueError : public LabError {
 public:
  explicit ValueError(const std::string& more_info) : LabError("Value error: " + more_info){};
};

class Terminate : public LabError {
 public:
  explicit Terminate() : LabError(""){};
};

template <typename T1, typename T2>
concept PrintablePair = requires(std::ostream& os, const T1& a, const T2& b) {
  { os << a } -> std::same_as<std::ostream&>;
  { os << b } -> std::same_as<std::ostream&>;
};

template <typename T1, typename T2>
concept ComparablePair = requires(const T1& a1, const T1& a2, const T2& b1, const T2& b2) {
  { a1 == a2 } -> std::convertible_to<bool>;
  { b1 == b2 } -> std::convertible_to<bool>;
};

template <typename T1, typename T2>
  requires PrintablePair<T1, T2> && ComparablePair<T1, T2>
class Pair {
 public:
  T1 first;
  T2 second;

  Pair(T1 first, T2 second) : first(std::move(first)), second(std::move(second)) {}

  bool operator==(const Pair& other) const {
    return (first == other.first) && (second == other.second);
  }

  friend std::ostream& operator<<(std::ostream& os, const Pair& pair) {
    os << '(' << pair.first << ", " << pair.second << ')';
    return os;
  }
};

template <>
class Pair<std::string, std::string> {
 public:
  std::string first;
  std::string second;

  Pair(std::string first, std::string second) : first(std::move(first)), second(std::move(second)) {}

  bool operator==(const Pair& other) const {
    return first == other.first && second == other.second;
  }

  friend std::ostream& operator<<(std::ostream& os, const Pair& p) {
    return os << '"' << p.first << ", " << p.second << '"';
  }
};


struct Cmd {
  std::string cmd;
  std::vector<std::string> args;
};

template <typename T1, typename T2>
  requires PrintablePair<T1, T2> && ComparablePair<T1, T2>
class Journal {
 private:
  std::vector<Pair<T1, T2>> journal;

 public:
  void Put(Pair<T1, T2> pair) { journal.push_back(pair); }
  void Print() {
    for (const Pair<T1, T2>& pair : journal) {
      std::cout << pair << ' ';
    }
    std::cout << '\n';
  }
  const Pair<T1, T2>& FindFirst(T1 first) const {
    for (const Pair<T1, T2>& pair : journal) {
      if (pair.first == first) {
        return pair;
      }
    }
    throw ValueError("No elem with such id");
  }
  bool IsEq(int i, int j) {
    if (i >= journal.size() || i < 0 || j >= journal.size() || j < 0) {
      throw RangeError("No such elems");
    }
    return journal[i] == journal[j];
  }
};

class CmdReader {
 private:
  std::unordered_map<std::string, std::function<void(std::vector<std::string>&)>> commands;
  Journal<std::string, int>& rooms;
  Journal<int, std::string>& cources;

  Cmd ParseLine(const std::string& line) {
    std::string curr_line{};
    Cmd ans{"None", std::vector<std::string>(0, "")};
    int words_counter{};
    for (const auto& elem : line) {
      if (elem != ' ') {
        curr_line += elem;
      } else {
        if (words_counter == 0) {
          ans.cmd = curr_line;
        } else {
          ans.args.push_back(curr_line);
        }
        curr_line = "";
        ++words_counter;
      }
    }
    if (!curr_line.empty()) {
      if (words_counter > 0) {
        ans.args.push_back(curr_line);
      } else {
        ans.cmd = curr_line;
      }
    }

    return ans;
  }

 public:
  CmdReader(Journal<std::string, int>& rooms, Journal<int, std::string>& cources)
      : rooms(rooms), cources(cources) {
    commands["quit"] = [](std::vector<std::string>& args) {
      if (args.size() != 0) {
        throw ParseError("Invalid amount of args. 0 Args expected");
      }
      throw Terminate();
    };
    commands["put"] = [this](std::vector<std::string>& args) {
      if (args.size() != 3) {
        throw ParseError("Invalid amount of args. 3 Args expected");
      }
      try {
        if (args[0] == "room") {
          this->rooms.Put(Pair<std::string, int>(args[1], std::stoi(args[2])));
        } else if (args[0] == "cource") {
          this->cources.Put(Pair<int, std::string>(std::stoi(args[1]), args[2]));
        } else {
          throw ValueError("Invalid collection");
        }
      } catch (std::invalid_argument) {
        throw ParseError("Invalid arguments. int, int expected");
      }
    };

    commands["print"] = [this](std::vector<std::string>& args) {
      if (args.size() != 1) {
        throw ParseError("Invalid amount of args. 1 Arg expected");
      }
      if (args[0] == "room") {
        this->rooms.Print();
      } else if (args[0] == "cource") {
        this->cources.Print();
      } else {
        throw ValueError("Invalid collection");
      }
    };

    commands["eq"] = [this](std::vector<std::string>& args) {
      if (args.size() != 3) {
        throw ParseError("Invalid amount of args. 3 Args expected");
      }
      try {
        bool res;
        if (args[0] == "room") {
          res = this->rooms.IsEq(std::stoi(args[1]), std::stoi(args[2]));
        } else if (args[0] == "cource") {
          res = this->cources.IsEq(std::stoi(args[1]), std::stoi(args[2]));
        } else {
          throw ValueError("Invalid collection");
        }
        if (res == true) {
          std::cout << "equal\n";
        } else {
          std::cout << "not equal\n";
        }
      } catch (std::invalid_argument) {
        throw ParseError("Invalid arguments. int, int expected");
      }
    };

    commands["find"] = [this](std::vector<std::string>& args) {
      if (args.size() != 2) {
        throw ParseError("Invalid amount of args. 2 Args expected");
      }
      try {
        bool res;
        if (args[0] == "room") {
          std::cout << this->rooms.FindFirst(args[1]) << '\n';
        } else if (args[0] == "cource") {
          std::cout << this->cources.FindFirst(std::stoi(args[1])) << '\n';
        } else {
          throw ValueError("Invalid collection");
        }
      } catch (std::invalid_argument) {
        throw ParseError("Invalid arguments. int, int expected");
      }
    };
  }

  void ReadCmd() {
    std::string line{};
    std::getline(std::cin, line);
    Cmd cur_cmd = ParseLine(line);
    if (cur_cmd.cmd == "None") {
      return;
    }
    if (commands.find(cur_cmd.cmd) == commands.end()) {
      throw ParseError("Unknown cmd '" + cur_cmd.cmd + "'");
    }
    commands[cur_cmd.cmd](cur_cmd.args);
  }
};

int main() {
  Journal<std::string, int> rooms;
  Journal<int, std::string> cources;
  CmdReader cmd_reader{rooms, cources};
  while (true) {
    try {
      cmd_reader.ReadCmd();
    } catch (const Terminate) {
      break;
    } catch (const LabError& e) {
      std::cout << "error: " << e.what() << '\n';
    }
  }

  return 0;
}