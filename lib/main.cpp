#include "custom_ini.hpp"

int main() {
    // Example .obl file content:
    // start-include: <hideo_ui>
    // start-include: "theme.obl"
    // app "BladeNotes" { ... }

    try {
        OverBladePreprocessor preprocessor({ "./hideo_sdk/include" });
        std::string bundledSource = preprocessor.processFile("app.obl");
        std::cout << bundledSource << std::endl;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << std::endl;
        return 1;
    }

    return 0;
}
