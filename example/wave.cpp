#include <graphGL/graphGL.hpp>
#include <array>
#include <cmath>

double G = 6.6743*(pow(10,(-11)));
double mass = 1.988416*(pow (10,30));
double massPosition[] = {0 ,0};
const double AU = 1.496e11;

float wave(std::array<float,2> pos, float time){
    return 3 * sin(0.25 * sqrt(pow(pos[0],2)+pow(pos[1],2)) - time);
}

int main(){
    //setBgColor(256.0f, 0.0f, 0.0f, 100.0f);
    setMeshColor(0.0f, 256.0f, 0.0f, 100.0f);
    visualize(wave, {-20,20}, {-20,20}, 150.0f, GRAPHGL_MESHTYPE_WIRE, false);
    return 0;
}
