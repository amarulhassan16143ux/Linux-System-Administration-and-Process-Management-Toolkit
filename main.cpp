#include <sys/wait.h>
#include <iostream>
#include <cstdlib>
#include <limits>
#include <string>
#include <cstdio>
#include <unistd.h>
#include <signal.h>
#include <cerrno>
#include <cctype>
#include <sys/stat.h>
#include <fstream>
#include <filesystem>
#include <iomanip>

using namespace std;
namespace fs = std::filesystem;

// Run Linux commands and display output
void runCommand(const string& command) {
    FILE* pipe = popen(command.c_str(), "r");

    if (!pipe) {
        cout << "Error: Unable to execute command.\n";
        return;
    }

    char buffer[256];

    while (fgets(buffer, sizeof(buffer), pipe)) {
        cout << buffer;
    }

    pclose(pipe);
}

// Validate simple filenames to keep operations in project folder
bool validFileName(const string& name) {
    if (name.empty() || name == "." || name == "..")
        return false;

    if (name.find('/') != string::npos ||
        name.find('\\') != string::npos)
        return false;

    return true;
}

// MODULE 1: SYSTEM INFORMATION
void systemInformation() {
    cout << "\n===== SYSTEM INFORMATION =====\n";

    cout << "\nUsername:\n";
    runCommand("whoami");

    cout << "\nOperating System:\n";
    runCommand("uname -s");

    cout << "\nCurrent Date and Time:\n";
    runCommand("date");

    cout << "\nCPU Information:\n";
    runCommand("lscpu | grep -E 'Model name|CPU(s):' | head -2");

    cout << "\nMemory Usage:\n";
    runCommand("free -h");

    cout << "\nDisk Usage:\n";
    runCommand("df -h .");

    cout << "\nSystem Uptime:\n";
    runCommand("uptime -p");

    cout << "\nSystem information displayed successfully!\n";
}

// Validate process name
bool validProcessName(const string& name) {
    if (name.empty() || name.length() > 15)
        return false;

    for (char c : name) {
        if (!isalnum(static_cast<unsigned char>(c)) &&
            c != '_' && c != '-' && c != '.')
            return false;
    }

    return true;
}

// MODULE 2: PROCESS MONITORING
void processMonitoring() {
    int choice;

    while (true) {
        cout << "\n===== PROCESS MONITORING =====\n";
        cout << "1. Display Running Processes\n";
        cout << "2. Search for a Process\n";
        cout << "3. Terminate a Process\n";
        cout << "4. Return to Main Menu\n";
        cout << "Enter choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid input!\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        if (choice == 1) {
            cout << "\nRunning Processes:\n";
            runCommand("ps -eo pid,comm --sort=pid");
        }

        else if (choice == 2) {
            string name;

            cout << "Enter process name: ";
            cin >> name;

            if (!validProcessName(name)) {
                cout << "Invalid process name!\n";
                continue;
            }

            string command = "pgrep -a -x -- '" + name + "'";
            FILE* pipe = popen(command.c_str(), "r");

            if (!pipe) {
                cout << "Unable to search processes.\n";
                continue;
            }

            char buffer[256];
            bool found = false;

            while (fgets(buffer, sizeof(buffer), pipe)) {
                cout << buffer;
                found = true;
            }

            pclose(pipe);

            if (found)
                cout << "Process found successfully!\n";
            else
                cout << "Process not found.\n";
        }

        else if (choice == 3) {
            int pid;

            cout << "Enter PID to terminate: ";

            if (!(cin >> pid)) {
                cout << "Invalid PID!\n";
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                continue;
            }

            if (pid <= 1 || pid == getpid()) {
                cout << "Invalid or protected PID.\n";
                continue;
            }

            if (kill(pid, 0) == -1) {
                if (errno == ESRCH)
                    cout << "Process does not exist.\n";
                else if (errno == EPERM)
                    cout << "Permission denied.\n";
                else
                    perror("Process check failed");

                continue;
            }

            if (kill(pid, SIGTERM) == 0)
                cout << "Termination signal sent successfully!\n";
            else
                perror("Unable to terminate process");
        }

        else if (choice == 4) {
            break;
        }

        else {
            cout << "Invalid choice!\n";
        }
    }
}

