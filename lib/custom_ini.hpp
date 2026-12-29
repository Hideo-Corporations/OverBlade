#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_set>
#include <filesystem>
#include <regex>
#include <stdexcept>

namespace fs = std::filesystem;

class OverBladePreprocessor {
public:
    struct IncludeDirective {
        std::string target;
        bool isSystem; // true for <...>, false for "..."
        size_t lineNumber;
    };

    OverBladePreprocessor(std::vector<fs::path> systemPaths = {"./hideo_sdk/include", "/usr/include/hideo"})
        : systemSearchPaths_(std::move(systemPaths)) {}

    // Expands all `start-include:` lines at the top of an .obl file
    std::string processFile(const fs::path& filePath) {
        visitedFiles_.clear();
        return expandRecursive(fs::weakly_canonical(filePath));
    }

private:
    std::vector<fs::path> systemSearchPaths_;
    std::unordered_set<std::string> visitedFiles_;

    std::string expandRecursive(const fs::path& currentFile) {
        std::string canonicalKey = currentFile.string();
        if (visitedFiles_.count(canonicalKey)) {
            return "// [OverBlade] Skipped already included: " + currentFile.filename().string() + "\n";
        }
        visitedFiles_.insert(canonicalKey);

        std::ifstream file(currentFile);
        if (!file.is_open()) {
            throw std::runtime_error("OverBlade Preprocessor Error: Cannot open file '" + currentFile.string() + "'");
        }

        // Matches: start-include: <module> or start-include: "file.obl"
        static const std::regex includeRegex(R"(^\s*start-include\s*:\s*(?:<([^>]+)>|"([^"]+)")\s*(?://.*)?$)");

        std::ostringstream output;
        std::string line;
        size_t lineNum = 0;

        while (std::getline(file, line)) {
            ++lineNum;
            std::smatch match;

            if (std::regex_match(line, match, includeRegex)) {
                bool isSystem = match[1].matched;
                std::string target = isSystem ? match[1].str() : match[2].str();

                fs::path resolved = resolveIncludePath(target, isSystem, currentFile.parent_path(), lineNum);
                output << "// --- BEGIN start-include: " << target << " ---\n";
                output << expandRecursive(resolved);
                output << "// --- END start-include: " << target << " ---\n";
            } else {
                output << line << "\n";
            }
        }

        return output.str();
    }

    fs::path resolveIncludePath(const std::string& target, bool isSystem, const fs::path& localDir, size_t lineNum) {
        std::vector<fs::path> candidates;

        // Automatically append .obl if no extension was given
        fs::path targetPath(target);
        if (!targetPath.has_extension()) {
            targetPath += ".obl";
        }

        if (!isSystem) {
            candidates.push_back(localDir / targetPath);
        }
        for (const auto& sysDir : systemSearchPaths_) {
            candidates.push_back(sysDir / targetPath);
        }

        for (const auto& candidate : candidates) {
            if (fs::exists(candidate) && fs::is_regular_file(candidate)) {
                return fs::weakly_canonical(candidate);
            }
        }

        throw std::runtime_error(
            "OverBlade Syntax Error (Line " + std::to_string(lineNum) +
            "): Could not resolve start-include target '" + target + "'"
        );
    }
};
