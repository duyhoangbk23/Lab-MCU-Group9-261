/* Cooperative scheduler with O(1) ISR update and deadline-sorted task queue. */
#include "sch.h"
#ifdef SCH_REPORT_ERRORS
#include <stdio.h>
#endif

/* Updated by the 10 ms timer ISR; all task-queue mutations run in main context. */
volatile uint32_t g_current_ticks = 0U;
uint8_t Error_code_G = ERROR_SCH_NONE;

static sTask SCH_tasks_G[SCH_MAX_TASKS];
static uint32_t SCH_task_count_G = 0U;
static uint32_t SCH_next_task_ID_G = 1U;
#ifdef SCH_REPORT_ERRORS
static uint8_t Last_error_code_G = ERROR_SCH_NONE;
static uint32_t Error_tick_count_G = 0U;
static uint32_t Last_error_report_tick_G = 0U;
#endif

/* Compare deadlines safely across 32-bit unsigned tick wrap-around. */
static int32_t SCH_Tick_Difference(uint32_t left, uint32_t right)
{
	return (int32_t)(left - right);
}

/* Keep active tasks ordered by next RunAt tick; equal deadlines preserve FIFO. */
static void SCH_Insert_Task(const sTask *newTask)
{
	uint32_t index = SCH_task_count_G;

	while (index > 0U &&
			SCH_Tick_Difference(newTask->RunAt,
					SCH_tasks_G[index - 1U].RunAt) < 0) {
		SCH_tasks_G[index] = SCH_tasks_G[index - 1U];
		index--;
	}

	SCH_tasks_G[index] = *newTask;
	SCH_task_count_G++;
}

/* Remove one task entry and shift remaining entries left to keep array compact. */
static void SCH_Remove_Task(uint32_t index)
{
	uint32_t next;

	for (next = index; next + 1U < SCH_task_count_G; next++) {
		SCH_tasks_G[next] = SCH_tasks_G[next + 1U];
	}
	SCH_task_count_G--;
	SCH_tasks_G[SCH_task_count_G].pTask = 0;
	SCH_tasks_G[SCH_task_count_G].Period = 0U;
	SCH_tasks_G[SCH_task_count_G].RunAt = 0U;
	SCH_tasks_G[SCH_task_count_G].TaskID = NO_TASK_ID;
}

/* Reset scheduler state before registering tasks and starting TIM2. */
void SCH_Init(void)
{
	uint32_t i;

	for (i = 0U; i < SCH_MAX_TASKS; i++) {
		SCH_tasks_G[i].pTask = 0;
		SCH_tasks_G[i].Period = 0U;
		SCH_tasks_G[i].RunAt = 0U;
		SCH_tasks_G[i].TaskID = NO_TASK_ID;
	}
	SCH_task_count_G = 0U;
	SCH_next_task_ID_G = 1U;
	g_current_ticks = 0U;
	Error_code_G = ERROR_SCH_NONE;
#ifdef SCH_REPORT_ERRORS
	Last_error_code_G = ERROR_SCH_NONE;
	Error_tick_count_G = 0U;
	Last_error_report_tick_G = 0U;
#endif
}

/* Register a periodic (PERIOD > 0) or one-shot (PERIOD == 0) task.
 * DELAY and PERIOD are specified in 10 ms ticks. */
uint32_t SCH_Add_Task(void (*pFunction)(void), uint32_t DELAY,
		uint32_t PERIOD)
{
	sTask newTask;

	if (pFunction == 0 || SCH_task_count_G >= SCH_MAX_TASKS) {
		Error_code_G = ERROR_SCH_TOO_MANY_TASKS;
		return NO_TASK_ID;
	}

	newTask.pTask = pFunction;
	newTask.Period = PERIOD;
	newTask.RunAt = g_current_ticks + DELAY;
	newTask.TaskID = SCH_next_task_ID_G++;
	if (SCH_next_task_ID_G == NO_TASK_ID) {
		SCH_next_task_ID_G = 1U;
	}

	SCH_Insert_Task(&newTask);
	return newTask.TaskID;
}

/* Called by TIM2 ISR once every 10 ms. Strictly O(1) with no loops/searches. */
void SCH_Update(void)
{
	g_current_ticks++;
}

/* Return elapsed scheduler time in milliseconds (10 ms resolution). */
uint32_t SCH_Get_Time(void)
{
	return g_current_ticks * SCH_TICK_MS;
}

/* Alias matching the Lab 4 demonstration specification. */
uint32_t get_time(void)
{
	return SCH_Get_Time();
}

/* Return the latest recorded scheduler error code. */
uint8_t SCH_Get_Error(void)
{
	return Error_code_G;
}

