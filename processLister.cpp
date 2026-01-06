#include <iostream>
#include <vector>
#include <string>
#include <libproc.h> // Required for process information
#include <sys/sysctl.h> // Potentially useful for other system info, but libproc is primary here
#include "processLister.h"

// Define a struct to hold process information
// struct ProcessInfo {
//     int pid;
//     std::string name;
//     // Add more fields as needed, e.g., cpu_percent, memory_percent, cmdline
//     // These would require more complex calls to libproc or sysctl
// };

// Function to get a list of all running processes
std::vector<ProcessInfo> getProcessList() {
    std::vector<ProcessInfo> processes;

    // First, call proc_listpids with a NULL buffer to get the required size
    int bytes = proc_listpids(PROC_ALL_PIDS, 0, NULL, 0);
    if (bytes <= 0) {
        std::cerr << "Error getting process list size." << std::endl;
        return processes;
    }

    // Create a vector of the correct size to hold the PIDs
    std::vector<pid_t> pids(bytes / sizeof(pid_t));

    // Call proc_listpids again to fill the vector with PIDs
    bytes = proc_listpids(PROC_ALL_PIDS, 0, pids.data(), bytes);
    if (bytes <= 0) {
        std::cerr << "Error getting process list." << std::endl;
        return processes;
    }

    int num_processes = bytes / sizeof(pid_t);

    for (int i = 0; i < num_processes; ++i) {
        pid_t pid = pids[i];
        if (pid == 0) { // PID 0 is the kernel, which doesn't have a name in the same way
            continue;
        }
        struct proc_bsdinfo proc_info;
        int status = proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &proc_info, PROC_PIDTBSDINFO_SIZE);

        if (status == PROC_PIDTBSDINFO_SIZE) {
            ProcessInfo info;
            info.pid = pid;
            info.name = proc_info.pbi_name; // Process name
            processes.push_back(info);
        } else if (status == 0) {
            // Process might have exited between proc_listpids and proc_pidinfo
            // Or it's a system process that doesn't provide bsdinfo
        } else {
            // std::cerr << "Error getting info for PID " << pid << ": " << strerror(errno) << std::endl;
            // Suppress error for now as many system processes might not return info for a regular user
        }
    }

    return processes;
}