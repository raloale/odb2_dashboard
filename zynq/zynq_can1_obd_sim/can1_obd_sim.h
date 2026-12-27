#ifndef CAN1_OBD_SIM_H
#define CAN1_OBD_SIM_H
/* Call from an existing FreeRTOS task, never concurrently with another CAN1 owner. */
int CAN1_OBD_SimulatorTest(void);
#endif
