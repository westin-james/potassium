#include <boost/algorithm/string.hpp>
#include <string>
#include <vector>

int main() {
    std::string input = "red,green,blue";
    std::vector<std::string> parts;
    boost::split(parts, input, boost::is_any_of(","));
    return static_cast<int>(parts.size());
}
