#include <array>
#include <string>
#ifndef _graph_h_
#define GRAPHGL_MESHTYPE_SOLID false
#define GRAPHGL_MESHTYPE_WIRE true
#define _graph_h_
void visualize(float (*zValues) (std::array<float, 2>, float t), std::array<float, 2> domain, std::array<float, 2> range, float prec, bool meshType, bool anim);
void setMeshColor(float r, float g, float b, float a);
void setBgColor(float r, float g, float b, float a);
#endif
