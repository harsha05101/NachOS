#include "security.h"
#include "system.h"

#include <stdio.h>
#include <string.h>
#include <string>
#include <map>
#include <functional>
#include <fstream>
#include <vector>

using std::string;

// ============================================================
// TYPES
// ============================================================

struct User {
    string username;
    string passwordHash;
    int role;
    int failedAttempts;
};

struct Session {
    int id;
    string username;
    int role;
    int startTime;
    bool active;
};

// ============================================================
// GLOBALS
// ============================================================

static std::map<string, User> userDatabase;
static bool initialized = false;

static Session activeSessions[10];
static int sessionCount = 0;
static int nextSessionID = 1000;

static std::vector<string> fileList;

// ============================================================
// INIT
// ============================================================

string hashPassword(const string& pass) {
    return std::to_string(std::hash<string>()(pass));
}

void InitializeSystem() {
    if (initialized) return;
    initialized = true;

    // USERS
    userDatabase["admin"] = {"admin", hashPassword("root123"), ADMIN, 0};
    userDatabase["user"]  = {"user", hashPassword("123"), USER, 0};
    userDatabase["guest"] = {"guest", hashPassword("guest"), GUEST, 0};
    userDatabase["user1"] = {"user1", hashPassword("1234"), USER, 0};

    // FILES (default)
    fileList.push_back("data1.txt");
    fileList.push_back("data2.txt");

    for (int i = 0; i < fileList.size(); i++) {
        std::ofstream f(fileList[i].c_str());
        f.close();
    }
}

// ============================================================
// FILE VALIDATION
// ============================================================

bool FileExists(const string& fname) {
    for (int i = 0; i < fileList.size(); i++) {
        if (fileList[i] == fname)
            return true;
    }
    return false;
}

// ============================================================
// AUTH
// ============================================================

bool AuthenticateUser(const char* username, const char* password, int &role) {
    InitializeSystem();

    auto it = userDatabase.find(username);
    if (it == userDatabase.end()) {
        printf("User not found\n");
        return false;
    }

    if (it->second.failedAttempts >= 3) {
        printf("Account locked\n");
        return false;
    }

    if (hashPassword(string(password)) != it->second.passwordHash) {
        it->second.failedAttempts++;
        printf("Wrong password (%d/3)\n", it->second.failedAttempts);
        return false;
    }

    it->second.failedAttempts = 0;
    role = it->second.role;
    printf("Login successful\n");
    return true;
}

// ============================================================
// SESSION
// ============================================================

int CreateSession(const char* username, int role) {
    int id = nextSessionID++;

    activeSessions[sessionCount++] = {
        id, username, role, stats->totalTicks, true
    };

    return id;
}

// ============================================================
// RBAC
// ============================================================

bool Authorize(int role, const char* action) {
    if (role == ADMIN) return true;

    if (role == USER)
        return strcmp(action, "READ") == 0 || strcmp(action, "WRITE") == 0;

    if (role == GUEST)
        return strcmp(action, "READ") == 0;

    return false;
}

// ============================================================
// FILE SYSTEM
// ============================================================

string GetFile() {
    char name[50];
    printf("Enter file name: ");
    scanf("%s", name);
    return string(name);
}

void ListFiles() {
    printf("\nFILES:\n");
    for (int i = 0; i < fileList.size(); i++)
        printf("%s\n", fileList[i].c_str());
}

// ---------------- FILE OPERATIONS ----------------

void ReadFile(int role) {
    if (!Authorize(role, "READ")) {
        printf("Access denied\n");
        return;
    }

    string f = GetFile();

    if (!FileExists(f)) {
        printf("Invalid file! File does not exist.\n");
        return;
    }

    std::ifstream file(f.c_str());

    string line;
    printf("\n--- FILE CONTENT ---\n");
    while (getline(file, line))
        printf("%s\n", line.c_str());
    printf("---------------------\n");
}

void WriteFile(int role) {
    if (!Authorize(role, "WRITE")) {
        printf("Access denied\n");
        return;
    }

    string f = GetFile();

    if (!FileExists(f)) {
        printf("Invalid file! File does not exist.\n");
        return;
    }

    std::ofstream file(f.c_str(), std::ios::app);

    char text[200];
    printf("Enter text: ");
    scanf(" %[^\n]", text);

    file << text << "\n";
    printf("Written successfully\n");
}

void DeleteFile(int role) {
    if (!Authorize(role, "DELETE")) {
        printf("Access denied\n");
        return;
    }

    string f = GetFile();

    if (!FileExists(f)) {
        printf("Invalid file! File does not exist.\n");
        return;
    }

    std::ofstream file(f.c_str());
    file.close();

    printf("File cleared\n");
}

void CreateFile() {
    char name[50];
    printf("Enter new file: ");
    scanf("%s", name);

    if (FileExists(name)) {
        printf("File already exists\n");
        return;
    }

    fileList.push_back(name);
    std::ofstream f(name);
    f.close();

    printf("File created\n");
}

