#include "Ime.hpp"

namespace spatialui::tensor {
// Keep Runtime's GLFW character callback active with no platform preedit bridge.
struct Ime::Impl {};
Ime::Ime(glass::Runtime&):p_(std::make_unique<Impl>()){}
Ime::~Ime()=default;
bool Ime::active()const{return false;}
void Ime::focus(bool){}
void Ime::pump(){}
std::vector<std::pair<bool,std::string>> Ime::take(){return {};}
}