// MODULE 3: FILE AND DIRECTORY MANAGEMENT
void fileManagement() {
    int choice;

    while (true) {
        cout << "\n===== FILE AND DIRECTORY MANAGEMENT =====\n";
        cout << "1. Create File\n";
        cout << "2. Create Directory\n";
        cout << "3. List Directory Contents\n";
        cout << "4. Copy File\n";
        cout << "5. Rename or Move File\n";
        cout << "6. Delete File\n";
        cout << "7. Display File Information\n";
        cout << "8. Return to Main Menu\n";

        cout << "\nEnter choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid input! Enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        string name, destination;
        fs::path sourcePath, destinationPath;

        // Create file
        if (choice == 1) {
            cout << "Enter file name: ";
            cin >> name;

            if (!validFileName(name)) {
                cout << "Invalid file name!\n";
                continue;
            }

            if (fs::exists(name)) {
                cout << "File already exists!\n";
                continue;
            }

            ofstream file(name);

            if (file) {
                file.close();
                cout << "File created successfully!\n";
            }
            else {
                cout << "Error creating file!\n";
            }
        }

        // Create directory
        else if (choice == 2) {
            cout << "Enter directory name: ";
            cin >> name;

            if (!validFileName(name)) {
                cout << "Invalid directory name!\n";
                continue;
            }

            if (fs::create_directory(name))
                cout << "Directory created successfully!\n";
            else
                cout << "Directory already exists or creation failed!\n";
        }

        // List directory contents
        else if (choice == 3) {
            cout << "\nDirectory Contents:\n";

            try {
                for (const auto& entry : fs::directory_iterator(".")) {
                    cout << (entry.is_directory() ? "[DIR]  " : "[FILE] ");
                    cout << entry.path().filename().string() << '\n';
                }
            }
            catch (const fs::filesystem_error& e) {
                cout << "Error listing directory: " << e.what() << '\n';
            }
        }

        // Copy file
        else if (choice == 4) {
            cout << "Enter source file name: ";
            cin >> name;

            cout << "Enter destination file name: ";
            cin >> destination;

            if (!validFileName(name) || !validFileName(destination)) {
                cout << "Invalid file name!\n";
                continue;
            }

            sourcePath = name;
            destinationPath = destination;

            if (!fs::is_regular_file(sourcePath)) {
                cout << "Source file does not exist!\n";
                continue;
            }

            if (fs::exists(destinationPath)) {
                cout << "Destination already exists!\n";
                continue;
            }

            try {
                fs::copy_file(sourcePath, destinationPath);
                cout << "File copied successfully!\n";
            }
            catch (const fs::filesystem_error& e) {
                cout << "Copy failed: " << e.what() << '\n';
            }
        }

        // Rename or move file
        else if (choice == 5) {
            cout << "Enter current file name: ";
            cin >> name;

            cout << "Enter new file name: ";
            cin >> destination;

            if (!validFileName(name) || !validFileName(destination)) {
                cout << "Invalid file name!\n";
                continue;
            }

            sourcePath = name;
            destinationPath = destination;

            if (!fs::exists(sourcePath)) {
                cout << "Source does not exist!\n";
                continue;
            }

            if (fs::exists(destinationPath)) {
                cout << "Destination already exists!\n";
                continue;
            }

            try {
                fs::rename(sourcePath, destinationPath);
                cout << "File renamed or moved successfully!\n";
            }
            catch (const fs::filesystem_error& e) {
                cout << "Rename failed: " << e.what() << '\n';
            }
        }

        // Delete file
        else if (choice == 6) {
            cout << "Enter file name to delete: ";
            cin >> name;

            if (!validFileName(name)) {
                cout << "Invalid file name!\n";
                continue;
            }

            if (!fs::is_regular_file(name)) {
                cout << "File does not exist or is not a regular file!\n";
                continue;
            }

            if (fs::remove(name))
                cout << "File deleted successfully!\n";
            else
                cout << "Unable to delete file!\n";
        }

        // Display file information
        else if (choice == 7) {
            cout << "Enter file name: ";
            cin >> name;

            if (!validFileName(name)) {
                cout << "Invalid file name!\n";
                continue;
            }

            struct stat fileInfo;

            if (stat(name.c_str(), &fileInfo) == 0) {
                cout << "\n===== FILE INFORMATION =====\n";
                cout << "File Name: " << name << '\n';
                cout << "File Size: " << fileInfo.st_size << " bytes\n";
                cout << "Permissions: " << oct
                     << (fileInfo.st_mode & 0777) << dec << '\n';
                cout << "Last Modified: "
                     << ctime(&fileInfo.st_mtime);
            }
            else {
                perror("Unable to get file information");
            }
        }

        else if (choice == 8) {
            break;
        }

        else {
            cout << "Invalid choice! Select between 1 and 8.\n";
        }
    }
}

