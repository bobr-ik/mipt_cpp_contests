#include <cstddef>
#include <iostream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

//  move a a не меняет данные в черновике a.
// Тут я чета подустал писать норм обработку команд, сори, кажется, что оно только усложнет код :<

class Draft {
 private:
  char* data;
  size_t size;
  size_t capacity;

  void swap(Draft& other) noexcept {
    std::swap(data, other.data);
    std::swap(capacity, other.capacity);
    std::swap(size, other.size);
  }

 public:
  Draft() {
    capacity = 0;
    size = 0;
    data = nullptr;
  }

  ~Draft() { delete[] data; }

  Draft(const Draft& other) {
    capacity = other.capacity;
    size = other.size;
    data = new char[capacity];
    for (size_t i = 0; i < size; ++i) {
      data[i] = other.data[i];
    }
  }

  Draft& operator=(const Draft& other) {  // copy-and-swap
    Draft copy{other};
    swap(copy);
    return *this;
  }

  Draft(Draft&& moved) noexcept {
    data = moved.data;
    capacity = moved.capacity;
    size = moved.size;

    moved.size = 0;
    moved.capacity = 0;
    moved.data = nullptr;
  }

  Draft& operator=(Draft&& moved) noexcept {  // move-and-swap
    Draft temp{std::move(moved)};
    swap(temp);
    return *this;
  }

  void append(const std::string& text) {
    if (size + text.size() > capacity) {
      size_t new_capacity = capacity > 0 ? capacity * 2 : 4;
      while (size + text.size() > new_capacity) {
        new_capacity *= 2;
      }

      char* new_data = new char[new_capacity];

      if (data != nullptr) {
          std::copy(data, data + size, new_data);
      }

      delete[] data;
      capacity = new_capacity;
      data = new_data;
    }

    std::copy(text.begin(), text.end(), data + size);
    size += text.size();
  }

  void clear() {
    delete[] data;
    size = 0;
    capacity = 0;
    data = nullptr;
  }

  friend std::ostream& operator<<(std::ostream& os, const Draft& draft) {
    if (draft.size == 0) {
      return os << "(empty)";
    }
    return os.write(draft.data, draft.size);
  }
};

int main() {
  std::unordered_map<std::string, Draft> drafts{};

  std::string cmd{};
  while (true) {
    std::cin >> cmd;

    if (cmd == "new") {
      std::string name{};
      std::cin >> name;

      drafts.insert_or_assign(name, Draft{});
    } else if (cmd == "append") {
      std::string name{};
      std::string text{};
      std::cin >> name >> text;

      try {
        drafts.at(name).append(text);

      } catch (std::out_of_range) {
        std::cout << "no such draft\n";
      }
    } else if (cmd == "copy") {
      std::string dst{};
      std::string src{};
      std::cin >> dst >> src;

      try {
        drafts.at(dst) = drafts.at(src);
      } catch (std::out_of_range) {
        std::cout << "no such draft\n";
      }
    } else if (cmd == "move") {
      std::string dst{};
      std::string src{};
      std::cin >> dst >> src;

      try {
        drafts.at(dst) = std::move(drafts.at(src));
      } catch (std::out_of_range) {
        std::cout << "no such draft\n";
      }
    } else if (cmd == "show") {
      std::string name{};
      std::cin >> name;

      try {
        std::cout << drafts.at(name) << '\n';
      } catch (std::out_of_range) {
        std::cout << "no such draft\n";
      }
    } else if (cmd == "quit") {
      break;
    } else {
      std::cout << "invalid cmd\n";
    }
  }

  return 0;
}
