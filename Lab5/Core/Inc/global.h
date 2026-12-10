/*
 * global.h
 *
 *  Created on: Nov 27, 2025
 *      Author: ACER
 */

#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include "main.h"

#define MAX_BUFFER_SIZE   30 // Kích thước bộ đệm vòng nhận UART

/* Trạng thái FSM 1: phân tích lệnh */
#define PARSER_WAIT_START 0  // Chờ ký tự mở đầu '!'
#define PARSER_READ_CMD   1  // Đọc nội dung lệnh cho tới khi gặp '#'

/* Mã lệnh phân tích được (lưu vào command_data) */
#define CMD_NONE          0  // Chưa có lệnh hợp lệ
#define CMD_RST           1  // Lệnh !RST# (yêu cầu đọc và gửi ADC)
#define CMD_OK            2  // Lệnh !OK# (xác nhận đã nhận gói tin)

/* Trạng thái FSM 2: giao tiếp UART */
#define IDLE              0  // Trạng thái chờ lệnh !RST#
#define SEND_ADC          1  // Gửi chuỗi !ADC=...# và bắt đầu đếm 3s
#define WAIT_OK           2  // Chờ !OK#, nếu quá 3s thì gửi lại

extern uint8_t temp;                  // Lưu tạm 1 byte vừa nhận qua ngắt UART
extern uint8_t buffer[MAX_BUFFER_SIZE]; // Bộ đệm vòng chứa các ký tự UART nhận được
extern volatile uint8_t index_buffer; // Vị trí ghi tiếp theo trong buffer (dùng volatile vì thay đổi trong ngắt)
extern volatile uint8_t buffer_flag;  // Cờ báo có ký tự mới từ ngắt UART (volatile để main đọc đúng)

extern uint8_t command_flag;          // Cờ báo FSM 1 đã tách xong 1 lệnh hợp lệ
extern uint8_t command_data;          // Loại lệnh nhận được (CMD_RST hoặc CMD_OK)

extern int status;                    // Trạng thái hiện tại của FSM 2 (UART communication)
extern int status_parser;             // Trạng thái hiện tại của FSM 1 (Command parser)
extern uint32_t ADC_value;            // Giá trị ADC được chốt tại thời điểm nhận !RST#

#endif /* INC_GLOBAL_H_ */
