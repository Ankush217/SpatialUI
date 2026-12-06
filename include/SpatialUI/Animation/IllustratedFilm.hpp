#pragma once

#include <filesystem>
#include <functional>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

namespace spatialui::animation {
struct Point { double x{}, y{}; };
struct Pose { double x{}, y{}, turn{}, sx{1}, sy{1}, alpha{1}; };
enum class Ease { hold, linear, smooth };
struct Key { double time, value; Ease incoming{Ease::smooth}; };
double sample(double time, std::initializer_list<Key> keys);
double cycle(double time, double hz);
std::string number(double);
class Canvas {
    std::string body_;
public:
    void layer(const Pose&, const std::function<void(Canvas&)>&);
    void art(std::string_view id, double x=0, double y=0);
    void path(std::string_view d, std::string_view fill, std::string_view stroke="none", double width=1);
    void oval(Point, double rx, double ry, std::string_view fill, std::string_view stroke="none", double width=1);
    void cable(Point start, Point control1, Point control2, Point end, std::string_view ink, double width);
    void caption(Point, std::string_view, double size, std::string_view ink);
    void bubble(Point topCenter, std::string_view first, std::string_view second={}, double width=236);
    const std::string& body() const { return body_; }
};
Point transform(const Pose&, Point);

class IllustratedFilm {
public:
    using Direction = std::function<void(Canvas&,double)>;
    IllustratedFilm(int width, int height, double seconds, const std::filesystem::path& symbols, Direction);
    std::string svg(double second) const;
    int play(int argc, char** argv, const char* title) const;
private:
    int w_, h_;
    double duration_;
    std::string symbols_;
    Direction direct_;
    void render(double, int, int, unsigned char* bgra) const;
};
}