// MODULE 4: PROCESS CREATION USING fork()

void processCreation() {
    cout << "\n===== PROCESS CREATION USING FORK =====\n";

    cout << "Parent PID: " << getpid() << endl;
    cout << "\nCreating two child processes...\n";

    for (int i = 1; i <= 2; i++) {

        pid_t pid = fork();

        if (pid < 0) {
            perror("Fork failed");
            continue;
        }

        if (pid == 0) {
            // Child process
            cout << "\nChild " << i << " PID: "
                 << getpid() << endl;

            cout << "Child " << i
                 << ": Performing its task...\n";

            if (i == 1) {
                cout << "Child 1: Calculating sum of numbers.\n";
                int sum = 0;

                for (int j = 1; j <= 10; j++) {
                    sum += j;
                }

                cout << "Child 1: Sum = " << sum << endl;
            }
            else {
                cout << "Child 2: Displaying numbers.\n";

                for (int j = 1; j <= 5; j++) {
                    cout << j << " ";
                }

                cout << endl;
            }

            cout << "Child " << i
                 << ": Task completed.\n";

            _exit(0);
        }

        // Parent process continues the loop
    }

    // Parent waits for both children
    int completed = 0;

    while (completed < 2) {
        int status;
        pid_t child = wait(&status);

        if (child > 0) {
            if (WIFEXITED(status)) {
                cout << "\nParent: Child PID " << child
                     << " completed with exit status "
                     << WEXITSTATUS(status) << endl;
            }

            completed++;
        }
        else {
            if (errno == EINTR)
                continue;

            perror("wait failed");
            break;
        }
    }

    cout << "\nParent: Both child processes completed.\n";
}

// MODULE 5: PROCESS EXECUTION USING exec()

void processExecution() {
    cout << "\n===== PROCESS EXECUTION =====\n";

    pid_t pid = fork();

    if (pid < 0) {
        perror("Fork failed");
        return;
    }

    if (pid == 0) {
        // Child process
        cout << "\nBefore exec() call\n";
        cout << "Executing another Linux program...\n";
        cout.flush();

        // Execute the Linux echo program
        execlp("echo", "echo",
               "Hello from the executed program!",
               (char*)nullptr);

        // This statement runs only if exec fails
        perror("exec failed");
        _exit(1);
    }

    // Parent process
    int status;

    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid failed");
        return;
    }

    if (WIFEXITED(status)) {
        cout << "\nParent: Child execution finished.\n";
        cout << "Child Exit Status: "
             << WEXITSTATUS(status) << endl;
    }
}

// MODULE 6: PROCESS TERMINATION AND SYNCHRONIZATION

