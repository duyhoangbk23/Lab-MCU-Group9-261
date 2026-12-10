/*
 * fsm.h
 *
 *  Created on: Nov 27, 2025
 *      Author: ACER
 */

#ifndef INC_FSM_H_
#define INC_FSM_H_

#include "global.h"

/* FSM 1: Tách lệnh !RST# và !OK# từ bộ đệm UART */
void command_parser_fsm(void);
/* FSM 2: Đọc ADC, gửi !ADC=...# và xử lý timeout 3s chờ !OK# */
void uart_communiation_fsm(void);

#endif /* INC_FSM_H_ */
