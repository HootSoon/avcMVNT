#include "pidController.hh"
#include <algorithm>

/*
    10/31/2026 - HR
    1. Modified integral portion to normalize min and max output (devide by k_i)
    2. Modified derivative portion to take derivative of velocity directly not error

    12/24/2026 - HR
    Added comments
*/



/*
 P: Proportional
 I: Integral
 D: Derivative

 The 3 components make up the pretty much spring dampner system to control
 a ouput value. By changing these 3 components we can create an oscillating system
 or a smooth control.
*/
pidController::pidController(float p, float i, float d){
    k_p = p;
    k_i = i;
    k_d = d;
    
}

// This sets the target point
void pidController::setPoint(float newSetPoint){


    // Reset integral when reversing direction
    if(newSetPoint * setpoint < 0.0f){
        integral = 0.0f;
    }
    
    setpoint = newSetPoint;
}

void pidController::reset(){
    integral = 0.0f;
    error = 0.0f;
    prevValue = 0.0f;
}

/*
Feeding the function the current value and change in time from last calculation
it will calculate the output in order to control whatever to reach the target.
*/ 
float pidController::calculate(float value, float deltaT){
    float output = 0.0;
    if(deltaT <= 0.0f || (setpoint > -0.05f && setpoint < 0.05f)) { 
        integral = 0.0f;
        prevValue = 0.0f;
        error = 0.0f;
        return 0.0f; 
    } // this stops an explosion of the algorithm
    
    error = setpoint - value;
    
    integral += (error * deltaT);
    integral = std::clamp(integral, MIN_OUTPUT/k_i, MAX_OUTPUT/k_i);
    
    deriv = -(value - prevValue) / deltaT;
    prevValue = value;

    output = (error * k_p) + (integral * k_i) + (deriv * k_d);
    
    if(setpoint > 0.0f){
        output += STATIC_FORWARD;
    }
    else if(setpoint < 0.0f){
        output -= STATIC_FORWARD;
    }

    
    return std::clamp(output, MIN_OUTPUT, MAX_OUTPUT); // makes sure output is within the max boundaries
}