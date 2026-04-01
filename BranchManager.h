#ifndef BRANCHMANAGER_H
#define BRANCHMANAGER_H

#include <iostream>
#include <string>
#include <vector>

using namespace std;

/* BranchNode structure for Singly Linked List */
struct BranchNode {
    string branchName;
    vector<string> filesInBranch; // filenames that have committed versions on this branch
    BranchNode *next;

    BranchNode(const string &name) : branchName(name), next(nullptr) {}
};

class BranchManager {
private:
    BranchNode* head;
    BranchNode* currentBranch;

    BranchNode* findBranch(const string &name) const {
        BranchNode* temp = head;
        while (temp != nullptr) {
            if (temp->branchName == name) return temp;
            temp = temp->next;
        }
        return nullptr;
    }

public:
    // Constructor:default main 
    BranchManager() {
        head = new BranchNode("main");
        currentBranch = head;
    }

    ~BranchManager() {
        BranchNode* temp = head;
        while (temp != nullptr) {
            BranchNode* next = temp->next;
            delete temp;
            temp = next;
        }
        head = nullptr;
        currentBranch = nullptr;
    }

    bool createBranch(const string &name) {
        if (name.empty()) {
            cout << "Invalid branch name.\n";
            return false;
        }
        if (findBranch(name) != nullptr) {
            cout << "Error: Branch '" << name << "' already exists.\n";
            return false;
        }

        BranchNode* newBranch = new BranchNode(name);
        newBranch->next = head; // insert at beginning
        head = newBranch;

        cout << "Branch created: " << name << "\n";
        return true;
    }

    bool switchBranch(const string &name) {
        BranchNode* b = findBranch(name);
        if (!b) {
            cout << "Error: Branch '" << name << "' not found.\n";
            return false;
        }
        currentBranch = b;
        cout << "Switched to branch: " << name << "\n";
        return true;
    }

    string getActiveBranchName() const {
        return currentBranch ? currentBranch->branchName : "";
    }

    int countBranches() const {
        int count = 0;
        BranchNode* temp = head;
        while (temp != nullptr) {
            count++;
            temp = temp->next;
        }
        return count;
    }

    void listBranches() const {
        if (!head) {
            cout << "No branches available.\n";
            return;
        }

        cout << "--- Available Branches ---\n";
        BranchNode* temp = head;
        while (temp != nullptr) {
            if (temp == currentBranch) cout << "* ";
            else cout << "  ";
            cout << temp->branchName << "\n";
            temp = temp->next;
        }
    }

    void markFileInBranch(const string &branchName, const string &filename) {
        BranchNode* b = findBranch(branchName);
        if (!b) return;
        for (size_t i = 0; i < b->filesInBranch.size(); i++) {
            if (b->filesInBranch[i] == filename) return;
        }
        b->filesInBranch.push_back(filename);
    }

    bool branchHasFile(const string &branchName, const string &filename) const {
        BranchNode* b = findBranch(branchName);
        if (!b) return false;
        for (size_t i = 0; i < b->filesInBranch.size(); i++) {
            if (b->filesInBranch[i] == filename) return true;
        }
        return false;
    }
};

#endif // BRANCHMANAGER_H
