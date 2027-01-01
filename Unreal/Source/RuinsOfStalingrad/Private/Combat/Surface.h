#pragma once

#include "CoreMinimal.h"
#include "Art/Form.h"

// The walking mesh deliberately seals railings and smooths staircases.
// Fire and impacts need the visible ironwork and the space between it.
// All query lengths, local and world, are in metres.
namespace Arsenal
{
struct FContact
{
    double Distance;
    FVector Normal=FVector::UpVector;
    uint32 Colour=0;
    int32 Target=-1,Part=-1;
};

class FSurface
{
    struct FPanel
    {
        FVector3f A, U, V;
        uint32 Colour;
    };
    struct FNode
    {
        FVector3f Low,High;
        int32 First,Count;
    };
    TArray<FPanel> Panels;
    TArray<FNode> Cells;
    TArray<TSharedPtr<const FSurface>> Layers;
    int32 SharedPanels=0;
    int32 Partition(int32 begin,int32 end);
    bool Visit(int32 cell,FVector3f start,FVector3f dir,FVector3f inverse,FContact& hit) const;
    void Nearest(int32 cell,FVector3f p,float& limitSquared,FVector3f& closest) const;
public:
    void Build(const Volga::Mesh& geometry);
    // Destruction snapshots share immutable triangle trees with unchanged regions.
    void Include(const TSharedPtr<const FSurface>& Layer);
    // The supplied direction may be transformed into a scaled bone's basis.
    // Do not normalize it again. Its parameter is still distance in world space.
    bool Trace(FVector start,FVector direction,FContact& hit) const;
    bool Clear(FVector a,FVector b,double margin=.004) const;
    bool PushOut(FVector& p,double radius,FVector& normal) const;
    int32 Count() const { return Panels.Num()+SharedPanels; }
};
}
