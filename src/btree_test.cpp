/*
 * btree_test.cpp - Tests for the B-Tree, run by "make test".
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 * Author: Faizan Khan (Project #4, Addition 1)
 *
 * Inserts 1,000 generated patient records, then deletes them in random
 * order, calling validate() and search() after every delete as the
 * proposal describes. Also covers the delete cases individually: deleting
 * from a leaf, from an internal node, and deleting the last key so the
 * root collapses and the tree loses a level.
 */
#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "btree.h"
#include "person.h"

static int failures = 0;

/*
 * check
 * Reports a test result.
 * Input:  ok - whether the test passed; label - what was tested.
 * Output: none (void). Increments the failure count when ok is false.
 */
static void check(bool ok, const std::string &label)
{
    if (!ok) {
        std::cout << "  FAIL: " << label << "\n";
        failures++;
    }
}

/*
 * makeKey
 * Builds a deterministic patient key from an index.
 * Input:  i - record number.
 * Output: a PersonKey with a generated name, age and date of birth.
 */
static PersonKey makeKey(int i)
{
    return PersonKey("Patient" + std::string(4 - std::to_string(i % 10000).size(), '0') +
                         std::to_string(i % 10000),
                     20 + (i % 60), "19" + std::to_string(50 + (i % 40)) + "-01-01");
}

int main()
{
    std::cout << "B-Tree tests (minimum degree t = 3)\n";

    /* ---- 1. insert, search, sorted order ---- */
    {
        BTree<PersonKey> tree(3);
        for (int i = 0; i < 1000; i++)
            check(tree.insert(makeKey(i)), "insert should succeed");
        check(tree.size() == 1000, "size is 1000 after 1000 inserts");
        check(tree.validate(), "tree valid after inserts");

        for (int i = 0; i < 1000; i++)
            check(tree.contains(makeKey(i)), "every inserted key is found");
        check(!tree.contains(PersonKey("Nobody", 1, "2000-01-01")), "absent key not found");
        check(!tree.insert(makeKey(0)), "duplicate insert rejected");

        std::vector<PersonKey> keys = tree.inOrder();
        check(keys.size() == 1000, "inOrder returns every key");
        check(std::is_sorted(keys.begin(), keys.end(),
                             [](const PersonKey &a, const PersonKey &b) { return a < b; }),
              "inOrder is sorted");
        std::cout << "  insert/search: done\n";
    }

    /* ---- 2. delete 1,000 keys in random order, validating each time ---- */
    {
        BTree<PersonKey> tree(3);
        std::vector<PersonKey> keys;
        for (int i = 0; i < 1000; i++) {
            PersonKey k = makeKey(i);
            tree.insert(k);
            keys.push_back(k);
        }
        std::mt19937 rng(12345);               // fixed seed: repeatable runs
        std::shuffle(keys.begin(), keys.end(), rng);

        for (size_t i = 0; i < keys.size(); i++) {
            check(tree.remove(keys[i]), "remove finds the key");
            check(!tree.contains(keys[i]), "removed key is gone");
            check(tree.validate(), "tree valid after remove");
            check(tree.size() == (int)(1000 - i - 1), "size drops by one per remove");
            // Everything not yet deleted must still be reachable.
            if (i % 100 == 0) {
                bool allPresent = true;
                for (size_t j = i + 1; j < keys.size(); j++)
                    if (!tree.contains(keys[j])) { allPresent = false; break; }
                check(allPresent, "surviving keys still found");
            }
        }
        check(tree.empty(), "tree empty after deleting everything");
        check(tree.validate(), "empty tree is valid");
        std::cout << "  delete 1000 in random order: done\n";
    }

    /* ---- 3. the individual delete cases ---- */
    {
        BTree<int> tree(3);
        for (int i = 1; i <= 50; i++)
            tree.insert(i);

        check(tree.remove(1), "case 1: delete from a leaf");
        check(tree.validate() && !tree.contains(1), "valid after leaf delete");

        std::vector<int> all = tree.inOrder();
        int internal = all[all.size() / 2];
        check(tree.remove(internal), "case 2: delete from an internal node");
        check(tree.validate() && !tree.contains(internal), "valid after internal delete");

        check(!tree.remove(999), "deleting an absent key returns false");

        for (int i = 2; i <= 50; i++)
            if (i != internal)
                tree.remove(i);
        check(tree.empty(), "case 3: root collapses when the last key goes");
        check(tree.validate(), "collapsed tree is valid");

        // Reinsert after deleting everything (a readmitted patient).
        check(tree.insert(7), "reinsert after full delete");
        check(tree.contains(7) && tree.validate(), "valid after reinsert");
        std::cout << "  delete cases: done\n";
    }

    /* ---- 4. other minimum degrees ---- */
    {
        for (int t : {2, 4, 8}) {
            BTree<int> tree(t);
            for (int i = 0; i < 300; i++)
                tree.insert(i);
            for (int i = 0; i < 300; i += 2)
                tree.remove(i);
            check(tree.validate(), "valid for t = " + std::to_string(t));
            check(tree.size() == 150, "size correct for t = " + std::to_string(t));
        }
        std::cout << "  other minimum degrees: done\n";
    }

    if (failures == 0) {
        std::cout << "All B-Tree tests passed.\n";
        return 0;
    }
    std::cout << failures << " test(s) failed.\n";
    return 1;
}
