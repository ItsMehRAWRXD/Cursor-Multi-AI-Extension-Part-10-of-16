#include <string>
#include <stdexcept>

void fun(std::string s) {
    throw std::runtime_error(s);
}

int main() {
    fun("gsmt");
    return 0;
}