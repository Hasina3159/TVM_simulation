#include "CapteurCarte.hpp"

#include <sstream>

namespace tvm::hardware {

std::string CapteurCarte::topic() const {
    return "tvm/hardware/carte";
}

std::string CapteurCarte::genererPayload() {
    ++compteurCarte_;
    std::ostringstream oss;
    oss << R"({"type":"bancaire","id":"CARD-)" << compteurCarte_ << R"("})";
    return oss.str();
}

} // namespace tvm::hardware
