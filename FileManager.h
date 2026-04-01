#ifndef FILEMANAGER_H
#define FILEMANAGER_H
#include <iostream>
#include <string>
#include <vector>
#include "VersionManager.h"
using namespace std;

class FileManager
{
private:
    struct BranchData
    {
        string branchName;
        VersionManager versions;
        string stagedContent; // Working content for Edit/Commit flow
        BranchData *next;

        BranchData(const string &b) : branchName(b), stagedContent(""), next(nullptr) {}
    };

    // BST node for files
    struct FileNode
    {
        string filename;
        FileNode *left;
        FileNode *right;
        BranchData *branchesHead;

        FileNode(const string &name) : filename(name), left(nullptr), right(nullptr), branchesHead(nullptr) {}

        ~FileNode()
        {
            BranchData *cur = branchesHead;
            while (cur != nullptr)
            {
                BranchData *tmp = cur;
                cur = cur->next;
                delete tmp;
            }
        }
    };

    FileNode *root;

    void clearTree(FileNode *node)
    {
        if (!node)
            return;
        clearTree(node->left);
        clearTree(node->right);
        delete node;
    }

    FileNode *insertFile(FileNode *node, const string &name, bool &inserted)
    {
        if (node == nullptr)
        {
            inserted = true;
            return new FileNode(name);
        }
        if (name < node->filename)
        {
            node->left = insertFile(node->left, name, inserted);
        }
        else if (name > node->filename)
        {
            node->right = insertFile(node->right, name, inserted);
        }
        else
        {
            inserted = false;
        }
        return node;
    }

    FileNode *searchFile(FileNode *node, const string &name) const
    {
        if (!node)
            return nullptr;
        if (node->filename == name)
            return node;
        if (name < node->filename)
            return searchFile(node->left, name);
        return searchFile(node->right, name);
    }

    FileNode *findMin(FileNode *node) const
    {
        while (node && node->left != nullptr)
            node = node->left;
        return node;
    }

    FileNode *deleteFile(FileNode *node, const string &name, bool &deleted)
    {
        if (!node)
            return nullptr;

        if (name < node->filename)
        {
            node->left = deleteFile(node->left, name, deleted);
        }
        else if (name > node->filename)
        {
            node->right = deleteFile(node->right, name, deleted);
        }
        else
        {
            deleted = true;
            // Case 1: No child
            if (node->left == nullptr && node->right == nullptr)
            {
                delete node;
                return nullptr;
            }

            // Case 2: One child
            if (node->left == nullptr)
            {
                FileNode *temp = node->right;
                delete node;
                return temp;
            }
            if (node->right == nullptr)
            {
                FileNode *temp = node->left;
                delete node;
                return temp;
            }

            // Case 3: Two children
            FileNode *temp = findMin(node->right);
            node->filename = temp->filename;
            node->branchesHead = temp->branchesHead; // reuse branch data pointer
            temp->branchesHead = nullptr;            // prevent double free in destructor
            bool dummyDeleted = false;
            node->right = deleteFile(node->right, temp->filename, dummyDeleted);
        }
        return node;
    }

    void inorderDisplay(FileNode *node) const
    {
        if (!node)
            return;
        inorderDisplay(node->left);
        cout << node->filename << "\n";
        inorderDisplay(node->right);
    }

    void inorderCollectFilenames(FileNode *node, vector<string> &out) const
    {
        if (!node)
            return;
        inorderCollectFilenames(node->left, out);
        out.push_back(node->filename);
        inorderCollectFilenames(node->right, out);
    }

    int countFilesRec(FileNode *node) const
    {
        if (!node)
            return 0;
        return 1 + countFilesRec(node->left) + countFilesRec(node->right);
    }

    BranchData *findBranchData(FileNode *file, const string &branchName) const
    {
        BranchData *cur = file->branchesHead;
        while (cur != nullptr)
        {
            if (cur->branchName == branchName)
                return cur;
            cur = cur->next;
        }
        return nullptr;
    }

    BranchData *getOrCreateBranchData(FileNode *file, const string &branchName)
    {
        BranchData *existing = findBranchData(file, branchName);
        if (existing)
            return existing;

        BranchData *created = new BranchData(branchName);
        created->next = file->branchesHead;
        file->branchesHead = created;
        return created;
    }

    void searchByContentRec(FileNode *node, const string &keyword, const string &branchName, vector<string> &matches) const
    {
        if (!node)
            return;

        searchByContentRec(node->left, keyword, branchName, matches);

        BranchData *bd = findBranchData(node, branchName);
        if (bd)
        {
            if (bd->versions.containsKeyword(keyword))
                matches.push_back(node->filename);
        }

        searchByContentRec(node->right, keyword, branchName, matches);
    }

    int countTotalVersionsRec(FileNode *node, const string &branchName) const
    {
        if (!node)
            return 0;
        int leftCount = countTotalVersionsRec(node->left, branchName);
        int rightCount = countTotalVersionsRec(node->right, branchName);

        BranchData *bd = findBranchData(node, branchName);
        int here = bd ? bd->versions.getTotalVersions() : 0;
        return leftCount + rightCount + here;
    }

public:
    FileManager() : root(nullptr) {}

    ~FileManager() { clearTree(root); }

