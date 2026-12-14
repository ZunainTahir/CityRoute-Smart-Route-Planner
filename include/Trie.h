#pragma once
#include <string>
using namespace std;

class TrieNode {
public:
    TrieNode* child[128];
    bool isEnd;
    int value;

    TrieNode() {
        isEnd = false;
        value = 0;
        for (int i = 0; i < 128; i++) {
            child[i] = nullptr;
        }
    }

    ~TrieNode() {
        for (int i = 0; i < 128; i++) {
            delete child[i];
        }
    }

    TrieNode(const TrieNode&) = delete;
    TrieNode& operator=(const TrieNode&) = delete;
};

class Trie {
private:
    TrieNode* root;
    int words;

    char toLower(char c) const {
        if (c >= 'A' && c <= 'Z') {
            return (char)(c + 32);
        }
        return c;
    }

    TrieNode* findNode(const string& text) const {
        TrieNode* current = root;
        int len = text.length();
        for (int i = 0; i < len; i++) {
            int index = toLower(text[i]);
            if (index < 0 || index > 127) {
                return nullptr;
            }
            if (current->child[index] == nullptr) {
                return nullptr;
            }
            current = current->child[index];
        }
        return current;
    }

    void collect(TrieNode* node, string current, string results[], int values[], int& found, int maxResults) const {
        if (found >= maxResults) {
            return;
        }
        if (node->isEnd) {
            results[found] = current;
            if (values != nullptr) {
                values[found] = node->value;
            }
            found++;
        }
        for (int i = 0; i < 128; i++) {
            if (node->child[i] != nullptr) {
                collect(node->child[i], current + (char)i, results, values, found, maxResults);
            }
        }
    }

public:
    Trie() {
        root = new TrieNode();
        words = 0;
    }

    ~Trie() {
        delete root;
    }

    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    bool insert(const string& word, int value = 0) {
        int len = word.length();
        if (len == 0) {
            return false;
        }
        for (int i = 0; i < len; i++) {
            int c = word[i];
            if (c < 0 || c > 127) {
                return false;
            }
        }

        TrieNode* current = root;
        for (int i = 0; i < len; i++) {
            int index = toLower(word[i]);
            if (current->child[index] == nullptr) {
                current->child[index] = new TrieNode();
            }
            current = current->child[index];
        }

        if (current->isEnd) {
            return false;
        }
        current->isEnd = true;
        current->value = value;
        words++;
        return true;
    }

    bool search(const string& word) const {
        if (word.length() == 0) {
            return false;
        }
        TrieNode* node = findNode(word);
        return node != nullptr && node->isEnd;
    }

    bool find(const string& word, int& value) const {
        if (word.length() == 0) {
            return false;
        }
        TrieNode* node = findNode(word);
        if (node == nullptr || !node->isEnd) {
            return false;
        }
        value = node->value;
        return true;
    }

    bool startsWith(const string& prefix) const {
        if (words == 0) {
            return false;
        }
        return findNode(prefix) != nullptr;
    }

    int autocomplete(const string& prefix, string results[], int values[], int maxResults) const {
        if (maxResults <= 0) {
            return 0;
        }
        TrieNode* start = findNode(prefix);
        if (start == nullptr) {
            return 0;
        }

        string lowerPrefix = "";
        int len = prefix.length();
        for (int i = 0; i < len; i++) {
            lowerPrefix += toLower(prefix[i]);
        }

        int found = 0;
        collect(start, lowerPrefix, results, values, found, maxResults);
        return found;
    }

    int autocomplete(const string& prefix, string results[], int maxResults) const {
        return autocomplete(prefix, results, nullptr, maxResults);
    }

    void clear() {
        delete root;
        root = new TrieNode();
        words = 0;
    }

    int wordCount() const {
        return words;
    }

    bool isEmpty() const {
        return words == 0;
    }
};
