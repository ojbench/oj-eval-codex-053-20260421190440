#include <iostream>
#include <string>
#include <sstream>
#include "regex_nfa.hpp"

using namespace std;
using namespace Grammar;

static bool isRegex(const std::string &s) {
    for (char c : s) {
        if (!(c=='a'||c=='b'||c=='|'||c=='+'||c=='*'||c=='?')) return false;
    }
    return !s.empty();
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string all;
    // Read entire stdin to handle flexible formats
    std::ostringstream oss;
    oss << cin.rdbuf();
    all = oss.str();

    if (all.empty()) {
        return 0;
    }

    // Tokenize by whitespace
    std::vector<std::string> tokens;
    std::istringstream iss(all);
    string tok;
    while (iss >> tok) tokens.push_back(tok);
    if (tokens.empty()) return 0;

    // Try format: regex then N then N strings
    string regex = tokens[0];
    if (!isRegex(regex)) {
        // Fallback: just exit
        return 0;
    }
    RegexChecker checker(regex);

    size_t idx = 1;
    if (idx < tokens.size()) {
        // If next token is an integer, treat as count
        bool num = true;
        for (char c : tokens[idx]) if (!(c>='0'&&c<='9')) { num=false; break; }
        if (num) {
            int n = stoi(tokens[idx]);
            ++idx;
            for (int i = 0; i < n && idx < tokens.size(); ++i, ++idx) {
                cout << (checker.Check(tokens[idx]) ? "YES" : "NO") << '\n';
            }
            return 0;
        }
    }
    // Otherwise, treat remaining tokens as strings to check
    for (; idx < tokens.size(); ++idx) {
        cout << (checker.Check(tokens[idx]) ? "YES" : "NO") << '\n';
    }
    return 0;
}
