#include <iostream>
#include <mach/mach.h>
#include <thread>
#include <chrono>
#include <unistd.h>
#include <sys/proc.h>
#include <sys/proc_info.h>
#include <libproc.h>
#include "processLister.h"

bool getCPUTicksInfo(natural_t &userTicks,
                     natural_t &systemTicks,
                     natural_t &idleTicks,
                     natural_t &niceTicks)
{
    host_t host = mach_host_self();

    host_cpu_load_info_data_t cpuInfo;
    mach_msg_type_number_t cpuLoadInfoCountMsg = HOST_CPU_LOAD_INFO_COUNT;

    kern_return_t kr = host_statistics(
        host,
        HOST_CPU_LOAD_INFO,
        reinterpret_cast<host_info_t>(&cpuInfo),
        &cpuLoadInfoCountMsg);

    if (kr != KERN_SUCCESS)
    {
        std::cerr << "host_statistics cpu info failed: " << mach_error_string(kr) << "\n";
        return false;
    }

    // Values are ticks since boot
    userTicks = cpuInfo.cpu_ticks[CPU_STATE_USER];
    systemTicks = cpuInfo.cpu_ticks[CPU_STATE_SYSTEM];
    idleTicks = cpuInfo.cpu_ticks[CPU_STATE_IDLE];
    niceTicks = cpuInfo.cpu_ticks[CPU_STATE_NICE];

    return true;
}

float getCPUUsagePercentage(natural_t &prevRecordedUserTicks,
                            natural_t &prevRecordedSystemTicks,
                            natural_t &prevRecordedIdleTicks,
                            natural_t &prevRecordedNiceTicks)
{
    natural_t userTicks;
    natural_t systemTicks;
    natural_t idleTicks;
    natural_t niceTicks;

    bool success = getCPUTicksInfo(userTicks, systemTicks, idleTicks, niceTicks);

    if (!success)
    {
        return -1;
    }

    natural_t userTicksDelta = userTicks - prevRecordedUserTicks;
    natural_t systemTicksDelta = systemTicks - prevRecordedSystemTicks;
    natural_t idleTicksDelta = idleTicks - prevRecordedIdleTicks;
    natural_t niceTicksDelta = niceTicks - prevRecordedNiceTicks;

    natural_t workTicksDelta = userTicksDelta + systemTicksDelta + niceTicksDelta;
    natural_t totalTicksDelta = workTicksDelta + idleTicksDelta;

    float cpuUsagePercentage = (static_cast<float>(workTicksDelta) / totalTicksDelta) * 100;

    prevRecordedUserTicks = userTicks;
    prevRecordedSystemTicks = systemTicks;
    prevRecordedIdleTicks = idleTicks;
    prevRecordedNiceTicks = niceTicks;

    return cpuUsagePercentage;
}

int main()
{
    int currentPID = getpid();
    std::cout << "*** Running as Process #" << currentPID << " ***\n";

    // Get the host port
    host_t host = mach_host_self();

    host_basic_info_data_t basicInfo;
    mach_msg_type_number_t machMsgType = HOST_BASIC_INFO_COUNT;

    kern_return_t kr = host_statistics(host, HOST_BASIC_INFO, reinterpret_cast<host_info_t>(&basicInfo), &machMsgType);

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

    natural_t prevRecordedUserTicks;
    natural_t prevRecordedSystemTicks;
    natural_t prevRecordedIdleTicks;
    natural_t prevRecordedNiceTicks;

    // Perform an initial read to establish a baseline before the loop
    if (!getCPUTicksInfo(prevRecordedUserTicks, prevRecordedSystemTicks, prevRecordedIdleTicks, prevRecordedNiceTicks))
    {
        std::cerr << "Failed to get initial CPU ticks." << std::endl;
        return 1;
    }

    while (true)
    {
        // Wait for a second before the next measurement
        std::this_thread::sleep_for(std::chrono::seconds(1));

        float cpuUsagePercentage = getCPUUsagePercentage(prevRecordedUserTicks, prevRecordedSystemTicks, prevRecordedIdleTicks, prevRecordedNiceTicks);

        if (cpuUsagePercentage < 0)
        {
            // Error occurred in getCPUUsagePercentage
            std::cerr << "Error calculating CPU usage." << std::endl;
            continue; // Skip this iteration
        }

        std::cout << "\nCPU Usage: " << cpuUsagePercentage << "%";
    }

    return 0;
}