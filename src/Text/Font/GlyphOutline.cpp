#include "SpatialUI/Text/GlyphOutline.hpp"
#include <ft2build.h>
#include FT_GLYPH_H
#include FT_OUTLINE_H

namespace spatialui::text {

struct OutlineContext {
    GlyphOutline* outline;
};

static int moveTo(const FT_Vector* to, void* user) {
    auto* ctx = static_cast<OutlineContext*>(user);
    OutlinePoint p;
    p.x = static_cast<float>(to->x) / 64.0f;
    p.y = static_cast<float>(to->y) / 64.0f;
    p.type = OutlinePoint::Type::MoveTo;
    ctx->outline->points.push_back(p);
    return 0;
}

static int lineTo(const FT_Vector* to, void* user) {
    auto* ctx = static_cast<OutlineContext*>(user);
    OutlinePoint p;
    p.x = static_cast<float>(to->x) / 64.0f;
    p.y = static_cast<float>(to->y) / 64.0f;
    p.type = OutlinePoint::Type::LineTo;
    ctx->outline->points.push_back(p);
    return 0;
}

static int conicTo(const FT_Vector* control, const FT_Vector* to, void* user) {
    auto* ctx = static_cast<OutlineContext*>(user);
    OutlinePoint c;
    c.x = static_cast<float>(control->x) / 64.0f;
    c.y = static_cast<float>(control->y) / 64.0f;
    c.type = OutlinePoint::Type::Conic;
    ctx->outline->points.push_back(c);
    OutlinePoint p;
    p.x = static_cast<float>(to->x) / 64.0f;
    p.y = static_cast<float>(to->y) / 64.0f;
    p.type = OutlinePoint::Type::Conic;
    ctx->outline->points.push_back(p);
    return 0;
}

static int cubicTo(const FT_Vector* control1, const FT_Vector* control2, const FT_Vector* to, void* user) {
    auto* ctx = static_cast<OutlineContext*>(user);
    OutlinePoint c1;
    c1.x = static_cast<float>(control1->x) / 64.0f;
    c1.y = static_cast<float>(control1->y) / 64.0f;
    c1.type = OutlinePoint::Type::Cubic;
    ctx->outline->points.push_back(c1);
    OutlinePoint c2;
    c2.x = static_cast<float>(control2->x) / 64.0f;
    c2.y = static_cast<float>(control2->y) / 64.0f;
    c2.type = OutlinePoint::Type::Cubic;
    ctx->outline->points.push_back(c2);
    OutlinePoint p;
    p.x = static_cast<float>(to->x) / 64.0f;
    p.y = static_cast<float>(to->y) / 64.0f;
    p.type = OutlinePoint::Type::Cubic;
    ctx->outline->points.push_back(p);
    return 0;
}

static int contourEnd([[maybe_unused]] const FT_Vector* point, void* user) {
    auto* ctx = static_cast<OutlineContext*>(user);
    ctx->outline->contourEnds.push_back(
        static_cast<uint32_t>(ctx->outline->points.size()) - 1);
    return 0;
}

GlyphOutline extractOutline(FT_GlyphSlot slot) {
    GlyphOutline outline;
    if (!slot->outline.n_points) {
        outline.hasOutline = false;
        return outline;
    }

    FT_Outline_Funcs funcs{
        moveTo,
        lineTo,
        conicTo,
        cubicTo,
        0, 0
    };

    OutlineContext ctx{&outline};
    FT_Outline_Decompose(const_cast<FT_Outline*>(&slot->outline), &funcs, &ctx);
    outline.hasOutline = !outline.points.empty();
    return outline;
}

} // namespace spatialui::text
