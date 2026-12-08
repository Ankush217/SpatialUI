#pragma once

#include "SpatialUI/Tensor/Scene.hpp"
#include <array>
#include <compare>
#include <memory>

namespace spatialui::tensor {

enum class TextStyle : unsigned {
 plain=0, bold=1, italic=2, underline=4, monospace=8
};
constexpr TextStyle operator|(TextStyle a,TextStyle b){return TextStyle(unsigned(a)|unsigned(b));}

struct StyledRange {
 std::size_t begin=0,end=0;
 TextStyle style=TextStyle::plain;
 auto operator<=>(const StyledRange&)const=default;
};

// Document offsets are UTF-8 byte offsets on grapheme boundaries. Text and
// formatting belong to the document, not to the recycled visual line tensors.
class Document {
 struct Impl;
 std::unique_ptr<Impl> p_;
public:
 static constexpr std::size_t maxBytes=1u<<20,maxUndo=128;
 explicit Document(std::string_view initial={});
 ~Document();
 Document(const Document&)=delete;
 Document& operator=(const Document&)=delete;
 [[nodiscard]] std::string_view text()const;
 [[nodiscard]] std::span<const StyledRange> styles()const;
 [[nodiscard]] std::size_t caret()const,anchor()const;
 [[nodiscard]] std::pair<std::size_t,std::size_t> selection()const;
 [[nodiscard]] std::string_view selectedText()const;
 [[nodiscard]] TextStyle typingStyle()const;
 [[nodiscard]] uint64_t revision()const;
 [[nodiscard]] std::span<const std::size_t> boundaries()const;
 void select(std::size_t anchor,std::size_t caret);
 void insert(std::string_view);
 void erase(bool backward=true);
 void move(int direction,bool extend=false);
 void toggle(TextStyle style);
 bool undo();
 bool redo();
};

struct DocumentLine {
 std::size_t begin,end;
 bool placeholder=false;
 auto operator<=>(const DocumentLine&)const=default;
};

// Supply fixed viewport rows with unique caption assets. Any number of document
// lines are mapped to this pool; the same row tensors perform draw and picking.
class DocumentView {
 friend class Window;
 struct Impl;std::unique_ptr<Impl> p_;
 void input(unsigned code,std::string_view,bool preedit);
 bool ownsRow(Id)const;
public:
 DocumentView(Window&,Document&,std::span<const Id> visibleRows,float widthPx,float fontPx=18,std::size_t viewportLines=0);
 ~DocumentView();
 DocumentView(const DocumentView&)=delete;
 DocumentView& operator=(const DocumentView&)=delete;
 void focus();
 void blur();
 [[nodiscard]] bool focused()const;
 void setWidth(float widthPx);
 void scroll(int lines);
 void scrollBy(double lines);
 void tick(bool acceptWheel=true);
 [[nodiscard]] double scrollPosition()const noexcept;
 void refresh();
 bool handle(Action,bool extend=false);
 [[nodiscard]] std::size_t firstLine()const,lineCount()const;
 [[nodiscard]] std::span<const DocumentLine> lines()const;
 [[nodiscard]] std::string_view preedit()const;
};

}
