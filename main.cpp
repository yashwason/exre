#include <iostream>
#include <mach/mach.h>
#include <thread>
#include <chrono>
#include <unistd.h>
#include <sys/proc.h>
#include <sys/proc_info.h>
#include <libproc.h>
#include "processLister.h"

int main()
{
    int currentPID = getpid();
    std::cout << "*** Running as Process #" << currentPID << " ***\n";

    // Get the host port
    host_t host = mach_host_self();

    // Prepare output buffer
    host_cpu_load_info_data_t cpuInfo;
    mach_msg_type_number_t machMsgType = HOST_CPU_LOAD_INFO_COUNT;

    kern_return_t kr = host_statistics(
        host,
        HOST_CPU_LOAD_INFO,
        reinterpret_cast<host_info_t>(&cpuInfo),
        &machMsgType);

    if (kr != KERN_SUCCESS)
    {
        std::cerr << "host_statistics cpu info failed: " << mach_error_string(kr) << "\n";
        return 1;
    }

    // Values are ticks since boot
    natural_t user = cpuInfo.cpu_ticks[CPU_STATE_USER];
    natural_t system = cpuInfo.cpu_ticks[CPU_STATE_SYSTEM];
    natural_t idle = cpuInfo.cpu_ticks[CPU_STATE_IDLE];
    natural_t nice = cpuInfo.cpu_ticks[CPU_STATE_NICE];

    std::cout << "\nCPULoadInfo:\n"
              << "user=" << user << "\n"
              << "system=" << system << "\n"
              << "idle=" << idle << "\n"
              << "nice=" << nice << "\n";

    host_basic_info_data_t basicInfo;
    machMsgType = HOST_BASIC_INFO_COUNT;

    kr = host_statistics(host, HOST_BASIC_INFO, reinterpret_cast<host_info_t>(&basicInfo), &machMsgType);

    if (kr != KERN_SUCCESS)
    {
        std::cerr << "host_statistics basic info failed: " << mach_error_string(kr) << "\n";
        return 1;
    }

    std::cout << "\nBasicInfo:\n"
              << "avail_cpus=" << basicInfo.avail_cpus << "\n"
              << "cpu_threadtype=" << basicInfo.cpu_threadtype << "\n"
              << "cpu_type=" << basicInfo.cpu_type << "\n"
              << "cpu_subtype=" << basicInfo.cpu_subtype << "\n"
              << "logical_cpu=" << basicInfo.logical_cpu << "\n"
              << "logical_cpu_max=" << basicInfo.logical_cpu_max << "\n"
              << "max_cpus=" << basicInfo.max_cpus << "\n"
              << "max_mem=" << basicInfo.max_mem << "\n"
              << "memory_size=" << basicInfo.memory_size << "\n"
              << "physical_cpu=" << basicInfo.physical_cpu << "\n"
              << "physical_cpu_max=" << basicInfo.physical_cpu_max << "\n";

    std::vector<ProcessInfo> processes = getProcessList();

    std::cout << "Running Processes:" << std::endl;
    for (const auto &p : processes)
    {
        std::cout << "PID: " << p.pid << ", Name: " << p.name << "\n";
    }

    return 0;
}