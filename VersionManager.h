// VersionManager.h
#ifndef VERSIONMANAGER_H
#define VERSIONMANAGER_H

#include <ctime>
#include <iostream>
#include <string>

using namespace std;

// Version Node Doubly Linked List
struct VersionNode {
    int commitID;
    string content;
    string timestamp;      // YYYY-MM-DD HH:MM:SS
    string commitMessage; // Short message entered by the user
    VersionNode *prev;
    VersionNode *next;

    VersionNode(int id, const string &data, const string &timeStr, const string &msg)
        : commitID(id), content(data), timestamp(timeStr), commitMessage(msg), prev(nullptr), next(nullptr) {}
};

// Lightweight representation used by undo/redo stacks and commit queue manager
struct VersionSnapshot {
    int commitID;
    string content;
    string timestamp;
    string commitMessage;
};

class VersionManager {
private:
    VersionNode *head;
    VersionNode *tail;
    int versionCount;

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

    static string normalizeTimestamp(const string &ts) {
        return ts.empty() ? getNowTimestamp() : ts;
    }

public:
    VersionManager() : head(nullptr), tail(nullptr), versionCount(0) {}
    ~VersionManager() { clear(); }

    void clear() {
        VersionNode *current = head;
        while (current != nullptr) {
            VersionNode *next = current->next;
            delete current;
            current = next;
        }
        head = nullptr;
        tail = nullptr;
        versionCount = 0;
    }

    int getTotalVersions() const { return versionCount; }
    bool isEmpty() const { return tail == nullptr; }

    VersionNode *getLatestVersionNode() const { return tail; }

    // Silent getter (used internally to sync staged content).
    string getLatestVersionContent() const {
        if (!tail) return "";
        return tail->content;
    }

    // v2 requirement: automatically displays the latest version.
    string getLatestVersion() const {
        displayLatestVersion();
        return getLatestVersionContent();
    }

    VersionSnapshot getLatestSnapshot() const {
        if (!tail) return VersionSnapshot{-1, "", "", ""};
        return VersionSnapshot{tail->commitID, tail->content, tail->timestamp, tail->commitMessage};
    }

    // Creates a new committed version node and appends it at the tail.
    // Returns snapshot for undo/redo bookkeeping.
    VersionSnapshot addVersion(const string &content, const string &commitMessage, const string &timestamp = "") {
        versionCount++;
        string ts = normalizeTimestamp(timestamp);
        VersionNode *node = new VersionNode(versionCount, content, ts, commitMessage);

        if (head == nullptr) {
            head = node;
            tail = node;
        } else {
            node->prev = tail;
            tail->next = node;
            tail = node;
        }

        return VersionSnapshot{node->commitID, node->content, node->timestamp, node->commitMessage};
    }

    // Used by redo to restore an exact version (keeping commitID/message/timestamp).
    void pushExistingVersion(const VersionSnapshot &snap) {
        if (snap.commitID < 0) return;

        VersionNode *node = new VersionNode(snap.commitID, snap.content, snap.timestamp, snap.commitMessage);
        if (head == nullptr) {
            head = node;
            tail = node;
            versionCount = 1;
        } else {
            node->prev = tail;
            tail->next = node;
            tail = node;
            versionCount++;
        }
    }

    // Removes and returns the latest committed version from the list.
    VersionSnapshot popLatestVersion() {
        if (!tail) return VersionSnapshot{-1, "", "", ""};

        VersionSnapshot snap{tail->commitID, tail->content, tail->timestamp, tail->commitMessage};
        VersionNode *toDelete = tail;

        tail = tail->prev;
        if (tail) {
            tail->next = nullptr;
        } else {
            head = nullptr;
        }

        delete toDelete;
        versionCount--;
        return snap;
    }

    bool containsKeyword(const string &keyword) const {
        if (keyword.empty()) return false;
        VersionNode *current = head;
        while (current != nullptr) {
            if (current->content.find(keyword) != string::npos) return true;
            current = current->next;
        }
        return false;
    }

    void displayLatestVersion() const {
        if (!tail) {
            cout << "Latest version: (none yet)\n";
            return;
        }
        cout << "Latest version (Commit " << tail->commitID << ")\n";
        cout << "  Timestamp: " << tail->timestamp << "\n";
        cout << "  Commit Message: " << (tail->commitMessage.empty() ? "(none)" : tail->commitMessage) << "\n";
        cout << "  Content: " << tail->content << "\n";
    }

    void displayHistory() const {
        if (head == nullptr) {
            cout << "No version history found!\n";
            return;
        }

        cout << "\n========== Version History ==========\n";
        VersionNode *current = head;
        while (current != nullptr) {
            cout << "Commit " << current->commitID << "\n";
            cout << "  Timestamp: " << current->timestamp << "\n";
            cout << "  Commit Message: " << (current->commitMessage.empty() ? "(none)" : current->commitMessage) << "\n";
            cout << "  Content: " << current->content << "\n";
            if (current->next != nullptr) cout << "      ↓\n";
            current = current->next;
        }
        cout << "======================================\n";
    }

    // Shows whether last commit differs from previous; prints first differing index + snippets.
    void compareLastVersions() const {
        if (versionCount < 2) {
            cout << "Not enough versions to compare.\n";
            return;
        }
        if (!tail || !tail->prev) {
            cout << "Not enough versions to compare.\n";
            return;
        }

        VersionNode *prevNode = tail->prev;
        VersionNode *lastNode = tail;

        cout << "\n=== Compare last two versions ===\n";
        cout << "Previous commit: " << prevNode->commitID << " | Latest commit: " << lastNode->commitID << "\n";

        if (prevNode->content == lastNode->content) {
            cout << "No changes since commit " << prevNode->commitID << ".\n";
            return;
        }

        size_t minLen = prevNode->content.size() < lastNode->content.size() ? prevNode->content.size() : lastNode->content.size();
        size_t i = 0;
        for (; i < minLen; i++) {
            if (prevNode->content[i] != lastNode->content[i]) break;
        }

        cout << "Changed: Yes\n";
        cout << "First differing character index: " << i << "\n";

        const size_t snippetLen = 50;
        string prevSnippet = prevNode->content.substr(0, (prevNode->content.size() < snippetLen ? prevNode->content.size() : snippetLen));
        string lastSnippet = lastNode->content.substr(0, (lastNode->content.size() < snippetLen ? lastNode->content.size() : snippetLen));

        cout << "Prev content (start): " << prevSnippet << (prevNode->content.size() > snippetLen ? "..." : "") << "\n";
        cout << "Latest content (start): " << lastSnippet << (lastNode->content.size() > snippetLen ? "..." : "") << "\n";
    }
};

#endif