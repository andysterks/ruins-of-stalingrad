#pragma once
#include "CoreMinimal.h"

class ARuinsWalker;

// Presentation only. The walker owns the collision capsule and the look
// direction. Orbiting must never feed a camera rotation back to either one.
struct FMovementStudy
{
    static double StepLength(bool crouched,double speed);
    void Recenter();
    void ResetPose();
    void Update(ARuinsWalker& p,double dt);

    double Distance=352.,OrbitYaw=0.,OrbitPitch=0.;
    FVector Camera=FVector::ZeroVector;
    FRotator Angle=FRotator::ZeroRotator;
    float FOV=72.f;
    bool bExterior=false;

private:
    void Follow(const ARuinsWalker& p,double dt);
    void Animate(ARuinsWalker& p,double dt);
    struct FSole
    {
        FVector Contact=FVector::ZeroVector;
        double Elevation=0.;
        bool bFixed=false;
    } Sole[2];
    FVector Direction=FVector::ForwardVector;
    double Arm=0.,Crouch=0.,Prone=0.,Stride=0.,Flight=0.,Lift=0.;
    bool bFirst=true,bVisible=false;
};
