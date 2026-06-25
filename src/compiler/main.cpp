#include "lexer.hpp"
#include "parser.hpp"
#include "semantic.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: liesc <source-file>\n";
        return 1;
    }

    const std::filesystem::path path = argv[1];
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        std::cerr << "Unable to open source file: " << path << '\n';
        return 1;
    }

    std::string source((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    lies::Lexer lexer(source);
    lies::Parser parser(lexer);
    auto unit = parser.parse_translation_unit();
    if (!unit) {
        std::cerr << "Parse failed\n";
        return 1;
    }

    lies::SemanticAnalyzer analyzer;
    if (!analyzer.analyze(*unit)) {
        std::cerr << "Semantic analysis failed\n";
        return 1;
    }

    lies::print_ast(*unit);
    return 0;
}
