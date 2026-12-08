#ifndef INC_SCH_H_
#define INC_SCH_H_

#include "main.h"

#define SCH_MAX_TASKS          40U
#define SCH_TICK_MS            10U
#define SCH_ERROR_REPORT_TICKS (60000U / SCH_TICK_MS) /* 1 minute */
#define NO_TASK_ID             0U

#define RETURN_ERROR  0U
#define RETURN_NORMAL 1U

#define ERROR_SCH_NONE                                  0U
#define ERROR_SCH_TOO_MANY_TASKS                        1U
#define ERROR_SCH_CANNOT_DELETE_TASK                    2U
#define ERROR_SCH_WAITING_FOR_SLAVE_TO_ACK              3U
#define ERROR_SCH_WAITING_FOR_START_COMMAND_FROM_MASTER 4U
#define ERROR_SCH_ONE_OR_MORE_SLAVES_DID_NOT_START      5U
#define ERROR_SCH_LOST_SLAVE                            6U
#define ERROR_SCH_CAN_BUS_ERROR                         7U
#define ERROR_I2C_WRITE_BYTE_AT24C64                    8U

typedef struct {
	void (*pTask)(void);       /* Pointer to the task function (void -> void) */
	uint32_t Period;           /* Repeat interval in ticks; 0 = one-shot */
	uint32_t RunAt;            /* Absolute tick of the next execution */
	uint32_t TaskID;           /* Stable unique ID returned by SCH_Add_Task */
} sTask;

extern volatile uint32_t g_current_ticks;
extern uint8_t Error_code_G;

/* Core scheduler API */
void SCH_Init(void);
void SCH_Update(void);
uint32_t SCH_Add_Task(void (*pFunction)(void), uint32_t DELAY, uint32_t PERIOD);
void SCH_Dispatch_Tasks(void);
uint8_t SCH_Delete_Task(uint32_t taskID);

/* Time, error status, and low-power helpers */
uint32_t SCH_Get_Time(void);
uint32_t get_time(void);
uint8_t SCH_Get_Error(void);
void SCH_Report_Status(void);
void SCH_Go_To_Sleep(void);

#endif /* INC_SCH_H_ */
