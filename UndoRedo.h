#ifndef UNDOREDO_H
#define UNDOREDO_H

#include <iostream>
#include <stack>
#include <string>

#include "FileManager.h"

using namespace std;

class UndoRedo {
public:
    struct VersionAction {
        string filename;
        string branchName;
        VersionSnapshot version;
    };

private:
    stack<VersionAction> undoStack;
    stack<VersionAction> redoStack;

public:
    int undoStepsLeft() const { return static_cast<int>(undoStack.size()); }
    int redoStepsAvailable() const { return static_cast<int>(redoStack.size()); }

    // Called after a commit is actually processed and appended to VersionManager.
    // Clearing redo history is standard undo/redo behavior after new changes.
    void recordCommit(const string &filename, const string &branchName, const VersionSnapshot &snap) {
        undoStack.push(VersionAction{filename, branchName, snap});
        while (!redoStack.empty()) redoStack.pop();
    }

    bool performUndo(FileManager &fm, VersionAction &removedVersion) {
        if (undoStack.empty()) {
            cout << "Nothing to undo.\n";
            return false;
        }

        VersionAction action = undoStack.top();
        undoStack.pop();
        redoStack.push(action);

        VersionManager *vm = fm.getVersionManagerOrCreate(action.filename, action.branchName);
        if (!vm) {
            cout << "Undo failed: file/branch not found.\n";
            return false;
        }

        VersionSnapshot popped = vm->popLatestVersion();
        if (popped.commitID != action.version.commitID) {
            // State drift shouldn't happen in normal flow; continue anyway.
        }

        // Sync staged content to match the newest committed version.
        fm.setStagedContent(action.filename, action.branchName, vm->getLatestVersionContent());
        removedVersion = action;
        return true;
    }

    bool performRedo(FileManager &fm, VersionAction &restoredVersion) {
        if (redoStack.empty()) {
            cout << "Nothing to redo.\n";
            return false;
        }

        VersionAction action = redoStack.top();
        redoStack.pop();
        undoStack.push(action);

        VersionManager *vm = fm.getVersionManagerOrCreate(action.filename, action.branchName);
        if (!vm) {
            cout << "Redo failed: file/branch not found.\n";
            return false;
        }

        vm->pushExistingVersion(action.version);
        fm.setStagedContent(action.filename, action.branchName, action.version.content);
        restoredVersion = action;
        return true;
    }
};

#endif // UNDOREDO_H