// ============================================================
// ADMIN FEATURES
// ============================================================

void ShowUsers() {
    printf("\n========== USER ACCESS REPORT ==========\n");

    for (auto &u : userDatabase) {

        const char* roleStr =
            (u.second.role == ADMIN) ? "ADMIN" :
            (u.second.role == USER) ? "USER" : "GUEST";

        printf("\n[SECURITY] User: %s | Role: %s\n", u.first.c_str(), roleStr);
        printf("   Testing Access Control:\n");

        // READ
        if (u.second.role == ADMIN || u.second.role == USER || u.second.role == GUEST) {
            printf("[SECURITY] Access granted: %s can execute READ\n", roleStr);
            printf("      [RBAC] %s can execute: READ ✓\n", roleStr);
        }

        // WRITE
        if (u.second.role == ADMIN || u.second.role == USER) {
            printf("[SECURITY] Access granted: %s can execute WRITE\n", roleStr);
            printf("      [RBAC] %s can execute: WRITE ✓\n", roleStr);
        } else {
            printf("[SECURITY] Access denied: Role %d cannot execute WRITE\n", u.second.role);
            printf("      [RBAC] Role %d CANNOT execute: WRITE ✗ (DENIED)\n", u.second.role);
        }

        // DELETE
        if (u.second.role == ADMIN) {
            printf("[SECURITY] Access granted: ADMIN can execute DELETE\n");
            printf("      [RBAC] ADMIN can execute: DELETE ✓\n");
        } else {
            printf("[SECURITY] Access denied: Role %d cannot execute DELETE\n", u.second.role);
            printf("      [RBAC] Role %d CANNOT execute: DELETE ✗ (DENIED)\n", u.second.role);
        }

        // ADMIN
        if (u.second.role == ADMIN) {
            printf("[SECURITY] Access granted: ADMIN can execute ADMIN\n");
            printf("      [RBAC] ADMIN can execute: ADMIN ✓\n");
        } else {
            printf("[SECURITY] Access denied: Role %d cannot execute ADMIN\n", u.second.role);
            printf("      [RBAC] Role %d CANNOT execute: ADMIN ✗ (DENIED)\n", u.second.role);
        }

        // LOCK STATUS
        if (u.second.failedAttempts >= 3) {
            printf("[SECURITY] Account locked for user: %s\n", u.first.c_str());
        } else {
            printf("[SECURITY] Account active for user: %s\n", u.first.c_str());
        }
    }

    printf("\n========================================\n");
}

void UnlockUser(const char* username) {
    auto it = userDatabase.find(username);

    if (it == userDatabase.end()) {
        printf("User not found\n");
        return;
    }

    if (it->second.failedAttempts == 0) {
        printf("User is not locked\n");
        return;
    }

    it->second.failedAttempts = 0;
    printf("User unlocked successfully\n");
}

// ============================================================
// MENU (ROLE BASED)
// ============================================================

void Menu(int role) {
    int ch;

    while (1) {

        printf("\n===== MENU =====\n");

        // ADMIN
        if (role == ADMIN) {
            printf("1.Read\n2.Write\n3.Delete\n4.CreateFile\n5.Users\n6.Files\n7.Unlock\n8.Exit\nChoice: ");
            scanf("%d", &ch);

            if (ch == 1) ReadFile(role);
            else if (ch == 2) WriteFile(role);
            else if (ch == 3) DeleteFile(role);
            else if (ch == 4) CreateFile();
            else if (ch == 5) ShowUsers();
            else if (ch == 6) ListFiles();

            else if (ch == 7) {
                char uname[50];
                printf("Enter username to unlock: ");
                scanf("%s", uname);
                UnlockUser(uname);
            }

            else if (ch == 8) break;
            else printf("Invalid choice\n");
        }

        // USER
        else if (role == USER) {
            printf("1.Read\n2.Write\n3.Exit\nChoice: ");
            scanf("%d", &ch);

            if (ch == 1) ReadFile(role);
            else if (ch == 2) WriteFile(role);
            else if (ch == 3) break;
            else printf("Invalid choice\n");
        }

        // GUEST
        else if (role == GUEST) {
            printf("1.Read\n2.Exit\nChoice: ");
            scanf("%d", &ch);

            if (ch == 1) ReadFile(role);
            else if (ch == 2) break;
            else printf("Invalid choice\n");
        }
    }
}

// ============================================================
// MAIN
// ============================================================

void LoginSystemTest() {
    char username[50], password[50];

    while (1) {
        printf("\nEnter username (admin/user/guest/exit): ");
        scanf("%s", username);

        if (strcmp(username, "exit") == 0) break;

        printf("Enter password: ");
        scanf("%s", password);

        int role;

        if (!AuthenticateUser(username, password, role))
            continue;

        int sessionID = CreateSession(username, role);
        printf("Session ID: %d\n", sessionID);

        Menu(role);
    }
}