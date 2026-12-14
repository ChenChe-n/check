#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "modules/help.hpp"
#include "tools/json.hpp"
#include "tools/print.hpp"

int main(int argc, char* argv[]) {
    check::json text = check::json::array();

    // 显示帮助文本
    if (argc >= 2 || argc == 1) {
        if (std::strcmp(argv[1], "-h") ||
            std::strcmp(argv[1], "--help") ||
            argc == 1) {
            check::help(text);
            check::print(text);
            return 0;
        }
    }

    // 使用文件json输入模式
    if (argc >= 3) {
        if (std::strcmp(argv[1], "-f") ||
            std::strcmp(argv[1], "--file")) {
            std::filesystem::path path = argv[2];
            if (std::filesystem::exists(path)) {
            }
            return 0;
        }
    }

    // 使用命令行参数输入模式
    if (argc >= 3) {
        if (std::strcmp(argv[1], "-c") ||
            std::strcmp(argv[1], "--command")) {
            check::json j = argv[2];

            return 0;
        }
    }

    // 使用交互式shell输入模式
    if (argc >= 3) {
        if (std::strcmp(argv[1], "-s") ||
            std::strcmp(argv[1], "--shell")) {
            check::json j;
            std::string s;
            while (true) {
                std::string t;
                std::cin >> t;
                s += t;
                if(j.parse(s)){
                    // 解释运行json
                }
                t = "";
            }
        }
    }
}