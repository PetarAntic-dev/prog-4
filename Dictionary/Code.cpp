#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <random>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

// Macedonian alphabet, in alphabetical order. Every letter is 2 bytes in UTF-8.
static const std::string ALPHABET = "абвгдѓежзѕијклљмнњопрстќуфхцчџш";
static const int N = 31;

// Index of the letter at s[i..i+1], or -1 if it is not a Macedonian lowercase letter.
int letter_index(const std::string& s, size_t i) {
    for (int k = 0; k < N; ++k)
        if (s[i] == ALPHABET[2 * k] && s[i + 1] == ALPHABET[2 * k + 1]) return k;
    return -1;
}

// Converts a word to letter indices. Returns false if it contains anything else.
bool to_indices(const std::string& s, std::vector<int>& out) {
    out.clear();
    if (s.size() % 2) return false;
    for (size_t i = 0; i < s.size(); i += 2) {
        int k = letter_index(s, i);
        if (k < 0) return false;
        out.push_back(k);
    }
    return true;
}

// Uppercase Cyrillic -> lowercase, so typing "Ма" finds "ма...".
std::string to_lower(const std::string& s) {
    std::string r;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char b0 = s[i];
        if ((b0 == 0xD0 || b0 == 0xD1) && i + 1 < s.size()) {
            unsigned cp = ((b0 & 0x1F) << 6) | (s[i + 1] & 0x3F);
            if (cp >= 0x410 && cp <= 0x42F) cp += 0x20;       // А-Я
            else if (cp >= 0x400 && cp <= 0x40F) cp += 0x50;  // Ѓ Ѕ Ј Љ Њ Ќ Џ ...
            r += char(0xC0 | (cp >> 6));
            r += char(0x80 | (cp & 0x3F));
            ++i;
        } else {
            r += s[i];
        }
    }
    return r;
}

struct Node {
    std::array<std::unique_ptr<Node>, N> next;
    bool end = false;
};

class Trie {
    Node root_;

    static void collect(const Node& n, std::string& buf, std::vector<std::string>& out) {
        if (n.end) out.push_back(buf);
        for (int k = 0; k < N; ++k) {
            if (!n.next[k]) continue;
            size_t mark = buf.size();
            buf += ALPHABET.substr(2 * k, 2);
            collect(*n.next[k], buf, out);
            buf.resize(mark);
        }
    }

public:
    void insert(const std::vector<int>& word) {
        Node* cur = &root_;
        for (int k : word) {
            if (!cur->next[k]) cur->next[k] = std::make_unique<Node>();
            cur = cur->next[k].get();
        }
        cur->end = true;
    }

    // All words starting with prefix, in Macedonian alphabetical order.
    std::vector<std::string> with_prefix(const std::string& prefix) const {
        std::vector<std::string> result;
        std::vector<int> idx;
        if (!to_indices(prefix, idx)) return result;
        const Node* cur = &root_;
        for (int k : idx) {
            cur = cur->next[k].get();
            if (!cur) return result;
        }
        std::string buf = prefix;
        collect(*cur, buf, result);
        return result;
    }
};

// Reads a word file (one word per line). Also copes with a word-count header,
// "/FLAGS" suffixes, "\r" and a BOM. Keeps only words made entirely of the
// 31 lowercase Macedonian letters, sorted and without duplicates.
std::vector<std::string> load_words(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::vector<std::string> words;
    std::vector<int> tmp;
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first) {
            first = false;
            if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);  // BOM
            if (!line.empty() &&
                std::all_of(line.begin(), line.end(),
                            [](unsigned char c) { return std::isdigit(c); }))
                continue;                                                  // header
        }
        size_t cut = line.find_first_of("/\t\r \n");
        if (cut != std::string::npos) line.resize(cut);
        if (!line.empty() && to_indices(line, tmp)) words.push_back(line);
    }
    std::sort(words.begin(), words.end());
    words.erase(std::unique(words.begin(), words.end()), words.end());
    return words;
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    auto words = load_words("dictionary.txt");   // input, only read, never written
    if (words.empty()) {
        std::cerr << "Could not load any words from dictionary.txt\n";
        return 1;
    }

    // Random subset of 5000 words, same seed as before
    std::mt19937 gen(78);
    std::vector<std::string> sample;
    std::sample(words.begin(), words.end(), std::back_inserter(sample), 5000, gen);

    {   // save the chosen words so you can see which ones were picked
        std::ofstream sample_out("sample.txt", std::ios::binary);
        for (const auto& w : sample) sample_out << w << '\n';
    }

    Trie trie;
    std::vector<int> idx;
    for (const auto& w : sample)
        if (to_indices(w, idx)) trie.insert(idx);

    std::ofstream out("results.txt", std::ios::binary);   // matches go here

    std::string line;
    while (std::getline(std::cin, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto matches = trie.with_prefix(to_lower(line));
        for (const auto& w : matches) out << w << '\n';
        out.flush();
        std::cout << matches.size() << " matches\n";
    }
}
