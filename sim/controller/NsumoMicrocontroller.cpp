#include "controller/NsumoMicrocontroller.h"

extern "C" {
#include "controller/main_function.h"
}

NsumoMicrocontroller::NsumoMicrocontroller(Microcontroller::VoltageLines &voltageLines) :
    CMicrocontroller(voltageLines, sim_main)
{
}
