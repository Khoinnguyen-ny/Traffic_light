
// Thu vien dieu khien man hinh LCD hien thi thong so

#ifndef INC_LCD_H_
#define INC_LCD_H_


#include "main.h"
#include <stdint.h>

void lcd_init(void);
void lcd_clear(void);
void lcd_goto(int row, int col);                       // row: 0..1, col: 0..15
void lcd_str(const char *s);
void lcd_put_number(int row, int col, int value, int digits);  // căn phải, đệm khoảng trắng


#endif /* INC_LCD_H_ */