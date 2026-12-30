#pragma once

#include "CoreMinimal.h"
class ARuinsWalker;

struct FSiteReview
{
    FSiteReview();
    void Advance(ARuinsWalker& Player,float Dt);

    int32 Frame=0,Index=0,Phase=0;
    int32 KeyFrame=0,Shots=0,Errors=0;
    bool bFilm=false,bWalk=false,bViews=false;
    double KeyTime=0.;
    double LastSecond=0.;
    double Elapsed=0., MinZ=1.e8,MaxZ=-1.e8;
    bool bLowSeen=false;
    FString Directory,Report;
    TArray<float> Samples;
    void Snapshot(const FString& Label);
    void Check(ARuinsWalker& P);
    void CheckRange(ARuinsWalker& P);
    void ReviewRange(ARuinsWalker& P);
    void Views(ARuinsWalker& P);
    void Tour(ARuinsWalker& P,float Dt);
    void Finish(ARuinsWalker& P);
};
