#include "Combat/Instances.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace Arsenal
{
namespace
{
const FTransform Hidden(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector);
}

void FInstances::Init(AActor& owner,const Volga::Mesh& source,UMaterialInterface* material,int32 capacity,bool shadows)
{
    FMeshDescription data;
    FStaticMeshAttributes attributes(data);
    attributes.Register();
    auto positions=attributes.GetVertexPositions();
    auto normals=attributes.GetVertexInstanceNormals();
    auto colours=attributes.GetVertexInstanceColors();
    auto tangents=attributes.GetVertexInstanceTangents();
    auto signs=attributes.GetVertexInstanceBinormalSigns();
    auto uvs=attributes.GetVertexInstanceUVs();
    uvs.SetNumChannels(1);
    const FName slot(TEXT("Field"));
    const FPolygonGroupID group=data.CreatePolygonGroup();
    attributes.GetPolygonGroupMaterialSlotNames()[group]=slot;
    const int32 count=int32(source.vertices.size());
    data.ReserveNewVertices(count);
    data.ReserveNewVertexInstances(count);
    data.ReserveNewTriangles(int32(source.indices.size()/3));
    TArray<FVertexInstanceID> points;
    points.Reserve(count);
    for(const auto& v:source.vertices)
    {
        const FVertexID vertex=data.CreateVertex();
        positions[vertex]=FVector3f(v.x,v.y,v.z)*100.f;
        const FVertexInstanceID id=data.CreateVertexInstance(vertex);
        points.Add(id);
        const FVector3f n(v.nx,v.ny,v.nz);
        normals[id]=n;
        tangents[id]=(n^(FMath::Abs(n.Z)<.99f?FVector3f::UpVector:FVector3f::RightVector)).GetSafeNormal();
        signs[id]=1.f;
        uvs.Set(id,0,{v.u,v.v});
        const FColor srgb(uint8(v.color>>16),uint8(v.color>>8),uint8(v.color));
        // Fast static mesh build encodes its input into sRGB bytes. Our
        // procedural paint uses linear bytes, so match that vertex stream.
        const FColor paint=FLinearColor::FromSRGBColor(srgb).ToFColor(false);
        const FLinearColor c=FLinearColor::FromSRGBColor(paint);
        colours[id]=FVector4f(c.R,c.G,c.B,1.f);
    }
    for(size_t j=0;j<source.indices.size();j+=3)
    {
        const FVertexInstanceID face[]={points[source.indices[j]],points[source.indices[j+2]],points[source.indices[j+1]]};
        data.CreateTriangle(group,face);
    }
    Component=NewObject<UInstancedStaticMeshComponent>(&owner);
    Component->SetMobility(EComponentMobility::Movable);
    Component->SetCanEverAffectNavigation(false);
    Component->SetCastShadow(shadows);
    Component->SetGenerateOverlapEvents(false);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->bDisableCollision=true;
    auto* mesh=NewObject<UStaticMesh>(Component,NAME_None,RF_Transient);
    mesh->GetStaticMaterials().Add(FStaticMaterial(material,slot));
    UStaticMesh::FBuildMeshDescriptionsParams settings;
    settings.bFastBuild=true;
    settings.bMarkPackageDirty=false;
    settings.bCommitMeshDescription=false;
    if(!mesh->BuildFromMeshDescriptions({&data},settings))
    {
        UE_LOG(LogTemp,Error,TEXT("Could not build instanced field geometry"));
        Component=nullptr;
        return;
    }
    World.Init(Hidden,capacity);
    Component->SetStaticMesh(mesh);
    Component->AddInstances(World,false,false,false);
    Component->RegisterComponent();
}

void FInstances::Set(int32 index,const FTransform& transform)
{
    auto value=transform;
    value.ScaleTranslation(100.);
    World[index]=value;
    Changed=true;
}

void FInstances::Hide(int32 index)
{
    if(World[index].GetScale3D().IsZero()) return;
    World[index]=Hidden;
    Changed=true;
}

void FInstances::Flush()
{
    if(!Changed || !Component) return;
    Component->BatchUpdateInstancesTransforms(0,World,false,true,true);
    Changed=false;
}
}
