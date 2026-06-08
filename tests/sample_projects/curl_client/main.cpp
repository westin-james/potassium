#include <curl/curl.h>
#include <string>

int main() {
    const std::string url = "https://example.com";
    return static_cast<int>(url.size());
}

