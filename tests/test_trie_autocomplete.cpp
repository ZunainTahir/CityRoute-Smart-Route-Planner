#include <iostream>
#include <string>
#include "Trie.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

void fillPlaces(Trie& t) {
    t.insert("Saddar", 1);
    t.insert("Sadiq Abad", 2);
    t.insert("Safa Mall", 3);
    t.insert("Sector F-6", 4);
    t.insert("Sector G-9", 5);
    t.insert("Blue Area", 6);
}

void testStartsWith() {
    Trie t;
    fillPlaces(t);
    check(t.startsWith("sa"), "sa is a prefix");
    check(t.startsWith("SAD"), "prefix ignores case");
    check(t.startsWith("sector g"), "prefix with a space");
    check(t.startsWith("saddar"), "a whole word is a prefix of itself");
    check(!t.startsWith("sx"), "sx is not a prefix");
    check(!t.startsWith("saddar bazaar"), "longer than any word");
    check(t.startsWith(""), "empty prefix matches");

    Trie empty;
    check(!empty.startsWith(""), "empty trie, empty prefix");
    check(!empty.startsWith("a"), "empty trie, any prefix");
}

void testOrderAndValues() {
    Trie t;
    fillPlaces(t);
    string results[10];
    int values[10];

    int n = t.autocomplete("sa", results, values, 10);
    check(n == 3, "three words start with sa");
    check(results[0] == "saddar" && values[0] == 1, "first is saddar with value 1");
    check(results[1] == "sadiq abad" && values[1] == 2, "second is sadiq abad with value 2");
    check(results[2] == "safa mall" && values[2] == 3, "third is safa mall with value 3");

    n = t.autocomplete("SEC", results, values, 10);
    check(n == 2, "two sectors");
    check(results[0] == "sector f-6" && values[0] == 4, "f-6 comes first");
    check(results[1] == "sector g-9" && values[1] == 5, "g-9 comes second");
}

void testWithoutValues() {
    Trie t;
    fillPlaces(t);
    string results[10];
    check(t.autocomplete("sa", results, 10) == 3, "three words without the values array");
    check(results[0] == "saddar", "first word is saddar");
}

void testLimit() {
    Trie t;
    fillPlaces(t);
    string results[10];

    check(t.autocomplete("sec", results, 1) == 1, "limit 1");
    check(results[0] == "sector f-6", "limit 1 gives the first one");
    check(t.autocomplete("sa", results, 2) == 2, "limit 2");
    check(t.autocomplete("sa", results, 0) == 0, "limit 0");
    check(t.autocomplete("sa", results, 10) == 3, "limit bigger than matches");
}

void testFind() {
    Trie t;
    fillPlaces(t);
    int value = -1;
    check(t.find("saddar", value) && value == 1, "find saddar");
    check(t.find("SECTOR G-9", value) && value == 5, "find ignores case");
    check(!t.find("sad", value), "a prefix is not a word");
    check(!t.find("nowhere", value), "unknown word");
    check(!t.find("", value), "empty word");
}

void testFirstValueWins() {
    Trie t;
    check(t.insert("murree road", 10), "first insert");
    check(!t.insert("Murree Road", 99), "same word in other case is rejected");
    int value = 0;
    t.find("murree road", value);
    check(value == 10, "the first value is kept");
    check(t.wordCount() == 1, "one word");
}

void testPrefixIsAlsoAWord() {
    Trie t;
    t.insert("saddar");
    t.insert("saddar bazaar");
    t.insert("saddar metro");
    string results[10];

    int n = t.autocomplete("saddar", results, 10);
    check(n == 3, "three results");
    check(results[0] == "saddar", "the word itself comes first");
    check(results[1] == "saddar bazaar", "then bazaar");
    check(results[2] == "saddar metro", "then metro");
    check(t.autocomplete("saddar b", results, 10) == 1, "only bazaar after saddar b");
}

void testNoMatchAndEmptyPrefix() {
    Trie t;
    fillPlaces(t);
    string results[10];

    check(t.autocomplete("zzz", results, 10) == 0, "no word starts with zzz");
    check(t.autocomplete("saddar bazaar", results, 10) == 0, "longer than the word");

    int n = t.autocomplete("", results, 10);
    check(n == 6, "empty prefix gives everything");
    check(results[0] == "blue area", "blue area is first alphabetically");

    Trie empty;
    check(empty.autocomplete("", results, 10) == 0, "empty trie gives nothing");
}

void testClear() {
    Trie t;
    fillPlaces(t);
    t.clear();
    check(t.isEmpty() && t.wordCount() == 0, "clear empties the trie");
    check(!t.search("saddar"), "old words are gone");

    check(t.insert("saddar", 7), "the trie works after clear");
    int value = 0;
    check(t.find("saddar", value) && value == 7, "new value is stored");
}

void testManyWords() {
    Trie t;
    for (int i = 0; i < 5000; i++) {
        t.insert("place" + to_string(i), i);
    }
    string results[3];
    int values[3];
    int n = t.autocomplete("place", results, values, 3);
    check(n == 3, "stops after 3");
    check(results[0] == "place0" && values[0] == 0, "first");
    check(results[1] == "place1" && values[1] == 1, "second");
    check(results[2] == "place10" && values[2] == 10, "third");
}

int main() {
    testStartsWith();
    testOrderAndValues();
    testWithoutValues();
    testLimit();
    testFind();
    testFirstValueWins();
    testPrefixIsAlsoAWord();
    testNoMatchAndEmptyPrefix();
    testClear();
    testManyWords();

    if (failures == 0) {
        cout << "test_trie_autocomplete: all passed" << endl;
        return 0;
    }
    cout << "test_trie_autocomplete: " << failures << " failed" << endl;
    return 1;
}
