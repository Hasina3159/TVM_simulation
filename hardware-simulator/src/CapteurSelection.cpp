#include "CapteurSelection.hpp"

#include <cstdlib>
#include <sstream>

namespace tvm::hardware {

const std::vector<std::string> CapteurSelection::destinationsPossibles_ = {
    "Antananarivo-Tamatave",
    "Antananarivo-Fianarantsoa",
    "Antananarivo-Mahajanga",
    "Antananarivo-Antsirabe"
};

std::string CapteurSelection::topic() const {
    return "tvm/hardware/selection";
}

std::string CapteurSelection::genererPayload() {
    const auto& destination = destinationsPossibles_[std::rand() % destinationsPossibles_.size()];
    std::ostringstream oss;
    oss << R"({"destination":")" << destination << R"("})";
    return oss.str();
}

} // namespace tvm::hardware
