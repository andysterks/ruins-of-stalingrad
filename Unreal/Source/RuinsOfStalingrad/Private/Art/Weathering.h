#pragma once
#include "Art/Works.h"
namespace Volga
{
// Authored after the large architecture. Keep incidental objects inside
// wall footprints or below the sole. Solid cover needs a matching Mass.
class Weathering
{
    Works& w;
    Mesh& m;
    Random r;
    void Poster(Vec p,Vec out,double width,int motif=0);
    void Ash(Vec p,double radius,double shortAxis,double yaw,Color ground,bool small=false);
    void Sheets(Vec p,double radius,int n,double weight=1.);
    void Rainmark(Vec p,Vec normal,double width,double height,Color color,int count=10);
    void Scab(Vec p,Vec normal,double rw,double rh,Color base);
    void Cloth(Vec origin,Vec normal,double width,double fall,Color c,int n=9);
    void Apartments();
    void Elevator();
    void Quay();
    void Terminus();
    void Shelter(int team);
public:
    explicit Weathering(Works& site)
        :w(site),m(site.main),r{274001u+uint32_t(site.district)*61u}{}
    void Dress();
};
}
