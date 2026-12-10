/*
 * fsm.c
 *
 *  Created on: Nov 27, 2025
 *      Author: ACER
 */
#include "fsm.h"
#include <stdio.h>
#include <string.h>

extern ADC_HandleTypeDef hadc1;
extern UART_HandleTypeDef huart2;

static uint32_t time_start = 0; //Lưu mốc thời gian bắt đầu chờ !OK# (ms)

//FSM 1: Command Parser - đọc từng byte mới từ ring buffer để tách lệnh !<LỆNH>#
void command_parser_fsm(void) {
	static uint8_t index_read = 0;          //Chỉ số đọc riêng của parser (không sửa index_buffer của ngắt)
	static char cmd_buf[MAX_BUFFER_SIZE];   //Chuỗi tạm lưu phần lệnh nằm giữa '!' và '#'
	static uint8_t cmd_index = 0;           //Độ dài hiện tại của chuỗi trong cmd_buf

	//Đọc hết các byte mới chưa xử lý trong bộ đệm vòng
	while (index_read != index_buffer) {
		uint8_t ch = buffer[index_read++];
		if (index_read >= MAX_BUFFER_SIZE) {
			index_read = 0;
		}

		switch (status_parser) {
		case PARSER_WAIT_START:
			if (ch == '!') { //Gặp '!' -> bắt đầu ghi nhận lệnh mới
				cmd_index = 0;
				status_parser = PARSER_READ_CMD;
			}
			break;

		case PARSER_READ_CMD:
			if (ch == '!') {
				//Gặp lại '!' giữa chừng (vd: !!RST# hoặc !abc!RST#) -> reset đọc lại từ đầu
				cmd_index = 0;
			} else if (ch == '#') {
				//Gặp '#' -> kết thúc chuỗi và kiểm tra lệnh hợp lệ
				cmd_buf[cmd_index] = '\0';
				if (strcmp(cmd_buf, "RST") == 0) {
					command_data = CMD_RST;
					command_flag = 1;
				} else if (strcmp(cmd_buf, "OK") == 0) {
					command_data = CMD_OK;
					command_flag = 1;
				}
				status_parser = PARSER_WAIT_START;
			} else if (ch == '\b' || ch == 0x7F) {

				//Gõ nhầm trên Terminal
				if (cmd_index > 0) {
					cmd_index--;
				}
			} else {
				//Lưu ký tự lệnh, chống tràn mảng nếu chuỗi quá dài mà thiếu '#'
				if (cmd_index < MAX_BUFFER_SIZE - 1) {
					cmd_buf[cmd_index++] = (char)ch;
				} else {
					cmd_index = 0;
					status_parser = PARSER_WAIT_START;
				}
			}
			break;

		default:
			cmd_index = 0;
			status_parser = PARSER_WAIT_START;
			break;
		}
	}
}

//FSM 2: UART Communication - gửi !ADC=...# và gửi lại mỗi 3s nếu chưa nhận !OK#
void uart_communiation_fsm(void) {
	char str_transmit[30];
	int len;

	switch (status) {
	case IDLE:
		if (command_flag == 1) {
			command_flag = 0;
			if (command_data == CMD_RST) {
				//Chỉ đọc và chốt giá trị ADC 1 lần tại đây để giữ nguyên nếu phải gửi lại
				ADC_value = HAL_ADC_GetValue(&hadc1);
				status = SEND_ADC;
			}
		}
		break;

	case SEND_ADC:
		//Đóng gói chuỗi !ADC=<giá_trị># và gửi qua USART2
		len = sprintf(str_transmit, "!ADC=%lu#\r\n", (unsigned long)ADC_value);
		HAL_UART_Transmit(&huart2, (uint8_t *)str_transmit, (uint16_t)len, 1000);
		time_start = HAL_GetTick(); //Bắt đầu tính thời gian chờ 3 giây
		status = WAIT_OK;
		break;

	case WAIT_OK:
		if (command_flag == 1) {
			command_flag = 0;
			if (command_data == CMD_OK) {
				status = IDLE; //Nhận đúng !OK# -> kết thúc phiên truyền
			}
		} else if (HAL_GetTick() - time_start >= 3000) {
			status = SEND_ADC; //Quá 3s chưa có !OK# -> quay lại gửi đúng ADC_value cũ
		}
		break;

	default:
		status = IDLE;
		break;
	}
}

