// Linux System Administration and Process Management Toolkit
// Operating Systems - Major Project
// Step 8: Module 7 (File Permissions Management) added

#include <iostream>
#include <fstream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <csignal>
#include <cerrno>
#include <cstring>
#include <ctime>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
using namespace std;

// ======================= Common helper functions =======================

// Reads a menu choice safely. Returns -1 if input is not a valid number.
int readChoice() {
    string line;
    getline(cin, line);
    if (line.empty()) return -1;
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] < '0' || line[i] > '9') return -1;
    }
    if (line.size() > 5) return -1;
    return stoi(line);
}

// Waits for user before returning to the menu
void pauseScreen() {
    cout << "\nPress Enter to return to the main menu...";
    string dummy;
    getline(cin, dummy);
}

// Prints a prompt and reads one full line from the user
string askInput(const string &msg) {
    cout << msg;
    string s;
    getline(cin, s);
    return s;
}

// Runs a Linux command and returns its output as a string.
string runCmd(const string &cmd) {
    string result;
    FILE *pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "N/A (command failed)";
    char buf[256];
    while (fgets(buf, sizeof(buf), pipe) != NULL) {
        result += buf;
    }
    pclose(pipe);
    while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) {
        result.pop_back();
    }
    if (result.empty()) return "N/A";
    return result;
}

// Returns true if the string contains only digits
bool isNumber(const string &s) {
    if (s.empty()) return false;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    return true;
}

// Returns true if a process name contains only safe characters
bool isSafeName(const string &s) {
    if (s.empty()) return false;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
        if (!ok) return false;
    }
    return true;
}

// Converts a wait status into readable text
string describeStatus(int status) {
    if (WIFEXITED(status)) {
        return "Exited normally, exit code = " + to_string(WEXITSTATUS(status));
    }
    if (WIFSIGNALED(status)) {
        return "Killed by signal " + to_string(WTERMSIG(status));
    }
    return "Unknown status";
}

// ======================= Module 1: System Information =======================
void systemInfo() {
    cout << "\n-------- SYSTEM INFORMATION --------\n\n";

    cout << "Username: "         << runCmd("whoami") << endl;
    cout << "Operating System: " << runCmd("uname -sr") << endl;
    cout << "Date and Time: "    << runCmd("date") << endl;
    cout << "CPU Information: "  << runCmd(R"CMD(lscpu | grep 'Model name' | sed 's/Model name: *//')CMD") << endl;
    cout << "Memory Usage: "     << runCmd(R"CMD(free -h | awk '/Mem:/ {print $3 " used of " $2}')CMD") << endl;
    cout << "Disk Usage: "       << runCmd(R"CMD(df -h / | awk 'NR==2 {print $3 " used of " $2 " (" $5 ")"}')CMD") << endl;
    cout << "System Uptime: "    << runCmd("uptime -p") << endl;

    cout << "\nSystem information displayed successfully!\n";
}

// ======================= Module 2: Process Monitoring =======================

// Shows the top running processes with their PIDs
void displayProcesses() {
    cout << "\nTop running processes (PID, USER, STATUS, NAME):\n\n";
    cout << runCmd("ps -eo pid,user,stat,comm --sort=-%cpu | head -n 15") << endl;
}

// Searches for a process by name and prints its PID(s)
void searchProcess() {
    string name = askInput("\nEnter process name: ");

    if (!isSafeName(name)) {
        cout << "\nError: Invalid process name. Use only letters, digits, '.', '-' and '_'.\n";
        return;
    }

    string result = runCmd("pgrep -l " + name);
    if (result == "N/A") {
        cout << "\nProcess not found: " << name << endl;
    } else {
        cout << "\nProcess Found!\n";
        cout << "Process ID and Name:\n" << result << endl;
    }
}

// Terminates a process selected by PID using the kill() system call
void terminateProcess() {
    string input = askInput("\nEnter PID to terminate: ");

    if (!isNumber(input) || input.size() > 9) {
        cout << "\nError: Invalid PID. Please enter a number.\n";
        return;
    }

    pid_t pid = (pid_t) stoi(input);

    if (pid <= 1) {
        cout << "\nError: PID " << pid << " is a protected system process.\n";
        return;
    }
    if (pid == getpid()) {
        cout << "\nError: Cannot terminate this toolkit itself.\n";
        return;
    }

    // Signal 0 only checks whether the process exists and we have permission
    if (kill(pid, 0) == -1) {
        if (errno == ESRCH) {
            cout << "\nError: Process " << pid << " does not exist.\n";
        } else if (errno == EPERM) {
            cout << "\nError: Permission denied. Cannot terminate process " << pid << ".\n";
        } else {
            cout << "\nError: " << strerror(errno) << endl;
        }
        return;
    }

    if (kill(pid, SIGTERM) == 0) {
        cout << "\nProcess " << pid << " terminated successfully!\n";
    } else {
        cout << "\nError: Could not terminate process " << pid << ": " << strerror(errno) << endl;
    }
}

