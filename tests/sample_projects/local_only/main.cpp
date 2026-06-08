#include "local.hpp"
#include <string>
#include <vector>

int main() {
    std::vector<std::string> values = {"ok"};
    return answer() + static_cast<int>(values.size());
}
