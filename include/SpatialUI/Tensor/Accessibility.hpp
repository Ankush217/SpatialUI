#pragma once
#include "Scene.hpp"
namespace spatialui::tensor {
struct SemanticNode {Id id;Role role;std::string name;bool enabled,shown,focused,selected;uint32_t action;};
std::vector<SemanticNode> semantics(Window&);
class Accessibility {
 struct Impl;std::unique_ptr<Impl> p_;
public:
 Accessibility(Window&,std::string name);
 ~Accessibility();
 Accessibility(const Accessibility&)=delete;
 Accessibility& operator=(const Accessibility&)=delete;
 // Poll on the UI thread. A missing accessibility bus is nonfatal.
 void pump();
 [[nodiscard]] bool connected()const;
 [[nodiscard]] std::string busName()const;
};
}