// Sub-menu for Module 2
void processMonitoring() {
    int choice = 0;
    while (choice != 4) {
        cout << "\n-------- PROCESS MONITORING --------\n\n";
        cout << "1. Display Running Processes\n";
        cout << "2. Search for a Process\n";
        cout << "3. Terminate a Process\n";
        cout << "4. Back to Main Menu\n\n";
        cout << "Enter choice: ";
        choice = readChoice();

        switch (choice) {
            case 1: displayProcesses(); break;
            case 2: searchProcess();    break;
            case 3: terminateProcess(); break;
            case 4: break;
            default: cout << "\nInvalid choice! Please enter a number from 1 to 4.\n";
        }
    }
}

// ======================= Module 3: File and Directory Management =======================

// Only plain names inside the current working directory are allowed.
// Paths with '/' or ".." are rejected (restricts operations to project folder).
bool isSafeFileName(const string &s) {
    if (s.empty() || s.size() > 200) return false;
    if (s == "." || s == "..") return false;
    if (s.find('/') != string::npos) return false;
    if (s.find("..") != string::npos) return false;
    return true;
}

// Returns true if the path exists (file or directory)
bool pathExists(const string &name) {
    struct stat st;
    return stat(name.c_str(), &st) == 0;
}

// Returns true if the path exists and is a regular file
bool isRegularFile(const string &name) {
    struct stat st;
    if (stat(name.c_str(), &st) != 0) return false;
    return S_ISREG(st.st_mode);
}

// Asks for a file name and validates it. Returns empty string if invalid.
string askFileName(const string &msg) {
    string name = askInput(msg);
    if (!isSafeFileName(name)) {
        cout << "\nError: Invalid name. Use a simple name only (no '/', no '..').\n";
        return "";
    }
    return name;
}

// Copies a file from src to dst. Returns true on success.
bool copyPath(const string &src, const string &dst) {
    ifstream in(src.c_str(), ios::binary);
    ofstream out(dst.c_str(), ios::binary);
    if (!in || !out) return false;
    out << in.rdbuf();
    return true;
}

// Create a new file
void createFile() {
    string name = askFileName("\nEnter file name: ");
    if (name.empty()) return;

    // O_EXCL makes open() fail if the file already exists
    int fd = open(name.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0644);
    if (fd == -1) {
        if (errno == EEXIST) cout << "\nError: '" << name << "' already exists.\n";
        else cout << "\nError: Could not create file: " << strerror(errno) << endl;
        return;
    }
    close(fd);
    cout << "\nFile created successfully!\n";
}

// Create a new directory
void createDirectory() {
    string name = askFileName("\nEnter directory name: ");
    if (name.empty()) return;

    if (mkdir(name.c_str(), 0755) == -1) {
        if (errno == EEXIST) cout << "\nError: '" << name << "' already exists.\n";
        else cout << "\nError: Could not create directory: " << strerror(errno) << endl;
        return;
    }
    cout << "\nDirectory created successfully!\n";
}