void processSynchronization() {
    int choice;

    while (true) {
        cout << "\n===== PROCESS TERMINATION AND SYNCHRONIZATION =====\n";
        cout << "1. Demonstrate exit(0) and exit(1)\n";
        cout << "2. Demonstrate wait() and waitpid()\n";
        cout << "3. Demonstrate Orphan Process\n";
        cout << "4. Demonstrate Zombie Process\n";
        cout << "5. Return to Main Menu\n";

        cout << "\nEnter choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid input! Enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        // Demonstrate exit(0) and exit(1)
        if (choice == 1) {
            int exitCode;

            cout << "Enter exit code (0 or 1): ";

            if (!(cin >> exitCode) ||
                (exitCode != 0 && exitCode != 1)) {
                cout << "Enter only 0 or 1.\n";
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                continue;
            }

            pid_t pid = fork();

            if (pid == 0) {
                cout << "Child: Performing task...\n" << flush;

                if (exitCode == 0)
                    exit(0);
                else
                    exit(1);
            }
            else if (pid > 0) {
                int status;

                waitpid(pid, &status, 0);

                if (WIFEXITED(status)) {
                    cout << "Parent: Child terminated.\n";
                    cout << "Child Exit Status: "
                         << WEXITSTATUS(status) << endl;
                }
            }
            else {
                perror("Fork failed");
            }
        }

        // Demonstrate wait() and waitpid()
        else if (choice == 2) {
            pid_t pid = fork();

            if (pid == 0) {
                cout << "Child: Performing task...\n" << flush;
                sleep(2);
                cout << "Child: Task completed.\n" << flush;
                exit(0);
            }
            else if (pid > 0) {
                cout << "Parent: Waiting for child using wait()...\n";

                int status;
                pid_t result = wait(&status);

                if (result > 0 && WIFEXITED(status)) {
                    cout << "Parent: Child process finished.\n";
                    cout << "Child Exit Status: "
                         << WEXITSTATUS(status) << endl;
                }

                // Demonstrate waitpid() with another child
                pid_t second = fork();

                if (second == 0) {
                    cout << "Second Child: Performing task...\n" << flush;
                    exit(1);
                }
                else if (second > 0) {
                    waitpid(second, &status, 0);

                    if (WIFEXITED(status)) {
                        cout << "Parent: Second child finished.\n";
                        cout << "Second Child Exit Status: "
                             << WEXITSTATUS(status) << endl;
                    }
                }
                else {
                    perror("Second fork failed");
                }
            }
            else {
                perror("Fork failed");
            }
        }

        // Demonstrate orphan process
        else if (choice == 3) {
            cout << "\n===== ORPHAN PROCESS =====\n";

            pid_t pid = fork();

            if (pid == 0) {
                pid_t grandchild = fork();

                if (grandchild == 0) {
                    cout << "Child: Initial Parent PID: "
                         << getppid() << endl;

                    sleep(3);

                    cout << "Orphan: New Parent PID: "
                         << getppid() << endl;

                    cout << "Orphan process completed.\n" << flush;
                    _exit(0);
                }
                else if (grandchild > 0) {
                    cout << "Intermediate child: Exiting now.\n" << flush;
                    _exit(0);
                }
                else {
                    perror("Grandchild fork failed");
                    _exit(1);
                }
            }
            else if (pid > 0) {
                int status;
                waitpid(pid, &status, 0);

                cout << "Parent: Intermediate child finished.\n";
                cout << "The grandchild becomes an orphan.\n";
            }
            else {
                perror("Fork failed");
            }
        }

        // Demonstrate zombie process
        else if (choice == 4) {
            cout << "\n===== ZOMBIE PROCESS =====\n";

            pid_t pid = fork();

            if (pid == 0) {
                cout << "Child: Performing task...\n" << flush;
                _exit(0);
            }
            else if (pid > 0) {
                cout << "Parent: Child has terminated.\n";
                cout << "Parent: Delaying wait to demonstrate zombie.\n";

                sleep(2);

                char command[100];
                snprintf(command, sizeof(command),
                         "ps -o pid,ppid,state,comm -p %d", pid);

                cout << "\nProcess Status:\n";
                runCommand(command);

                int status;
                waitpid(pid, &status, 0);

                cout << "Parent: Zombie process cleaned up using waitpid().\n";
            }
            else {
                perror("Fork failed");
            }
        }

        else if (choice == 5) {
            break;
        }

        else {
            cout << "Invalid choice! Select between 1 and 5.\n";
        }
    }
}

// MODULE 7: FILE PERMISSIONS MANAGEMENT

