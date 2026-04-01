#ifndef COMMIT_QUEUE_MANAGER_H
#define COMMIT_QUEUE_MANAGER_H

#include <iostream>
#include <string>
#include <vector>

#include "BranchManager.h"
#include "FileManager.h"
#include "VersionManager.h"

using namespace std;

struct CommitNode {
    string filename;
    string branchName;
    string content;
    string commitMessage;
    string timestamp; // YYYY-MM-DD HH:MM:SS
    CommitNode *next;

    CommitNode(const string &fname, const string &branch, const string &cont, const string &msg, const string &timeStr)
        : filename(fname), branchName(branch), content(cont), commitMessage(msg), timestamp(timeStr), next(nullptr) {}
};

class CommitQueue {
private:
    CommitNode *front;
    CommitNode *rear;

    static string getNowTimestamp() {
        time_t now = time(0);
        tm tmNow;
#if defined(_WIN32) || defined(_WIN64)
        localtime_s(&tmNow, &now);
#else
        tmNow = *localtime(&now);
#endif
        char buf[20];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmNow);
        return string(buf);
    }

public:
    CommitQueue() : front(nullptr), rear(nullptr) {}

    ~CommitQueue() {
        while (front != nullptr) {
            CommitNode *tmp = front;
            front = front->next;
            delete tmp;
        }
        rear = nullptr;
    }

    bool isQueueEmpty() const { return front == nullptr; }

    void enqueueCommit(const string &filename, const string &branchName, const string &content, const string &commitMessage) {
        string ts = getNowTimestamp();
        CommitNode *node = new CommitNode(filename, branchName, content, commitMessage, ts);
        if (front == nullptr) {
            front = rear = node;
        } else {
            rear->next = node;
            rear = node;
        }
        cout << "Enqueued commit for '" << filename << "' on branch '" << branchName << "'.\n";
    }

    // Processes one queued commit; returns the appended version snapshot and its target file+branch.
    bool processNextCommit(FileManager &fm, BranchManager &bm, string &outFilename, string &outBranchName, VersionSnapshot &outAddedVersion) {
        if (isQueueEmpty()) return false;

        CommitNode *node = front;
        front = front->next;
        if (front == nullptr) rear = nullptr;

        outFilename = node->filename;
        outBranchName = node->branchName;

        VersionManager *vm = fm.getVersionManagerOrCreate(node->filename, node->branchName);
        if (!vm) {
            cout << "Commit skipped: file not found in BST: " << node->filename << "\n";
            delete node;
            return false;
        }

        VersionSnapshot added = vm->addVersion(node->content, node->commitMessage, node->timestamp);
        fm.setStagedContent(node->filename, node->branchName, node->content);
        bm.markFileInBranch(node->branchName, node->filename);

        outAddedVersion = added;

        cout << "Commit processed: CommitID " << added.commitID
             << " | Timestamp " << added.timestamp
             << " | Message '" << added.commitMessage << "'.\n";

        delete node;
        return true;
    }

    // Processes commits in FIFO order until the queue is empty.
    void processAllCommits(FileManager &fm, BranchManager &bm, vector<VersionSnapshot> &addedVersions) {
        // Convenience method when filename/branch context is not needed.
        // (Main controller uses `processNextCommit` so undo/redo can be branch-aware.)
        VersionSnapshot added;
        string dummyF, dummyB;
        while (processNextCommit(fm, bm, dummyF, dummyB, added)) {
            addedVersions.push_back(added);
        }
    }

    void displayQueue() const {
        if (isQueueEmpty()) {
            cout << "No pending commits.\n";
            return;
        }

        cout << "Pending commits (FIFO):\n";
        CommitNode *temp = front;
        while (temp != nullptr) {
            cout << "  - File: " << temp->filename
                 << " | Branch: " << temp->branchName
                 << " | Timestamp: " << temp->timestamp
                 << " | Message: " << (temp->commitMessage.empty() ? "(none)" : temp->commitMessage)
                 << "\n";
            temp = temp->next;
        }
    }
};

#endif // COMMIT_QUEUE_MANAGER_H
