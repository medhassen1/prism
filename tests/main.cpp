#include <cstring>
#include <iostream>

#include "harness.h"

int main(int argc, char** argv) {
    const char* filter = argc > 1 ? argv[1] : nullptr;
    int ran = 0;
    for (const auto& c : testing::registry()) {
        if (filter && c.name.find(filter) == std::string::npos) continue;
        int before = testing::failures();
        c.fn();
        ++ran;
        std::cout << (testing::failures() == before ? "[ ok ] " : "[FAIL] ") << c.name << "\n";
    }
    std::cout << ran << " tests, " << testing::failures() << " failures\n";
    return testing::failures() == 0 ? 0 : 1;
}