/* Delete a task by the stable TaskID returned by SCH_Add_Task. */
uint8_t SCH_Delete_Task(uint32_t taskID)
{
	uint32_t index;

	if (taskID == NO_TASK_ID) {
		Error_code_G = ERROR_SCH_CANNOT_DELETE_TASK;
		return RETURN_ERROR;
	}

	for (index = 0U; index < SCH_task_count_G; index++) {
		if (SCH_tasks_G[index].TaskID == taskID) {
			SCH_Remove_Task(index);
			return RETURN_NORMAL;
		}
	}

	Error_code_G = ERROR_SCH_CANNOT_DELETE_TASK;
	return RETURN_ERROR;
}

/* Dispatch all tasks whose scheduled deadline has arrived, in deadline order. */
void SCH_Dispatch_Tasks(void)
{
	while (SCH_task_count_G > 0U &&
			SCH_Tick_Difference(g_current_ticks, SCH_tasks_G[0].RunAt) >= 0) {
		sTask dueTask = SCH_tasks_G[0];
		SCH_Remove_Task(0U);

		/* Re-insert periodic task before invoking callback so a callback can
		 * safely delete itself or add other tasks. */
		if (dueTask.Period > 0U) {
			dueTask.RunAt += dueTask.Period;
			/* If execution was delayed past the next deadline, realign to avoid
			 * an infinite catch-up burst (CPU starvation). */
			if (SCH_Tick_Difference(g_current_ticks, dueTask.RunAt) >= 0) {
				dueTask.RunAt = g_current_ticks + dueTask.Period;
			}
			SCH_Insert_Task(&dueTask);
		}

		dueTask.pTask();
	}

	SCH_Report_Status();
	SCH_Go_To_Sleep();
}

#ifdef SCH_REPORT_ERRORS
static const char *SCH_Error_To_String(uint8_t errorCode)
{
	switch (errorCode) {
	case ERROR_SCH_TOO_MANY_TASKS:
		return "ERROR_SCH_TOO_MANY_TASKS";
	case ERROR_SCH_CANNOT_DELETE_TASK:
		return "ERROR_SCH_CANNOT_DELETE_TASK";
	case ERROR_SCH_WAITING_FOR_SLAVE_TO_ACK:
		return "ERROR_SCH_WAITING_FOR_SLAVE_TO_ACK";
	case ERROR_SCH_WAITING_FOR_START_COMMAND_FROM_MASTER:
		return "ERROR_SCH_WAITING_FOR_START_COMMAND_FROM_MASTER";
	case ERROR_SCH_ONE_OR_MORE_SLAVES_DID_NOT_START:
		return "ERROR_SCH_ONE_OR_MORE_SLAVES_DID_NOT_START";
	case ERROR_SCH_LOST_SLAVE:
		return "ERROR_SCH_LOST_SLAVE";
	case ERROR_SCH_CAN_BUS_ERROR:
		return "ERROR_SCH_CAN_BUS_ERROR";
	case ERROR_I2C_WRITE_BYTE_AT24C64:
		return "ERROR_I2C_WRITE_BYTE_AT24C64";
	default:
		return "ERROR_SCH_UNKNOWN";
	}
}
#endif

/* Report scheduler error transitions and auto-clear after 1 minute (Section 2.3.9). */
void SCH_Report_Status(void)
{
#ifdef SCH_REPORT_ERRORS
	/* ONLY APPLIES IF WE ARE REPORTING ERRORS */
	uint32_t now = g_current_ticks;

	/* Check for a new error code */
	if (Error_code_G != Last_error_code_G) {
#ifdef Error_port
		/* Negative logic on LEDs assumed */
		Error_port = (uint8_t)(255U - Error_code_G);
#endif
		Last_error_code_G = Error_code_G;
		Last_error_report_tick_G = now;

		if (Error_code_G != ERROR_SCH_NONE) {
			Error_tick_count_G = SCH_ERROR_REPORT_TICKS;
			printf("[%lu ms] SCH_ERROR (%u): %s\r\n",
					(unsigned long)SCH_Get_Time(),
					(unsigned int)Error_code_G,
					SCH_Error_To_String(Error_code_G));
		} else {
			Error_tick_count_G = 0U;
			printf("[%lu ms] SCH_ERROR cleared\r\n",
					(unsigned long)SCH_Get_Time());
		}
	} else if (Error_tick_count_G != 0U) {
		uint32_t elapsed = now - Last_error_report_tick_G;
		if (elapsed > 0U) {
			Last_error_report_tick_G = now;
			if (elapsed >= Error_tick_count_G) {
				Error_tick_count_G = 0U;
				Error_code_G = ERROR_SCH_NONE; /* Reset error code */
			} else {
				Error_tick_count_G -= elapsed;
			}
		}
	}
#endif
}

/* Optional low-power idle hook (Section 2.3.8).
 * Define SCH_ENABLE_SLEEP to enter Cortex-M3 Sleep mode (__WFI) between ticks. */
void SCH_Go_To_Sleep(void)
{
#ifdef SCH_ENABLE_SLEEP
	__WFI();
#endif
}
