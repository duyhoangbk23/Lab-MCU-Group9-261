/*
 * global.c
 *
 *  Created on: Nov 27, 2025
 *      Author: ACER
 */

#include "global.h"

/* Bộ đệm vòng và cờ nhận dữ liệu từ ngắt UART */
uint8_t temp = 0;
uint8_t buffer[MAX_BUFFER_SIZE];
volatile uint8_t index_buffer = 0;
volatile uint8_t buffer_flag = 0;

/* Kết quả đầu ra của FSM phân tích lệnh */
uint8_t command_flag = 0;
uint8_t command_data = CMD_NONE;

/* Trạng thái 2 FSM và giá trị ADC đang giữ */
int status = IDLE;
int status_parser = PARSER_WAIT_START;
uint32_t ADC_value = 0;
