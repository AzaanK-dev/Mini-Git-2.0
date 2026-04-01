#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

#include "BranchManager.h"
#include "Commit_Queue_Manager.h"
#include "FileManager.h"
#include "UndoRedo.h"
#include "VersionManager.h"

using namespace std;

void addToRecent(vector<string> &recentFiles, string fname, int maxCount)
{
    if (fname == "")
        return;

    recentFiles.erase(remove(recentFiles.begin(), recentFiles.end(), fname), recentFiles.end());
    recentFiles.push_back(fname);

    while (recentFiles.size() > maxCount)
        recentFiles.erase(recentFiles.begin());
}

int main()
{
    FileManager fm;
    BranchManager bm;
    UndoRedo ur;
    CommitQueue cq;

    vector<string> recentFiles;
    string currentFile = "";
    int maxRecent = 5;

    while (true)
    {
        string branchName = bm.getActiveBranchName();
        int totalFiles = fm.countFiles();
        int totalBranches = bm.countBranches();
        int totalVersions = fm.countTotalVersions(branchName);

        if (currentFile == "" && !recentFiles.empty())
            currentFile = recentFiles.back();

        VersionSnapshot latestSnap;
        if (currentFile == "")
            latestSnap = VersionSnapshot{-1, "", "", ""};
        else
            latestSnap = fm.getLatestVersionSnapshot(currentFile, branchName);

        bool hasLatest = (currentFile != "" && latestSnap.commitID >= 0);

        cout << "\n================ Mini Git 2.0 Dashboard ================\n";
        if (branchName == "")
            cout << "Current Branch: (none)\n";
        else
            cout << "Current Branch: " << branchName << "\n";

        cout << "Total Files: " << totalFiles << "\n";
        cout << "Total Versions (active branch): " << totalVersions << "\n";
        cout << "Total Branches: " << totalBranches << "\n";
        cout << "Undo Steps Left: " << ur.undoStepsLeft()
             << " | Redo Steps Available: " << ur.redoStepsAvailable() << "\n";

        cout << "\n-- Latest File --\n";
        if (currentFile == "")
        {
            cout << "Latest file: (none selected)\n";
        }
        else
        {
            cout << "Latest file: " << currentFile << "\n";

            if (!hasLatest)
            {
                cout << "Latest version: (none yet)\n";
            }
            else
            {
                cout << "Latest version: CommitID " << latestSnap.commitID << "\n";
                cout << "Timestamp: " << latestSnap.timestamp << "\n";

                if (latestSnap.commitMessage == "")
                    cout << "Commit Message: (none)\n";
                else
                    cout << "Commit Message: " << latestSnap.commitMessage << "\n";

                string preview = latestSnap.content;
                if (preview.size() > 80)
                    preview = preview.substr(0, 80) + "...";

                cout << "Content Preview: " << preview << "\n";
            }
        }

        cout << "\n-- Recent Files --\n";
        if (recentFiles.empty())
        {
            cout << "(none)\n";
        }
        else
        {
            cout << "Most recent -> oldest: ";
            for (int i = recentFiles.size() - 1; i >= 0; i--)
            {
                cout << recentFiles[i];
                if (i != 0)
                    cout << ", ";
            }
            cout << "\n";
        }

        bool canEdit = totalFiles > 0;
        bool canUndo = ur.undoStepsLeft() > 0;
        bool canRedo = ur.redoStepsAvailable() > 0;
        bool canCommit = false;
        if (currentFile != "")
        {
            if (fm.hasStagedContent(currentFile, branchName))
                canCommit = true;
        }

        bool canViewHistory = false;
        if (currentFile != "")
        {
            VersionSnapshot temp = fm.getLatestVersionSnapshot(currentFile, branchName);
            if (temp.commitID >= 0)
                canViewHistory = true;
        }
        bool canSearch = totalFiles > 0;
        bool canList = totalFiles > 0;
        bool canListBranches = totalBranches > 0;

        cout << "\n==================== Menu ====================\n";

        cout << "[C] Create File\n";
        cout << "[E] Edit File";
        if (!canEdit)
            cout << " (disabled)";
        cout << "\n";

        cout << "[M] Commit Version";
        if (!canCommit)
            cout << " (disabled)";
        cout << "\n";

        cout << "[U] Undo";
        if (!canUndo)
            cout << " (disabled)";
        cout << "\n";

        cout << "[R] Redo";
        if (!canRedo)
            cout << " (disabled)";
        cout << "\n";

        cout << "[V] View Version History";
        if (!canViewHistory)
            cout << " (disabled)";
        cout << "\n";

        cout << "[B] Create Branch\n";
        cout << "[S] Switch Branch\n";

        cout << "[H] List Branches";
        if (!canListBranches)
            cout << " (disabled)";
        cout << "\n";

        cout << "[F] Search File";
        if (!canSearch)
            cout << " (disabled)";
        cout << "\n";

        cout << "[L] Display All Files";
        if (!canList)
            cout << " (disabled)";
        cout << "\n";

        cout << "[X] Exit\n";

        cout << "Enter choice: ";
        char choice;
        cin >> choice;
        choice = toupper(choice);

        if (choice == 'C')
        {
            cout << "Enter new filename: ";
            string fname;
            cin >> ws;
            getline(cin, fname);

            if (fname == "")
            {
                cout << "Filename cannot be empty.\n";
            }
            else if (fm.createFile(fname))
            {
                cout << "Enter initial staged content (optional, press Enter for empty): ";
                string content;
                getline(cin, content);

                if (content != "")
                    fm.setStagedContent(fname, branchName, content);

                currentFile = fname;
                addToRecent(recentFiles, fname, maxRecent);

                cout << "\nOpening file '" << fname << "' (branch '" << branchName << "')...\n";
                fm.displayLatestVersion(fname, branchName);
            }
        }

        else if (choice == 'E')
        {
            if (!canEdit)
            {
                cout << "Edit is disabled. Create a file first.\n";
            }
            else
            {
                cout << "Enter filename to edit: ";
                string fname;
                cin >> ws;
                getline(cin, fname);

                if (!fm.fileExists(fname))
                {
                    cout << "File not found.\n";
                }
                else
                {
                    currentFile = fname;
                    addToRecent(recentFiles, fname, maxRecent);

                    cout << "\nOpening file '" << fname << "' (branch '" << branchName << "')...\n";
                    fm.displayLatestVersion(fname, branchName);

                    cout << "Enter new content to stage (not committed yet): ";
                    string staged;
                    getline(cin, staged);

                    fm.setStagedContent(fname, branchName, staged);

                    cout << "Staged content updated for '" << fname
                         << "' in branch '" << branchName << "'.\n";
                }
            }
        }

        else if (choice == 'M')
        {
            if (!canCommit)
            {
                cout << "Commit is disabled. Edit the latest file to stage new content first.\n";
            }
            else
            {
                string staged = fm.getStagedContent(currentFile, branchName);

                if (staged == "")
                {
                    cout << "Nothing staged for '" << currentFile << "'. Use Edit first.\n";
                }
                else
                {
                    cout << "Enter short commit message: ";
                    string msg;
                    cin >> ws;
                    getline(cin, msg);

                    if (msg == "")
                    {
                        cout << "Commit message cannot be empty.\n";
                    }
                    else
                    {
                        cq.enqueueCommit(currentFile, branchName, staged, msg);

                        string f, b;
                        VersionSnapshot added;

                        if (cq.processNextCommit(fm, bm, f, b, added))
                        {
                            ur.recordCommit(f, b, added);

                            currentFile = f;
                            addToRecent(recentFiles, f, maxRecent);

                            cout << "\nOpening file '" << f << "' (branch '" << b << "')...\n";
                            fm.displayLatestVersion(f, b);

                            cout << "Commit successful. CommitID " << added.commitID << ".\n";
                        }
                        else
                        {
                            cout << "No pending commits to process.\n";
                        }
                    }
                }
            }
        }

        else if (choice == 'X')
        {
            cout << "Exiting program.\n";
            return 0;
        }

        else
        {
            cout << "Invalid choice.\n";
        }
    }

    return 0;
}