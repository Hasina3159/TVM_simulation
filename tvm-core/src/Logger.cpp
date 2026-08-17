#include "Logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace tvm::core {

namespace {
std::string horodatageActuel() {
    const auto maintenant = std::chrono::system_clock::now();
    const std::time_t maintenantT = std::chrono::system_clock::to_time_t(maintenant);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&maintenantT), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}
} // namespace

void Logger::surChangementEtat(const std::string& etatPrecedent, const std::string& nouvelEtat) {
    std::cout << "[" << horodatageActuel() << "] Transition " << etatPrecedent
              << " -> " << nouvelEtat << '\n';
}

} // namespace tvm::core