void filePermissions() {
    cout << "Current directory: "
     << filesystem::current_path() << endl;
    int choice;

    while (true) {
        cout << "\n===== FILE PERMISSIONS MANAGEMENT =====\n";
        cout << "1. Display Current Permissions\n";
        cout << "2. Change File Permissions\n";
        cout << "3. Explain Read, Write and Execute\n";
        cout << "4. Return to Main Menu\n";

        cout << "\nEnter choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid input! Enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        string filename;

        if (choice == 1 || choice == 2) {
            cout << "Enter file name: ";
            cin >> filename;

            if (!validFileName(filename)) {
                cout << "Invalid file name!\n";
                continue;
            }

            struct stat fileInfo;

            if (stat(filename.c_str(), &fileInfo) == -1) {
                perror("Unable to access file");
                continue;
            }

            if (!S_ISREG(fileInfo.st_mode)) {
                cout << "Please select a regular file.\n";
                continue;
            }

            if (choice == 1) {
                cout << "\nCurrent Permissions: "
                     << oct << setfill('0') << setw(3)
                     << (fileInfo.st_mode & 0777)
                     << dec << setfill(' ') << endl;
            }

            else if (choice == 2) {
                string permission;

                cout << "Enter new permissions (755, 644, 700): ";
                cin >> permission;

                if (permission != "755" &&
                    permission != "644" &&
                    permission != "700") {
                    cout << "Invalid permissions! Use 755, 644 or 700.\n";
                    continue;
                }

                mode_t mode = 0;

                for (char digit : permission) {
                    mode = mode * 8 + (digit - '0');
                }

                if (chmod(filename.c_str(), mode) == 0) {
                    cout << "Permissions updated successfully!\n";

                    if (stat(filename.c_str(), &fileInfo) == 0) {
                        cout << "New Permissions: "
                             << oct << setfill('0') << setw(3)
                             << (fileInfo.st_mode & 0777)
                             << dec << setfill(' ') << endl;
                    }
                }
                else {
                    perror("Permission change failed");
                }
            }
        }

        else if (choice == 3) {
            cout << "\n===== PERMISSION EXPLANATION =====\n";
            cout << "Read (4): Allows reading a file.\n";
            cout << "Write (2): Allows modifying a file.\n";
            cout << "Execute (1): Allows executing a file.\n";

            cout << "\nExamples:\n";
            cout << "755: Owner has rwx, group and others have r-x.\n";
            cout << "644: Owner has rw-, group and others have r--.\n";
            cout << "700: Only owner has rwx permissions.\n";
        }

        else if (choice == 4) {
            break;
        }

        else {
            cout << "Invalid choice! Select between 1 and 4.\n";
        }
    }
}

// MODULE 8: ADVANCED FEATURES

// Record operations with date and time
void logOperation(const string& message) {
    ofstream file("execution_log.txt", ios::app);

    if (!file) {
        cout << "Unable to open execution log.\n";
        return;
    }

    time_t now = time(nullptr);
    tm* localTime = localtime(&now);

    if (localTime != nullptr) {
        file << put_time(localTime, "%Y-%m-%d %H:%M:%S")
             << " - " << message << endl;
    }
}

// Feature 1: View Execution Log
void viewExecutionLog() {
    cout << "\n===== EXECUTION LOG =====\n";

    ifstream file("execution_log.txt");
    string line;

    if (!file) {
        cout << "No execution log found.\n";
        return;
    }

    while (getline(file, line)) {
        cout << line << endl;
    }
}

// Feature 2: Permission Analyzer
void permissionAnalyzer() {
    string filename;

    cout << "Enter file name: ";
    cin >> filename;

    if (!validFileName(filename)) {
        cout << "Invalid file name.\n";
        return;
    }

    struct stat info {};

    if (stat(filename.c_str(), &info) == -1) {
        perror("File information error");
        return;
    }

    cout << "\nPermission Analysis for: " << filename << endl;

    cout << "Owner: "
         << ((info.st_mode & S_IRUSR) ? 'r' : '-')
         << ((info.st_mode & S_IWUSR) ? 'w' : '-')
         << ((info.st_mode & S_IXUSR) ? 'x' : '-') << endl;

    cout << "Group: "
         << ((info.st_mode & S_IRGRP) ? 'r' : '-')
         << ((info.st_mode & S_IWGRP) ? 'w' : '-')
         << ((info.st_mode & S_IXGRP) ? 'x' : '-') << endl;

    cout << "Others: "
         << ((info.st_mode & S_IROTH) ? 'r' : '-')
         << ((info.st_mode & S_IWOTH) ? 'w' : '-')
         << ((info.st_mode & S_IXOTH) ? 'x' : '-') << endl;

    cout << "Numeric Permission: "
         << oct << (info.st_mode & 0777) << dec << endl;

    logOperation("Analyzed permissions of " + filename);
}

