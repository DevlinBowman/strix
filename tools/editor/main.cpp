// Start the standard editor service with the same default World as the CLI.
#include "editor/driver.hpp"

int main(int argc, char** argv) {
    return strix::editor::run(argc, argv);
}
