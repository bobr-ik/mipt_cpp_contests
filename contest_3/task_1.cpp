#include <exception>
#include <functional>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>


// Добавленная ф-ция - ф-ция change <int id> <int new_score> Меняет значение score у уже
// существующей работы с айди id. Важно, что undo не отменяет действия change, а удаляет последнюю запись.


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

struct Cmd {
  std::string cmd;
  std::vector<std::string> args;
};

struct LabNote {
  int id;
  int score;
};

class LabList {
 private:
  std::vector<LabNote> lab_notes;

 public:
  void Add(int id, int score) {
    if (score < 0 || score > 10) {
      throw RangeError("Invalid score value. Expected value from 0 to 10.");
    }
    for (const auto& [check_id, check_score] : lab_notes) {
      if (check_id == id) {
        throw ValueError("id already exists. If you want to change score use 'change <id> <new_score>'");
      }
    }
    lab_notes.emplace_back(id, score);
  }

  void Undo() {
    if (lab_notes.empty()) {
      throw StateError("Lab list is empty, nothing to undo");
    }
    lab_notes.pop_back();
  }

  void List() {
    if (lab_notes.empty()) {
      std::cout << "(empty)\n";
      return;
    }
    for (const auto& [id, score] : lab_notes) {
      std::cout << id << ':' << score << ' ';
    }
    std::cout << '\n';
  }

  void Change(int id, int score) {
    if (score < 0 || score > 10) {
      throw RangeError("Invalid score value. Expected value from 0 to 10.");
    }
    for (int i = 0; i < lab_notes.size(); ++i) {
      if (lab_notes[i].id == id) {
        lab_notes[i].score = score;
        return;
      }
    }
    throw ValueError("No such id in list");
  }
};

class CmdReader {
 private:
  std::unordered_map<std::string, std::function<void(std::vector<std::string>&)>> commands;
  LabList& lab_list;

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
  CmdReader(LabList& lab_list) : lab_list(lab_list) {
    commands["add"] = [this](std::vector<std::string>& args) {
      if (args.size() != 2) {
        throw ParseError("Invalid amount of args. 2 Args expected");
      }
      try {
        this->lab_list.Add(std::stoi(args[0]), std::stoi(args[1]));
      } catch (std::invalid_argument) {
        throw ParseError("Invalid arguments. int, int expected");
      }
    };

    commands["undo"] = [this](std::vector<std::string>& args) {
      if (args.size() != 0) {
        throw ParseError("Invalid amount of args. 0 Args expected");
      }
      this->lab_list.Undo();
    };
    commands["list"] = [this](std::vector<std::string>& args) {
      if (args.size() != 0) {
        throw ParseError("Invalid amount of args. 0 Args expected");
      }
      this->lab_list.List();
    };
    commands["stop"] = [](std::vector<std::string>& args) {
      if (args.size() != 0) {
        throw ParseError("Invalid amount of args. 0 Args expected");
      }
      throw Terminate();
    };
    commands["change"] = [this](std::vector<std::string>& args) {
      if (args.size() != 2) {
        throw ParseError("Invalid amount of args. 2 Args expected");
      }
      try {
        this->lab_list.Change(std::stoi(args[0]), std::stoi(args[1]));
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
  LabList lab_list;
  CmdReader cmd_reader{lab_list};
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
