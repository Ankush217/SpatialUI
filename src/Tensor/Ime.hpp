#pragma once
#include <utility>
#include <vector>
#include "SpatialUI/Glass/Runtime.hpp"
namespace spatialui::tensor {
class Ime {
 struct Impl;std::unique_ptr<Impl> p_;
public:
 explicit Ime(glass::Runtime&);
 ~Ime();
 void focus(bool active);
 [[nodiscard]] bool active()const;
 void pump();
 std::vector<std::pair<bool,std::string>> take();
};
}
