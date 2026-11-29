#include "lcd.h"
#include "main.h"

extern I2C_HandleTypeDef hi2c1;

static uint16_t lcd_i2c_addr = (0x27 << 1);     // giá trị mặc định
#define LCD_I2C_ADDR  lcd_i2c_addr

// Dò địa chỉ PCF8574 (0x20..0x27) và PCF8574A (0x39..0x3F), bỏ qua 0x38 vì là DHT20
static void lcd_find_addr(void) {
    for (uint8_t a = 0x20; a <= 0x3F; a++) {
        if (a > 0x27 && a < 0x39) continue;
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(a << 1), 2, 10) == HAL_OK) {
            lcd_i2c_addr = (uint16_t)(a << 1);
            return;
        }
    }
}

// Ánh xạ chân PCF8574 -> LCD (kiểu module phổ biến)
#define LCD_RS   0x01   // P0
#define LCD_RW   0x02   // P1 (luôn 0 = ghi)
#define LCD_EN   0x04   // P2
#define LCD_BL   0x08   // P3: đèn nền



// Gửi 1 nibble (4 bit cao của 'nib'), tạo xung EN
static void lcd_write_nibble(uint8_t nib, uint8_t rs) {
    uint8_t d = (nib & 0xF0) | LCD_BL | rs;
    uint8_t b[2] = { (uint8_t)(d | LCD_EN), d };
    HAL_I2C_Master_Transmit(&hi2c1, LCD_I2C_ADDR, b, 2, 10);
}

// Gửi 1 byte = 2 nibble, gom 4 byte I2C vào 1 lần truyền cho nhanh
static void lcd_send(uint8_t val, uint8_t rs) {
    uint8_t hi = (val & 0xF0)        | LCD_BL | rs;
    uint8_t lo = ((val << 4) & 0xF0) | LCD_BL | rs;
    uint8_t b[4] = {
        (uint8_t)(hi | LCD_EN), hi,
        (uint8_t)(lo | LCD_EN), lo
    };
    HAL_I2C_Master_Transmit(&hi2c1, LCD_I2C_ADDR, b, 4, 10);
}

static void lcd_cmd(uint8_t cmd)   { lcd_send(cmd, 0);      }
static void lcd_data(uint8_t data) { lcd_send(data, LCD_RS); }

void lcd_init(void) {
	lcd_find_addr();
    HAL_Delay(50);                    // chờ LCD lên nguồn (chỉ dùng trước khi scheduler chạy)

    // Quy trình ép LCD vào chế độ 4-bit
    lcd_write_nibble(0x30, 0); HAL_Delay(5);
    lcd_write_nibble(0x30, 0); HAL_Delay(1);
    lcd_write_nibble(0x30, 0); HAL_Delay(1);
    lcd_write_nibble(0x20, 0); HAL_Delay(1);   // chuyển sang 4-bit

    lcd_cmd(0x28);                    // 4-bit, 2 dòng, font 5x8
    lcd_cmd(0x0C);                    // bật hiển thị, tắt con trỏ
    lcd_cmd(0x06);                    // con trỏ tự dịch phải
    lcd_clear();
}

void lcd_clear(void) {
    lcd_cmd(0x01);
    HAL_Delay(2);                     // lệnh clear cần ~1.6 ms
}

void lcd_goto(int row, int col) {
    uint8_t addr = (row == 0 ? 0x00 : 0x40) + (uint8_t)col;
    lcd_cmd(0x80 | addr);
}

void lcd_str(const char *s) {
    while (*s) lcd_data((uint8_t)*s++);
}

void lcd_put_number(int row, int col, int value, int digits) {
    char buf[8];
    if (value < 0) value = 0;
    if (digits > 7) digits = 7;

    for (int i = digits - 1; i >= 0; i--) {         // điền từ phải sang trái
        if (value > 0 || i == digits - 1) {
            buf[i] = '0' + (value % 10);
            value /= 10;
        } else {
            buf[i] = ' ';                            // đệm khoảng trắng bên trái
        }
    }
    buf[digits] = '\0';

    lcd_goto(row, col);
    lcd_str(buf);
}