// List contents of the current directory
void listFiles() {
    DIR *d = opendir(".");
    if (!d) {
        cout << "\nError: Could not open directory: " << strerror(errno) << endl;
        return;
    }
    cout << "\nContents of current directory:\n\n";
    struct dirent *entry;
    int count = 0;
    while ((entry = readdir(d)) != NULL) {
        string n = entry->d_name;
        if (n == "." || n == "..") continue;
        struct stat st;
        string tag = "[FILE]";
        if (stat(n.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) tag = "[DIR] ";
        cout << "  " << tag << " " << n << endl;
        count++;
    }
    closedir(d);
    if (count == 0) cout << "  (empty)\n";
    cout << "\nTotal items: " << count << endl;
}

// Copy a file (source must exist, destination must not exist)
void copyFile() {
    string src = askFileName("\nEnter source file name: ");
    if (src.empty()) return;
    if (!pathExists(src)) {
        cout << "\nError: File '" << src << "' does not exist.\n";
        return;
    }
    if (!isRegularFile(src)) {
        cout << "\nError: '" << src << "' is not a regular file.\n";
        return;
    }

    string dst = askFileName("Enter destination file name: ");
    if (dst.empty()) return;
    if (pathExists(dst)) {
        cout << "\nError: '" << dst << "' already exists.\n";
        return;
    }

    if (!copyPath(src, dst)) {
        cout << "\nError: Could not open files for copying.\n";
        return;
    }
    cout << "\nFile copied successfully!\n";
}

// Rename or move a file inside the working directory
void renameFile() {
    string oldName = askFileName("\nEnter current file name: ");
    if (oldName.empty()) return;
    if (!pathExists(oldName)) {
        cout << "\nError: '" << oldName << "' does not exist.\n";
        return;
    }

    string newName = askFileName("Enter new file name: ");
    if (newName.empty()) return;
    if (pathExists(newName)) {
        cout << "\nError: '" << newName << "' already exists.\n";
        return;
    }

    if (rename(oldName.c_str(), newName.c_str()) == -1) {
        cout << "\nError: Could not rename: " << strerror(errno) << endl;
        return;
    }
    cout << "\nFile renamed successfully!\n";
}

// Delete a file (asks for confirmation first)
void deleteFile() {
    string name = askFileName("\nEnter file name to delete: ");
    if (name.empty()) return;
    if (!pathExists(name)) {
        cout << "\nError: File '" << name << "' does not exist.\n";
        return;
    }
    if (!isRegularFile(name)) {
        cout << "\nError: '" << name << "' is not a regular file.\n";
        return;
    }

    string confirm = askInput("Are you sure you want to delete '" + name + "'? (y/n): ");
    if (confirm != "y" && confirm != "Y") {
        cout << "\nDeletion cancelled.\n";
        return;
    }

    if (unlink(name.c_str()) == -1) {
        cout << "\nError: Could not delete: " << strerror(errno) << endl;
        return;
    }
    cout << "\nFile deleted successfully!\n";
}

// Show detailed information about a file using stat()
void fileInfo() {
    string name = askFileName("\nEnter file name: ");
    if (name.empty()) return;

    struct stat st;
    if (stat(name.c_str(), &st) == -1) {
        if (errno == ENOENT) cout << "\nError: File '" << name << "' does not exist.\n";
        else cout << "\nError: " << strerror(errno) << endl;
        return;
    }

    char perm[8];
    snprintf(perm, sizeof(perm), "%o", (unsigned) (st.st_mode & 0777));

    string type = "Other";
    if (S_ISREG(st.st_mode)) type = "Regular file";
    else if (S_ISDIR(st.st_mode)) type = "Directory";
    else if (S_ISLNK(st.st_mode)) type = "Symbolic link";

    string modTime = ctime(&st.st_mtime);
    if (!modTime.empty() && modTime.back() == '\n') modTime.pop_back();

    cout << "\n--- File Information ---\n";
    cout << "Name: "          << name << endl;
    cout << "Type: "          << type << endl;
    cout << "Size: "          << st.st_size << " bytes\n";
    cout << "Permissions: "   << perm << endl;
    cout << "Owner UID: "     << st.st_uid << endl;
    cout << "Inode: "         << st.st_ino << endl;
    cout << "Last Modified: " << modTime << endl;
}

// Sub-menu for Module 3
void fileManagement() {
    int choice = 0;
    while (choice != 8) {
        cout << "\n-------- FILE MANAGEMENT --------\n\n";
        cout << "1. Create File\n";
        cout << "2. Create Directory\n";
        cout << "3. List Files\n";
        cout << "4. Copy File\n";
        cout << "5. Rename File\n";
        cout << "6. Delete File\n";
        cout << "7. Display File Information\n";
        cout << "8. Back to Main Menu\n\n";
        cout << "Enter choice: ";
        choice = readChoice();

        switch (choice) {
            case 1: createFile();      break;
            case 2: createDirectory(); break;
            case 3: listFiles();       break;
            case 4: copyFile();        break;
            case 5: renameFile();      break;
            case 6: deleteFile();      break;
            case 7: fileInfo();        break;
            case 8: break;
            default: cout << "\nInvalid choice! Please enter a number from 1 to 8.\n";
        }
    }
}

// ======================= Module 4: Process Creation using fork() =======================

// Code that runs inside each child process
void childWork(int childNo, int seconds) {
    cout << "[Child " << childNo << "] Started. My PID = " << getpid()
         << ", Parent PID = " << getppid() << endl;
    cout << "[Child " << childNo << "] Working for " << seconds << " second(s)...\n";
    sleep(seconds);
    cout << "[Child " << childNo << "] Work finished. Exiting.\n";
}

// Creates one child with fork(). Returns the child's PID, or -1 on failure.
pid_t createChild(int childNo, int seconds) {
    pid_t pid = fork();

    if (pid < 0) {
        cout << "\nError: fork() failed for child " << childNo
             << ": " << strerror(errno) << endl;
        return -1;
    }

    if (pid == 0) {
        // This is the child process
        childWork(childNo, seconds);
        cout << flush;
        _exit(0);   // child must exit here so it never returns to the menu
    }

    // This is the parent process
    cout << "[Parent] Created Child " << childNo << " with PID " << pid << endl;
    return pid;
}

void processCreation() {
    cout << "\n-------- PROCESS CREATION (fork) --------\n\n";
    cout << "[Parent] My PID = " << getpid() << endl << endl;

    cout << flush;   // flush output buffer so it is not copied into the children

    pid_t c1 = createChild(1, 1);
    pid_t c2 = createChild(2, 2);

    // Parent waits for each child that was created successfully
    if (c1 > 0) {
        int status;
        waitpid(c1, &status, 0);
        cout << "[Parent] Child 1 (PID " << c1 << ") has finished.\n";
    }
    if (c2 > 0) {
        int status;
        waitpid(c2, &status, 0);
        cout << "[Parent] Child 2 (PID " << c2 << ") has finished.\n";
    }

    cout << "\n[Parent] All child processes completed.\n";
}

// ======================= Module 5: Process Execution using exec() =======================

// Forks a child and runs a program in it using one of the exec() functions.
// mode 1 = execl, mode 2 = execv, mode 3 = execlp, mode 4 = failing exec
void runExec(int mode) {
    cout << "\n-------- PROCESS EXECUTION --------\n\n";
    cout << "Before exec() call\n";
    cout << "Parent PID: " << getpid() << endl;
    cout << "\nExecuting another program...\n\n";
    cout << flush;

    // fork first, so only the child is replaced and the toolkit keeps running
    pid_t pid = fork();
    if (pid < 0) {
        cout << "Error: fork() failed: " << strerror(errno) << endl;
        return;
    }

    if (pid == 0) {
        // ---- Child process: replace its image with another program ----
        if (mode == 1) {
            cout << "[Child] Calling execl(\"/bin/echo\")\n" << flush;
            execl("/bin/echo", "echo", "Hello from the executed program!", (char *) NULL);
        } else if (mode == 2) {
            cout << "[Child] Calling execv(\"/bin/ls\", args)\n" << flush;
            char *args[] = { (char *) "ls", (char *) "-l", (char *) NULL };
            execv("/bin/ls", args);
        } else if (mode == 3) {
            cout << "[Child] Calling execlp(\"date\")\n" << flush;
            execlp("date", "date", (char *) NULL);
        } else {
            cout << "[Child] Calling execl() with a program that does not exist\n" << flush;
            execl("/bin/this_program_does_not_exist", "nothing", (char *) NULL);
        }

        // If exec() succeeds, the code below NEVER runs because the whole
        // process image (code, data, stack) was replaced by the new program.
        // We reach this point only if exec() FAILED.
        int savedErrno = errno;
        cout << "[Child] exec() FAILED: " << strerror(savedErrno) << endl;
        cout << "[Child] This line is printed only because exec() failed.\n" << flush;
        _exit(127);
    }

    // ---- Parent process ----
    int status;
    waitpid(pid, &status, 0);
    cout << "\n[Parent] Child finished. " << describeStatus(status) << endl;

    if (WIFEXITED(status) && WEXITSTATUS(status) == 127) {
        cout << "[Parent] Execution failed (exec() could not run the program).\n";
    } else {
        cout << "\nExecution completed.\n";
        cout << "Note: After a successful exec(), statements written after it do not\n";
        cout << "run, because exec() replaces the old program in memory with the new one.\n";
    }
}

// Sub-menu for Module 5
void processExecution() {
    int choice = 0;
    while (choice != 5) {
        cout << "\n-------- EXEC MENU --------\n\n";
        cout << "1. execl()  - run echo\n";
        cout << "2. execv()  - run ls -l\n";
        cout << "3. execlp() - run date\n";
        cout << "4. Failed exec() demo (program does not exist)\n";
        cout << "5. Back to Main Menu\n\n";
        cout << "Enter choice: ";
        choice = readChoice();

        switch (choice) {
            case 1: runExec(1); break;
            case 2: runExec(2); break;
            case 3: runExec(3); break;
            case 4: runExec(4); break;
            case 5: break;
            default: cout << "\nInvalid choice! Please enter a number from 1 to 5.\n";
        }
    }
}

// ======================= Module 6: Termination and Synchronization =======================

// Normal termination: child 1 uses exit(0), child 2 uses exit(1).
// Parent uses wait() for one child and waitpid() for the other.
void normalTermination() {
    cout << "\n-------- PROCESS SYNCHRONIZATION --------\n\n";
    cout << "Parent PID: " << getpid() << endl << endl;
    cout << flush;

    pid_t c1 = fork();
    if (c1 < 0) { cout << "Error: fork() failed: " << strerror(errno) << endl; return; }
    if (c1 == 0) {
        cout << "Child 1: Performing task...\n";
        sleep(1);
        cout << "Child 1: Task completed. Terminating with exit(0).\n" << flush;
        exit(0);
    }

    pid_t c2 = fork();
    if (c2 < 0) {
        cout << "Error: fork() failed: " << strerror(errno) << endl;
        waitpid(c1, NULL, 0);
        return;
    }
    if (c2 == 0) {
        cout << "Child 2: Performing task...\n";
        sleep(2);
        cout << "Child 2: Something went wrong. Terminating with exit(1).\n" << flush;
        exit(1);
    }

    cout << "Parent: Waiting for child...\n" << flush;

    // wait() returns when ANY child finishes
    int status;
    pid_t done = wait(&status);
    int doneNo = (done == c1) ? 1 : 2;
    cout << "Parent: wait() returned. Child " << doneNo << " (PID " << done << ") finished.\n";
    cout << "Child Exit Status: " << describeStatus(status) << endl << endl;

    // waitpid() waits for one specific child
    pid_t other = (done == c1) ? c2 : c1;
    int otherNo = (done == c1) ? 2 : 1;
    cout << "Parent: Now waiting for Child " << otherNo << " using waitpid()...\n" << flush;
    waitpid(other, &status, 0);
    cout << "Parent: waitpid() returned. Child " << otherNo << " (PID " << other << ") finished.\n";
    cout << "Child Exit Status: " << describeStatus(status) << endl;
}

// Orphan demo: the middle process exits first, so the grandchild loses its parent.
void orphanDemo() {
    cout << "\n-------- ORPHAN PROCESS DEMO --------\n\n";
    cout << "Toolkit PID: " << getpid() << endl;
    cout << flush;

    pid_t mid = fork();
    if (mid < 0) { cout << "Error: fork() failed: " << strerror(errno) << endl; return; }

    if (mid == 0) {
        // Middle process (will be the parent of the orphan)
        pid_t orphan = fork();
        if (orphan < 0) _exit(1);
        if (orphan == 0) {
            // This is the future orphan
            cout << "[Orphan] My PID = " << getpid() << ", my parent PID = " << getppid() << endl;
            cout << "[Orphan] Sleeping 2 seconds while my parent exits...\n" << flush;
            sleep(2);
            cout << "[Orphan] I am now an orphan. My new parent PID = " << getppid() << endl;
            cout << "[Orphan] (Parent changed because init/systemd adopted me.)\n" << flush;
            _exit(0);
        }
        cout << "[Middle parent] PID " << getpid() << " exiting NOW, without waiting.\n" << flush;
        _exit(0);
    }

    waitpid(mid, NULL, 0);   // toolkit reaps the middle process only
    cout << "[Toolkit] Middle process finished. Waiting 3 seconds for orphan output...\n" << flush;
    sleep(3);
    cout << "\nOrphan demo completed.\n";
}

// Zombie demo: the child exits but the parent does not call wait() immediately.
void zombieDemo() {
    cout << "\n-------- ZOMBIE PROCESS DEMO --------\n\n";
    cout << flush;

    pid_t child = fork();
    if (child < 0) { cout << "Error: fork() failed: " << strerror(errno) << endl; return; }

    if (child == 0) {
        cout << "[Child] PID " << getpid() << " exiting immediately.\n" << flush;
        _exit(0);
    }

    cout << "[Parent] Child PID " << child << " created. Parent will NOT call wait() for 2 seconds.\n";
    sleep(2);   // child has exited, but parent has not collected its status

    cout << "\n[Parent] Process table entry of the child (look for STAT = Z):\n";
    cout << runCmd("ps -o pid,ppid,stat,comm -p " + to_string(child)) << endl;
    cout << "\nSTAT 'Z' means ZOMBIE: the child is dead but still in the process table.\n";

    cout << "\n[Parent] Now calling waitpid() to remove the zombie...\n";
    waitpid(child, NULL, 0);

    if (kill(child, 0) == -1 && errno == ESRCH) {
        cout << "[Parent] Zombie removed. PID " << child << " no longer exists.\n";
    } else {
        cout << "[Parent] Process still exists.\n";
    }
}

// Explanation text for the three kinds of termination
void explainTermination() {
    cout << "\n-------- TERMINATION TYPES EXPLAINED --------\n\n";
    cout << "1. Normal termination:\n";
    cout << "   The child finishes and calls exit(). The parent calls wait()/waitpid(),\n";
    cout << "   reads the exit status, and the child is removed from the process table.\n\n";
    cout << "2. Orphan process:\n";
    cout << "   The PARENT exits first while the child is still running. The child is\n";
    cout << "   adopted by init/systemd (PID 1), so its parent PID changes. It is harmless.\n\n";
    cout << "3. Zombie process:\n";
    cout << "   The CHILD exits first, but the parent has not called wait(). The child is\n";
    cout << "   dead, yet its entry stays in the process table (STAT = Z) until the parent\n";
    cout << "   collects its exit status.\n";
}

// Sub-menu for Module 6
void processSync() {
    int choice = 0;
    while (choice != 5) {
        cout << "\n-------- TERMINATION AND SYNCHRONIZATION --------\n\n";
        cout << "1. Normal Termination (exit, wait, waitpid, exit status)\n";
        cout << "2. Orphan Process Demo\n";
        cout << "3. Zombie Process Demo\n";
        cout << "4. Explain Normal vs Orphan vs Zombie\n";
        cout << "5. Back to Main Menu\n\n";
        cout << "Enter choice: ";
        choice = readChoice();

        switch (choice) {
            case 1: normalTermination();  break;
            case 2: orphanDemo();         break;
            case 3: zombieDemo();         break;
            case 4: explainTermination(); break;
            case 5: break;
            default: cout << "\nInvalid choice! Please enter a number from 1 to 5.\n";
        }
    }
}

// ======================= Module 7: File Permissions =======================

// Converts permission bits to text like rwxr-xr-x
string permToString(mode_t m) {
    string s = "";
    s += (m & S_IRUSR) ? 'r' : '-';
    s += (m & S_IWUSR) ? 'w' : '-';
    s += (m & S_IXUSR) ? 'x' : '-';
    s += (m & S_IRGRP) ? 'r' : '-';
    s += (m & S_IWGRP) ? 'w' : '-';
    s += (m & S_IXGRP) ? 'x' : '-';
    s += (m & S_IROTH) ? 'r' : '-';
    s += (m & S_IWOTH) ? 'w' : '-';
    s += (m & S_IXOTH) ? 'x' : '-';
    return s;
}

// Converts permission bits to octal text like 644
string permToOctal(mode_t m) {
    char buf[8];
    snprintf(buf, sizeof(buf), "%03o", (unsigned) (m & 0777));
    return string(buf);
}

// Returns true if the text is exactly 3 octal digits (each 0-7)
bool isValidOctalMode(const string &s) {
    if (s.size() != 3) return false;
    for (size_t i = 0; i < 3; i++) {
        if (s[i] < '0' || s[i] > '7') return false;
    }
    return true;
}

// Displays the current permissions of a file
void showPermissions() {
    string name = askFileName("\nEnter file name: ");
    if (name.empty()) return;

    struct stat st;
    if (stat(name.c_str(), &st) == -1) {
        cout << "\nError: Cannot read '" << name << "': " << strerror(errno) << endl;
        return;
    }
    cout << "\nCurrent Permissions: " << permToOctal(st.st_mode)
         << "  (" << permToString(st.st_mode) << ")\n";
}

// Changes permissions of a file using chmod()
bool applyMode(const string &name, const string &modeText) {
    mode_t newMode = (mode_t) strtol(modeText.c_str(), NULL, 8);
    if (chmod(name.c_str(), newMode) == -1) {
        cout << "\nError: Permission change failed: " << strerror(errno) << endl;
        return false;
    }
    struct stat st;
    if (stat(name.c_str(), &st) == 0) {
        cout << "\nPermissions updated successfully!\n";
        cout << "New Permissions: " << permToOctal(st.st_mode)
             << "  (" << permToString(st.st_mode) << ")\n";
    }
    return true;
}

// Custom permission change
void changePermissions() {
    string name = askFileName("\nEnter file name: ");
    if (name.empty()) return;

    struct stat st;
    if (stat(name.c_str(), &st) == -1) {
        cout << "\nError: Cannot read '" << name << "': " << strerror(errno) << endl;
        return;
    }
    cout << "\nCurrent Permissions: " << permToOctal(st.st_mode) << endl;

    string modeText = askInput("Enter new permissions (3 octal digits, e.g. 755): ");
    if (!isValidOctalMode(modeText)) {
        cout << "\nError: Invalid permission. Enter exactly 3 digits, each from 0 to 7.\n";
        return;
    }
    applyMode(name, modeText);
}

// Apply one of the common presets: 755, 644, 700
void applyPreset() {
    string name = askFileName("\nEnter file name: ");
    if (name.empty()) return;
    if (!pathExists(name)) {
        cout << "\nError: '" << name << "' does not exist.\n";
        return;
    }

    cout << "\n1. 755 (rwxr-xr-x)  owner full, others read+execute\n";
    cout << "2. 644 (rw-r--r--)  owner read+write, others read only\n";
    cout << "3. 700 (rwx------)  owner full, nobody else\n\n";
    cout << "Enter preset: ";
    int p = readChoice();

    if (p == 1) applyMode(name, "755");
    else if (p == 2) applyMode(name, "644");
    else if (p == 3) applyMode(name, "700");
    else cout << "\nInvalid choice! Please enter 1, 2 or 3.\n";
}

// Explains read, write and execute permissions
void explainPermissions() {
    cout << "\n-------- PERMISSIONS EXPLAINED --------\n\n";
    cout << "r (read,    value 4): view file contents / list directory contents\n";
    cout << "w (write,   value 2): modify file / create or delete files in a directory\n";
    cout << "x (execute, value 1): run file as a program / enter a directory\n\n";
    cout << "Three digits = Owner, Group, Others. Each digit is the sum of r+w+x.\n";
    cout << "  755 = rwx r-x r-x   644 = rw- r-- r--   700 = rwx --- ---\n";
}

// Sub-menu for Module 7
void filePermissions() {
    int choice = 0;
    while (choice != 5) {
        cout << "\n-------- FILE PERMISSIONS --------\n\n";
        cout << "1. Display Current Permissions\n";
        cout << "2. Change Permissions (custom)\n";
        cout << "3. Apply Preset (755 / 644 / 700)\n";
        cout << "4. Explain Read, Write, Execute\n";
        cout << "5. Back to Main Menu\n\n";
        cout << "Enter choice: ";
        choice = readChoice();

        switch (choice) {
            case 1: showPermissions();    break;
            case 2: changePermissions();  break;
            case 3: applyPreset();        break;
            case 4: explainPermissions(); break;
            case 5: break;
            default: cout << "\nInvalid choice! Please enter a number from 1 to 5.\n";
        }
    }
}

// ---------- Module stubs (will be filled one by one) ----------
void integrationChallenge() {
    string dir = "StudentRecords";
    string file = "StudentRecords/student.txt";
    string backup = "StudentRecords/student_backup.txt";

    struct stat st;

    if (stat(dir.c_str(), &st) == -1) {
        if (mkdir(dir.c_str(), 0755) == -1) {
            cout << "Directory creation failed.\n";
            return;
        }
    } else if (!S_ISDIR(st.st_mode)) {
        cout << "StudentRecords is not a directory.\n";
        return;
    }

    if (stat(file.c_str(), &st) == -1) {
        ofstream out(file.c_str());
        if (!out) {
            cout << "File creation failed.\n";
            return;
        }
        out << "Student Records\nStudent Name: Test Student\n";
        out.close();
    }

    if (chmod(file.c_str(), 0644) == -1) {
        cout << "chmod failed.\n";
        return;
    }

    cout << "\nStudentRecords directory ready.\n";
    cout << "student.txt permissions set to 644.\n";

    pid_t child = fork();

    if (child == -1) {
        cout << "fork failed.\n";
        return;
    }

    if (child == 0) {
        cout << "\n[Child] Executing cat using exec...\n" << flush;
        execlp("cat", "cat", file.c_str(), (char *) NULL);
        _exit(127);
    }

    int status;
    waitpid(child, &status, 0);
    cout << "\n[Parent] Child process finished.\n";
    cout << "Result: " << describeStatus(status) << endl;

    ifstream in(file.c_str(), ios::binary);
    ofstream out(backup.c_str(), ios::binary);

    if (in && out) {
        out << in.rdbuf();
        cout << "Backup created: " << backup << endl;
    } else {
        cout << "Backup creation failed.\n";
    }

    cout << "\nIntegration Challenge completed.\n";
}
void permissionAnalyzer() {
    string name = askInput("Enter file name: ");
    if (!isSafeFileName(name)) {
        cout << "Invalid file name.\n";
        return;
    }

    struct stat st;
    if (stat(name.c_str(), &st) == -1) {
        cout << "File not found: " << strerror(errno) << endl;
        return;
    }

    cout << "\n-------- PERMISSION ANALYZER --------\n";
    cout << "Owner: "
         << ((st.st_mode & S_IRUSR) ? 'r' : '-')
         << ((st.st_mode & S_IWUSR) ? 'w' : '-')
         << ((st.st_mode & S_IXUSR) ? 'x' : '-') << endl;

    cout << "Group: "
         << ((st.st_mode & S_IRGRP) ? 'r' : '-')
         << ((st.st_mode & S_IWGRP) ? 'w' : '-')
         << ((st.st_mode & S_IXGRP) ? 'x' : '-') << endl;

    cout << "Others: "
         << ((st.st_mode & S_IROTH) ? 'r' : '-')
         << ((st.st_mode & S_IWOTH) ? 'w' : '-')
         << ((st.st_mode & S_IXOTH) ? 'x' : '-') << endl;
}

void multipleChildManagement() {
    cout << "\n-------- MULTIPLE CHILD MANAGEMENT --------\n";
    cout << flush;
    pid_t children[3] = {-1, -1, -1};

    for (int i = 0; i < 3; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            cout << "Child " << i + 1 << " PID: " << getpid()
                 << ", exit code: " << i + 1 << endl << flush;
            _exit(i + 1);
        }
        if (pid > 0) children[i] = pid;
        else cout << "Fork failed: " << strerror(errno) << endl;
    }

    for (int i = 0; i < 3; i++) {
        if (children[i] > 0) {
            int status = 0;
            if (waitpid(children[i], &status, 0) > 0) {
                cout << "Child " << i + 1 << ": ";
                if (WIFEXITED(status))
                    cout << "Exit code = " << WEXITSTATUS(status) << endl;
                else
                    cout << "Abnormal termination\n";
            }
        }
    }
}

