#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_set>
#include <map>
#include <filesystem>
#include <algorithm>

namespace fs = std::filesystem;

// You will need to link with a zip library; placeholder function:
bool unzip_file(const std::string &zip_path, const std::string &extract_to) {
    // TODO: Use libzip / minizip or similar to extract zip_path into extract_to
    // Return true if successful or folder already exists
    // For now, stub:
    std::cout << "Unzip functionality not implemented. Please integrate a zip lib.\n";
    return false;
}

bool is_binary_file(const fs::path &filepath) {
    const size_t N = 1024;
    std::ifstream in(filepath, std::ios::in | std::ios::binary);
    if (!in) return true;  // can't open → treat as binary / skip
    char buffer[N];
    in.read(buffer, N);
    std::streamsize cnt = in.gcount();
    for (std::streamsize i = 0; i < cnt; ++i) {
        if (buffer[i] == '\0') {
            return true;
        }
    }
    return false;
}

std::string to_upper(const std::string &s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c){
        return std::toupper(c);
    });
    return out;
}

std::vector<std::string> read_table_names(const std::string &filename) {
    std::vector<std::string> tables;
    std::ifstream fin(filename);
    if (!fin) {
        std::cerr << "Error: cannot open file: " << filename << "\n";
        return tables;
    }
    std::string line;
    while (std::getline(fin, line)) {
        // trim whitespace
        auto start = line.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) continue;
        auto end = line.find_last_not_of(" \t\r\n");
        std::string trimmed = line.substr(start, end - start + 1);
        if (trimmed.empty()) continue;
        // convert to uppercase
        tables.push_back(to_upper(trimmed));
    }
    return tables;
}

void export_fixed_width(const std::map<std::string, std::unordered_set<std::string>> &table_usage,
                        const std::string &output_file) {
    // find max lengths
    size_t max_table_len = 0;
    size_t max_path_len = 0;
    for (auto const &pair : table_usage) {
        if (pair.first.size() > max_table_len)
            max_table_len = pair.first.size();
        for (auto const &path : pair.second) {
            if (path.size() > max_path_len)
                max_path_len = path.size();
        }
    }
    if (max_table_len < std::string("TABLE NAME").size())
        max_table_len = std::string("TABLE NAME").size();

    std::ofstream fout(output_file);
    if (!fout) {
        std::cerr << "Error: cannot open output file " << output_file << "\n";
        return;
    }
    // header
    fout << std::left << std::setw(max_table_len) << "TABLE NAME" << " | FILE PATH\n";
    fout << std::string(max_table_len, '-') << " | " << std::string(max_path_len, '-') << "\n";

    for (auto const &pair : table_usage) {
        const std::string &table = pair.first;
        const auto &paths = pair.second;
        for (auto const &path : paths) {
            fout << std::left << std::setw(max_table_len) << table << " | " << path << "\n";
        }
        // separator line
        fout << std::string(max_table_len + 3 + max_path_len, '-') << "\n";
    }
    std::cout << "✅ Results exported to fixed‑width text file: " << output_file << "\n";
}

int main(int argc, char *argv[]) {
    // Setup
    std::string tables_file = "TABLE_NAME111.txt";
    std::string zip_file = "XXSITA_OAF_FILES (2).zip";
    std::string unzip_folder = "unzipped_oaf";

    // Read table names
    auto table_names = read_table_names(tables_file);
    if (table_names.empty()) {
        std::cerr << "No table names found. Exiting.\n";
        return 1;
    }

    // Unzip if needed
    if (!fs::exists(unzip_folder)) {
        std::cout << "Unzipping " << zip_file << " into " << unzip_folder << " ...\n";
        if (!unzip_file(zip_file, unzip_folder)) {
            std::cerr << "Unzip failed or not implemented.\n";
            // Could exit or try to proceed (if folder exists)
        }
    } else {
        std::cout << "Folder '" << unzip_folder << "' already exists. Skipping unzip.\n";
    }

    // Data structure: map table -> set of paths
    std::map<std::string, std::unordered_set<std::string>> table_usage;

    // Traverse files
    for (auto const &entry : fs::recursive_directory_iterator(unzip_folder)) {
        if (!entry.is_regular_file()) continue;
        fs::path file_path = entry.path();

        // Check binary
        if (is_binary_file(file_path)) {
            continue;
        }

        // Read content
        std::ifstream fin(file_path, std::ios::in);
        if (!fin) {
            std::cerr << "Could not open file: " << file_path << "\n";
            continue;
        }
        std::stringstream buffer;
        buffer << fin.rdbuf();
        std::string content = buffer.str();
        content = to_upper(content);

        // Check each table
        for (auto const &table : table_names) {
            if (content.find(table) != std::string::npos) {
                table_usage[table].insert(file_path.string());
            }
        }
    }

    // Print results to console
    std::cout << "\n=== TABLE USAGE RESULTS ===\n";
    size_t max_table_len = 0;
    for (auto const &pair : table_usage) {
        if (pair.first.size() > max_table_len) {
            max_table_len = pair.first.size();
        }
    }
    for (auto const &pair : table_usage) {
        const std::string &table = pair.first;
        const auto &paths = pair.second;
        std::cout << table;
        // align
        if (table.size() < max_table_len) {
            std::cout << std::string(max_table_len - table.size(), ' ');
        }
        std::cout << " ->\n";
        for (auto const &path : paths) {
            std::cout << "   " << path << "\n";
        }
        std::cout << std::string(40, '-') << "\n";
    }

    // Export to fixed width text
    export_fixed_width(table_usage, "table_usage_results.txt");

    return 0;
}
