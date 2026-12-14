#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

#include "tools/exec.hpp"
#include "tools/print.hpp"

namespace {
    void print_usage() {
        check::print(check::help());
    }

    check::json parse_and_execute(std::string_view input) {
        return check::exec(check::json::parse(input));
    }

    int run_single(std::string_view input) {
        check::print(parse_and_execute(input));
        return 0;
    }

    int run_file(const std::filesystem::path& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file) {
            throw std::runtime_error("cannot open input file: " + path.string());
        }
        const std::string input{std::istreambuf_iterator<char>(file),
                                std::istreambuf_iterator<char>()};
        return run_single(input);
    }

    int run_shell() {
        std::string line;
        while (true) {
            std::cerr << "> " << std::flush;
            if (!std::getline(std::cin, line)) {
                break;
            }
            if (line.empty()) {
                continue;
            }
            try {
                check::print(parse_and_execute(line));
            } catch (const std::exception& error) {
                std::cerr << "error: " << error.what() << '\n';
            }
        }
        return 0;
    }
} // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc == 1 || (argc == 2 &&
                          (std::string_view(argv[1]) == "-h" ||
                           std::string_view(argv[1]) == "--help"))) {
            print_usage();
            return 0;
        }

        const std::string_view mode(argv[1]);
        if ((mode == "-c" || mode == "--command") && argc == 3) {
            return run_single(argv[2]);
        }
        if ((mode == "-f" || mode == "--file") && argc == 3) {
            return run_file(argv[2]);
        }
        if ((mode == "-s" || mode == "--shell") && argc == 2) {
            return run_shell();
        }

        std::cerr << "error: invalid arguments\n";
        print_usage();
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