void advancedFeatures() {
    int choice = 0;
    while (choice != 4) {
        cout << "\n-------- ADVANCED FEATURES --------\n";
        cout << "1. Permission Analyzer\n";
        cout << "2. Multiple Child Management\n";
        cout << "3. Integration Challenge\n";
        cout << "4. Back to Main Menu\n";
        cout << "Enter choice: ";
        choice = readChoice();

        switch (choice) {
            case 1: permissionAnalyzer(); pauseScreen(); break;
            case 2: multipleChildManagement(); pauseScreen(); break;
            case 3: integrationChallenge(); pauseScreen(); break;
            case 4: break;
            default: cout << "Invalid choice! Enter 1, 2, 3 or 4.\n";
        }
    }
}

void showMenu() {
    cout << "\n========================================\n";
    cout << "  LINUX SYSTEM ADMINISTRATION TOOLKIT\n";
    cout << "========================================\n\n";
    cout << "1. System Information\n";
    cout << "2. Process Monitoring\n";
    cout << "3. File and Directory Management\n";
    cout << "4. Process Creation (fork)\n";
    cout << "5. Process Execution (exec)\n";
    cout << "6. Process Termination and Synchronization\n";
    cout << "7. File Permissions Management\n";
    cout << "8. Advanced Features\n";
    cout << "9. Exit\n\n";
    cout << "Enter your choice: ";
}

int main() {
    int choice = 0;
    while (choice != 9) {
        showMenu();
        choice = readChoice();

        switch (choice) {
            case 1: systemInfo();        pauseScreen(); break;
            case 2: processMonitoring();                break;
            case 3: fileManagement();                   break;
            case 4: processCreation();   pauseScreen(); break;
            case 5: processExecution();                 break;
            case 6: processSync();                      break;
            case 7: filePermissions();                  break;
            case 8: advancedFeatures();  pauseScreen(); break;
            case 9: cout << "\nGoodbye!\n"; break;
            default:
                cout << "\nInvalid choice! Please enter a number from 1 to 9.\n";
        }
    }
    return 0;
}