// Feature 3: Integration Challenge
void runIntegrationChallenge() {
    cout << "\n===== INTEGRATION CHALLENGE =====\n";

    fs::create_directories("StudentRecords");

    ofstream record("StudentRecords/student.txt");

    if (!record) {
        cout << "Unable to create student record.\n";
        return;
    }

    record << "Student Record\n";
    record << "Created by Linux System Administration Toolkit.\n";
    record.close();

    cout << "1. StudentRecords directory created.\n";
    cout << "2. student.txt file created.\n";

    logOperation("Created StudentRecords/student.txt");

    if (chmod("StudentRecords/student.txt", 0644) == -1) {
        perror("chmod failed");
        return;
    }

    cout << "3. File permissions changed to 644.\n";

    pid_t pid = fork();

    if (pid < 0) {
        perror("Fork failed");
        return;
    }

    if (pid == 0) {
        cout << "4. Child process created.\n";
        cout.flush();

        execlp("echo", "echo",
               "Child executed successfully using exec()",
               (char*)nullptr);

        perror("Exec failed");
        _exit(1);
    }

    int status;

    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid failed");
        return;
    }

    cout << "5. Parent waited for child process.\n";

    if (WIFEXITED(status)) {
        cout << "Child exit status: "
             << WEXITSTATUS(status) << endl;
    }

    error_code ec;

    fs::copy_file(
        "StudentRecords/student.txt",
        "StudentRecords/student_backup.txt",
        fs::copy_options::overwrite_existing,
        ec
    );

    if (ec) {
        cout << "Backup failed: " << ec.message() << endl;
        return;
    }

    cout << "6. Student record backup created.\n";
    cout << "\nIntegration Challenge completed successfully!\n";

    logOperation("Completed Integration Challenge");
}

// Advanced Features Menu
void advancedFeatures() {
    int choice;

    while (true) {
        cout << "\n===== ADVANCED FEATURES =====\n";
        cout << "1. View Execution Log\n";
        cout << "2. Permission Analyzer\n";
        cout << "3. Integration Challenge\n";
        cout << "4. Return to Main Menu\n";
        cout << "Enter choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid input!\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        switch (choice) {
            case 1:
                viewExecutionLog();
                break;

            case 2:
                permissionAnalyzer();
                break;

            case 3:
                runIntegrationChallenge();
                break;

            case 4:
                return;

            default:
                cout << "Invalid choice!\n";
        }
    }
}


// MAIN APPLICATION
int main() {
    int choice;

    while (true) {
        cout << "\n========================================\n";
        cout << " LINUX SYSTEM ADMINISTRATION TOOLKIT\n";
        cout << "========================================\n";

        cout << "1. System Information\n";
        cout << "2. Process Monitoring\n";
        cout << "3. File and Directory Management\n";
        cout << "4. Process Creation (fork)\n";
        cout << "5. Process Execution (exec)\n";
        cout << "6. Process Termination and Synchronization\n";
        cout << "7. File Permissions Management\n";
        cout << "8. Advanced Features\n";
        cout << "9. Exit\n";

        cout << "\nEnter your choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid input! Please enter a number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        switch (choice) {
            case 1:
                systemInformation();
                break;

            case 2:
                processMonitoring();
                break;

            case 3:
                fileManagement();
                break;

            case 4:
                 processCreation();
                 break;

            case 5:
                 processExecution();
                 break;

            case 6:
                  processSynchronization();
                  break;

            case 7:
                  filePermissions();
                  break;

            case 8:
    advancedFeatures();
    break;
            case 9:
                cout << "Exiting application. Goodbye!\n";
                return 0;

            default:
                cout << "Invalid choice! Select between 1 and 9.\n";
        }
    }

    return 0;
}