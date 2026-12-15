#pragma once
#include "Solar.hpp"
#include <memory>

namespace solar {
struct Playback {
    int speed=100, spin=100;
    bool guides=true, low=false;
    double orbitTime=0, spinTime=0;

    // Integrate the clocks so changing a rate never teleports a planet.
    void advance(double dt) {
        double seconds=dt*speed/100.;
        orbitTime+=seconds;
        spinTime+=seconds*spin/100.;
    }
    void rewind(){orbitTime=spinTime=0;}
};

class Scene {
    Textures maps;
    std::unique_ptr<View> view;
    bool low=false;
public:
    explicit Scene(const std::string& path): maps(path) {}
    void render(P* pixels,int size,const Playback& state) {
        if(!view || view->n!=size || low!=state.low || view->guides!=state.guides){
            low=state.low;
            view=std::make_unique<View>(maps,size,state.guides,low?30:39,low?-11:-17);
        }
        view->frame(pixels,state.orbitTime,state.spinTime);
    }
};
}
