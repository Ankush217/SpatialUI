#pragma once
#include "SpatialUI/Glass/Runtime.hpp"
#include "SpatialUI/Tensor/ColorField.hpp"
#include "SpatialUI/Tensor/Vector.hpp"
#include <array>
#include <cstdint>
#include <functional>
#include <span>
#include <utility>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace spatialui::tensor {
using Id=uint32_t;            // 1-based tensor ID; zero is never an element.
using Text=uint32_t;          // Strongly scoped to this scene; zero means no text.
enum class Row : uint32_t { transform, geometry, material, input, motion, layout, content, semantics, reserved=semantics };
enum class Material : uint32_t { glass, neutral, accent, ink, opaque, outline, highContrast, solidColor, clearGlass, acrylic, paper, metal, wood, liquid, neon, hologram };
enum class Shape : uint32_t { rounded, ellipse, vectorPath, ellipsoid };
enum class Anchor : uint32_t { none, start, center, end };
enum class Align : uint32_t { left, center, right };

// This one row-major float32[8,8] tensor is the complete authoring record.
// Float cells that hold resource/action IDs must be exact small integers.
class Element {
 std::array<float,64> data_{};
public:
 Element();
 static constexpr std::size_t rows=8,cols=8;
 float& at(Row row,std::size_t col);
 [[nodiscard]] float at(Row row,std::size_t col) const;
 [[nodiscard]] const std::array<float,64>& data()const{return data_;}
};
struct Field {Row row;std::size_t column;};
namespace field {
inline constexpr Field x{Row::transform,0},y{Row::transform,1},z{Row::transform,2},yaw{Row::transform,3},pitch{Row::transform,4},roll{Row::transform,5},vectorPath{Row::transform,6},morph{Row::transform,7};
inline constexpr Field width{Row::geometry,0},height{Row::geometry,1},radius{Row::geometry,2},shape{Row::geometry,3},clipLeft{Row::geometry,4},clipTop{Row::geometry,5},clipRight{Row::geometry,6},clipBottom{Row::geometry,7};
inline constexpr Field material{Row::material,0},opacity{Row::material,1},red{Row::material,2},green{Row::material,3},blue{Row::material,4},tint{Row::material,5},colorField{Row::material,6},fieldMix{Row::material,7};
inline constexpr Field action{Row::input,0},enabled{Row::input,1},blocks{Row::input,2},shortcut{Row::input,3},draggable{Row::input,4},retainFocus{Row::input,5},dragPlane{Row::input,6};
inline constexpr Field offsetX{Row::motion,0},offsetY{Row::motion,1},offsetZ{Row::motion,2},scale{Row::motion,3},response{Row::motion,4},pressDepth{Row::motion,5},fitX{Row::motion,6},fitY{Row::motion,7};
inline constexpr Field anchorX{Row::layout,0},anchorY{Row::layout,1},padX{Row::layout,2},padY{Row::layout,3},layerDepth{Row::layout,4},layerResponse{Row::layout,5},parent{Row::layout,6},layoutKind{Row::layout,7};
inline constexpr Field caption{Row::content,0},fontSize{Row::content,1},align{Row::content,2},slot{Row::content,3},columns{Row::content,4},gapX{Row::content,5},gapY{Row::content,6},inset{Row::content,7};
inline constexpr Field group{Row::semantics,0},tags{Row::semantics,1},role{Row::semantics,2},rows{Row::semantics,3},pinned{Row::semantics,4},minZoom{Row::semantics,5},maxZoom{Row::semantics,6},materialDetail{Row::semantics,7};
}
inline float get(const Element& e,Field f){return e.at(f.row,f.column);}
inline Element& set(Element& e,Field f,float v){e.at(f.row,f.column)=v;return e;}
enum class Layout : uint32_t { free, related, row, column, grid };
enum class DragPlane : uint32_t { surface, xy, xz, yz };
inline constexpr int cyclePickKey=122;
enum class Role : uint32_t { none,panel,label,button,slider,textField,list,listItem,tree,treeItem,menu,menuItem,dialog };
struct Query {
 std::optional<uint32_t> group;
 std::optional<Role> role;
 uint32_t tagsAll=0,tagsAny=0;
 std::optional<bool> enabled;
};
struct Edit {Id id;Element value;};
struct Depth {uint32_t group;float offset;};
struct PointerState {
 Id active=0,released=0;
 float dx=0,dy=0,ratio=0;
 bool dragging=false;
 float dz=0;
};
struct Camera {float yaw=0,pitch=0,zoom=1;};
struct Slice {float minimum=-1600,maximum=1600;};
struct Views {Camera primary{};std::optional<Camera> secondary;float divider=.5f;Slice first{},second{};};
struct Shelf {uint32_t group;float lift=100,backgroundOpacity=.52f,response=14.f;};
struct FieldEdit {Id id;Field field;float value;};
struct Options {uint32_t theme=0; bool reducedMotion=false; Camera camera{}; bool showThemeSelector=true;};
struct Action {Id tensor;uint32_t code;};
struct Sample {float x,y,z,width,height,yaw,pitch,roll;};
class Scene {
 friend class Window;
 friend class DocumentView;
 std::vector<Element> tensors_;
 std::vector<std::string> text_;
 std::vector<color::Field> colors_;
 std::vector<vector::Pair> paths_;
 Options options_;
 void validate(const Element&)const;
 static void validateGraph(std::span<const Element>);
public:
 static constexpr std::size_t maxElements=128,maxText=128,maxTextBytes=384;
 explicit Scene(Options opts={}):options_(opts){}
 Id add(const Element&);
 Text text(std::string_view caption);
 color::FieldId colorField(const color::Field&);
 vector::PathId vectorPath(const vector::Path&);
 vector::PathId vectorMorph(const vector::Path& from,const vector::Path& to);
 [[nodiscard]] std::vector<Id> query(const Query&)const;
};
class TextEngine;
class Ime;
class Tape;
class DocumentView;
struct StyledRange;
struct Editing {Id tensor;std::size_t caret,anchor;std::string preedit;};
struct Choreography {float stagger=.04f,duration=.32f;};
class Window {
 friend class Tape;
 friend class DocumentView;
 Scene scene_;
 glass::Runtime runtime_;
 std::unique_ptr<TextEngine> text_;
 std::unique_ptr<Ime> ime_;
 bool consumed_=true;
 uint64_t frameNumber_=0;
 Id selection_=0;
 std::optional<Action> announcedAction_;
 Tape* tape_=nullptr;
 struct Arrangement {std::string name;std::vector<FieldEdit> fields;};
 std::vector<Arrangement> poses_;
 bool cycleRead_=true;
 struct Draft {Id id;Text resource;std::string before;std::size_t caret,anchor;std::string preedit;};
 std::optional<Draft> draft_;
 DocumentView* document_=nullptr;
 void setDocumentLine(Text,std::string_view,std::span<const StyledRange>,int,int,int,bool);
 void recordedWrite(std::size_t,std::span<const uint32_t>);
 void sendCaption(Text,std::string_view);
 void nativeText();
 void refreshDraft();
 void sendAll(std::span<const Element>);
 Id checkId(Id)const;
public:
 Window(glass::Config,Scene);
 ~Window();
 [[nodiscard]] const Element& authored(Id)const;
 void write(Id,const Element&);
 void apply(std::span<const Edit>);
 [[nodiscard]] std::vector<Id> query(const Query&)const;
 std::size_t mutate(const Query&,const std::function<void(Id,Element&)>&);
 void arrangeDepth(const Query&,std::span<const Depth>,float response=14.f);
 void select(Id id);   // zero clears selection; stable across patches and views
 [[nodiscard]] Id selected()const;
 [[nodiscard]] Id focused();
 bool requestFocus(Id);
 bool requestAction(Id);
 [[nodiscard]] PointerState pointer();
 void setCaption(Text,std::string_view);
 void setColorField(color::FieldId,const color::Field&);
 [[nodiscard]] std::string_view caption(Text)const;
 void beginEdit(Id);
 void insertText(std::string_view);
 void backspace();
 void deleteForward();
 void caretMove(int direction,bool extend=false);
 void selectText(std::size_t anchor,std::size_t caret);
 void setPreedit(std::string_view);
 void commitPreedit(std::string_view);
 [[nodiscard]] Editing editState() const;
 void copySelection(bool cut=false);
 void pasteClipboard();
 void finishEdit(bool commit=true);
 [[nodiscard]] Id editing()const;

 void setCamera(Camera);
 void setViews(const Views&);
 void setFocusShelf(std::optional<Shelf>);
 [[nodiscard]] Id takeCycle();
 void defineArrangement(std::string_view,std::span<const FieldEdit>);
 void playArrangement(std::string_view,float response=14.f);
 void playChoreography(std::string_view,Choreography={});
 void setFlat(bool);
 void setReducedMotion(bool);
 [[nodiscard]] bool reducedMotion();
 [[nodiscard]] uint64_t frameNumber()const noexcept{return frameNumber_;}
 void setModalGroup(std::optional<uint32_t>);
 [[nodiscard]] glass::Input lastInput()const;
 void fixedDelta(float);
 void recordTo(Tape* tape);
 bool frame(std::optional<glass::Input> input={},const std::filesystem::path& capture={});
 [[nodiscard]] bool closed()const;
 void resize(int,int);
 [[nodiscard]] std::optional<Action> takeAction();
 [[nodiscard]] Id hovered();
 [[nodiscard]] Sample solved(Id);
 [[nodiscard]] int validationErrors()const;
};
}