    bool fileExists(const string &name) const { return searchFile(root, name) != nullptr; }

    bool createFile(const string &name)
    {
        if (name.empty())
        {
            cout << "Invalid filename.\n";
            return false;
        }
        bool inserted = false;
        root = insertFile(root, name, inserted);
        if (!inserted)
        {
            cout << "File '" << name << "' already exists.\n";
            return false;
        }
        cout << "File created: " << name << "\n";
        return true;
    }

    void removeFile(const string &name)
    {
        bool deleted = false;
        root = deleteFile(root, name, deleted);
        if (deleted)
            cout << "File deleted: " << name << "\n";
        else
            cout << "File not found: " << name << "\n";
    }

    int countFiles() const { return countFilesRec(root); }

    vector<string> listAllFilenames() const
    {
        vector<string> out;
        inorderCollectFilenames(root, out);
        return out;
    }

    void displayAllFiles() const
    {
        if (!root)
        {
            cout << "No files available.\n";
            return;
        }
        cout << "\nFiles in system (in-order):\n";
        inorderDisplay(root);
    }

    // Returns a VersionManager for a given file+branch, creating branch-data lazily.
    VersionManager *getVersionManagerOrCreate(const string &filename, const string &branchName)
    {
        FileNode *file = searchFile(root, filename);
        if (!file)
            return nullptr;
        BranchData *bd = getOrCreateBranchData(file, branchName);
        return &bd->versions;
    }

    // Returns nullptr if file or branch-data doesn't exist.
    VersionManager *getVersionManagerIfExists(const string &filename, const string &branchName) const
    {
        FileNode *file = searchFile(root, filename);
        if (!file)
            return nullptr;
        BranchData *bd = findBranchData(file, branchName);
        if (!bd)
            return nullptr;
        return (VersionManager *)&bd->versions;
    }

    string getStagedContent(const string &filename, const string &branchName) const
    {
        FileNode *file = searchFile(root, filename);
        if (!file)
            return "";
        BranchData *bd = findBranchData(file, branchName);
        if (!bd)
            return "";
        return bd->stagedContent;
    }

    void setStagedContent(const string &filename, const string &branchName, const string &content)
    {
        FileNode *file = searchFile(root, filename);
        if (!file)
            return;
        BranchData *bd = getOrCreateBranchData(file, branchName);
        bd->stagedContent = content;
    }

    bool hasStagedContent(const string &filename, const string &branchName) const
    {
        string s = getStagedContent(filename, branchName);
        return !s.empty();
    }

    VersionSnapshot getLatestVersionSnapshot(const string &filename, const string &branchName) const
    {
        VersionManager *vm = getVersionManagerIfExists(filename, branchName);
        if (!vm)
            return VersionSnapshot{-1, "", "", ""};
        return vm->getLatestSnapshot();
    }

    void displayLatestVersion(const string &filename, const string &branchName) const
    {
        VersionManager *vm = getVersionManagerIfExists(filename, branchName);
        if (!vm)
        {
            cout << "Latest version: (none yet)\n";
            return;
        }
        vm->displayLatestVersion();
    }

    void displayVersionHistory(const string &filename, const string &branchName) const
    {
        VersionManager *vm = getVersionManagerIfExists(filename, branchName);
        if (!vm)
        {
            cout << "No version history found!\n";
            return;
        }
        vm->displayHistory();
    }

    void compareLastVersions(const string &filename, const string &branchName) const
    {
        VersionManager *vm = getVersionManagerIfExists(filename, branchName);
        if (!vm)
        {
            cout << "Not enough versions to compare.\n";
            return;
        }
        vm->compareLastVersions();
    }

    int countTotalVersions(const string &branchName) const { return countTotalVersionsRec(root, branchName); }

    // Searches committed versions content for keyword (active branch only).
    // Prints results including latest version + commit messages.
    vector<string> searchFileByContent(const string &keyword, const string &branchName) const
    {
        vector<string> matches;
        if (keyword.empty())
            return matches;

        searchByContentRec(root, keyword, branchName, matches);

        if (matches.empty())
        {
            cout << "No files found matching keyword '" << keyword << "' in branch '" << branchName << "'.\n";
            return matches;
        }

        cout << "\nSearch results (keyword: '" << keyword << "') in branch '" << branchName << "':\n";
        for (size_t i = 0; i < matches.size(); i++)
        {
            const string &fname = matches[i];
            VersionManager *vm = getVersionManagerIfExists(fname, branchName);
            VersionSnapshot snap = vm ? vm->getLatestSnapshot() : VersionSnapshot{-1, "", "", ""};

            cout << "\n--- Match " << (i + 1) << " ---\n";
            cout << "File: " << fname << "\n";
            if (snap.commitID < 0)
            {
                cout << "Latest commit: (none)\n";
            }
            else
            {
                cout << "Latest commitID: " << snap.commitID << "\n";
                cout << "Timestamp: " << snap.timestamp << "\n";
                cout << "Commit Message: " << (snap.commitMessage.empty() ? "(none)" : snap.commitMessage) << "\n";
                cout << "Latest Content: " << snap.content << "\n";
            }
        }

        return matches;
    }
};

#endif // FILEMANAGER_H
