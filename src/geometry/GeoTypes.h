#ifndef GEO_TYPES_H
#define GEO_TYPES_H
#include <cstdint>
#include <vector>
#include <cmath>

namespace vimcube::geometry {

    /*
        Class Name : Point4d
        Description : Point4d is constructed by three points and one additional value for homogeneous coordinate system
    */
    struct Point4d {
        float x;
        float y;
        float z;
        float w = 1;

        Point4d() = default;
        Point4d(float x, float y, float z) : x(x), y(y), z(z) {};
        Point4d(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {};
    };

    /*
        Class Name : Point3d
        Description : Point3d is constructed by three points.
    */
    struct Point3d {
        float x;
        float y;
        float z;

        Point3d() = default;
        Point3d(float x, float y, float z) : x(x), y(y), z(z) {};
    };

    /*
        Class Name : Point2d
        Description : Point2d is constructed by two points. This is used for 2D canvas drawing.
    */
    struct Point2d {
        float x;
        float y;

        Point2d() = default;
        Point2d(float x, float y) : x(x), y(y) {};
    };

    /*
        Class Name : PointCloud
        Description : PointCloud is a set of Point3d objects.
    */
    class PointCloud {
    private:
        std::vector<Point3d> ptCloud_;
    
    public:
        PointCloud() = default;
        PointCloud(const std::vector<Point3d>& ptCloud) : ptCloud_(ptCloud) {};
    };

    /*
        Class Name : Vector4d 
        Description : Vector4d is constructed by three points and one additional value for homogeneous coordinate system

    */
    struct Vector4d {
        float x;
        float y;
        float z;
        float w = 0;

        Vector4d() = default;
        Vector4d(float x, float y, float z) : x(x), y(y), z(z) {};
        Vector4d(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {};
        float getSize() const { return sqrt(pow(x, 2) + pow(y, 2) + pow(z, 2) + pow(w, 2)); }
    };

    /*
        Class Name : Vector3d 
        Description : Vector3d is constructed by three points.
    */
    struct Vector3d {
        float x;
        float y;
        float z;

        Vector3d() = default;
        Vector3d(float x, float y, float z) : x(x), y(y), z(z) {};
        float getSize() const { return sqrt(pow(x, 2) + pow(y, 2) + pow(z, 2)); }
        float getSizeSquared() const { return pow(x, 2) + pow(y, 2) + pow(z, 2); }
    };

    /*
        Class Name : Line3d 
        Description : Line3d has two points: start and end.
    */
    struct Line3d {
        Point3d start;
        Point3d end;

        Line3d() = default;
        Line3d(const Point3d& start, const Point3d& end) : start(start), end(end) {};
    };

    /*
        Class Name : PolyLine 
        Description : PolyLine has multiple segments.
    */
    struct PolyLine {
        std::vector<Point3d> segments;

        PolyLine() = default;
        PolyLine(const std::vector<Point3d>& segments) : segments(segments) {};
    };

    /*
        Class Name : Plane 
        Description : Plane is constructed by normal vector and distance from origin point. (Ax + By + Cz + D = 0)
    */
    struct Plane {
        Vector3d normal;
        float distance;

        Plane() = default;
        Plane(const Vector3d& normal) : normal(normal) {};
    };

    /*
        Class Name : Vertex 
        Description : Vertex is simply a point in Mesh.
    */
    struct Vertex {
        Point3d position;
        Vector3d normal;

        Vertex() = default;
        Vertex(const Point3d& position) : position(position), normal(Vector3d(0.0f, 0.0f, 0.0f)) {};
        Vertex(const Point3d& position, const Vector3d& normal) : position(position), normal(normal) {};
    };

    /*
        Class Name : Edge
        Description : Edge objects are lines in Mesh.
    */
    struct Edge {
        uint32_t v0;
        uint32_t v1;

        Edge() = default;
        Edge(uint32_t v0, uint32_t v1) : v0(v0), v1(v1) {};
    };

    /*
        Class Name : Face 
        Description : Face objects construct a Mesh. It consists of three indices.
    */
    struct Face {
        uint32_t v0;    // Vertex index
        uint32_t v1;
        uint32_t v2;

        Face() = default;
        Face(uint32_t v0, uint32_t v1, uint32_t v2) : v0(v0), v1(v1), v2(v2) {};
    };

    /*
        Class Name : Triangle 
        Description : It consists of three Point3d objects
    */
    struct Triangle {
        Point3d p0;
        Point3d p1;
        Point3d p2;

        Triangle() = default;
        Triangle(Point3d p0, Point3d p1, Point3d p2) : p0(p0), p1(p1), p2(p2) {};
    };

    /*
        Class Name : BoundingBox3d 
        Description : Bounding box of one Mesh object
    */
    struct BoundingBox3d {
        Point3d min;
        Point3d max;

        BoundingBox3d() = default;
        BoundingBox3d(Point3d min, Point3d max) : min(min), max(max) {};
        Point3d getCenter() const { return Point3d({(min.x + max.x) / 2.0f, (min.y + max.y) / 2.0f, (min.z + max.z) / 2.0f}); }
    };
}
#endif
