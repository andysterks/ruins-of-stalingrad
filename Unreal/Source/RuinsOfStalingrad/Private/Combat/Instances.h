#pragma once
#include "CoreMinimal.h"
#include "Art/Form.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;

namespace Arsenal
{
// One shared render mesh per distinctive item. The transforms are in
// metres until Flush, with no actor, tick, replication or physics per limb.
struct FInstances
{
    UInstancedStaticMeshComponent* Component=nullptr;
    TArray<FTransform> World;
    bool Changed=false;
    void Init(AActor& owner,const Volga::Mesh& source,UMaterialInterface* material,int32 capacity,bool shadows=false);
    void Set(int32 index,const FTransform& transform);
    void Hide(int32 index);
    void Flush();
};
}
