#include <pico/stdio.h>
#include "i2ckbd.h"
#include "debug.h"

static uint8_t i2c_inited = 0;

typedef struct{
    uint16_t pot_adc_values[8]; // raw adc values
    uint16_t pot_positions[4]; // absolute position 0..1023
    uint8_t pot_states[4]; // BIT0: fwd, BIT1: bwd, BIT2: fast
    // 16-bit
    uint16_t d_btns; // BIT0-15: D1-D16
    uint16_t d_btns_long_press; // BIT0-15: D1-D16
    // function buttons are (0: F1, 1: F2, 2: POT1 (left), 3: POT2, 4: POT3, 5: POT4 (right))
    // 6-bit
    uint8_t f_btns;
    uint8_t f_btns_long_press;
    // mcl buttons are (0: MCL_LEFT, 1: MCL_DOWN, 2: MCL_RIGHT, 3: MCL_UP, 4: MCL_A, 5: MCL_B, 6: MCL_X, 7: MCL_Y, 8: MCL_P, 9: MCL_R, 10: MCL_S1, 11: MCL_S2)
    // 12-bit
    uint16_t mcl_btns;
    uint16_t mcl_btns_long_press;
    int16_t accelerometer[3];
    uint32_t systicks; // timestamp
} ui_data_t;

#define BTN_PG_UP buff.mcl_btns & (1 << 3)
#define BTN_PG_DOWN buff.mcl_btns & (1 << 1)
#define BTN_ENTER buff.f_btns_long_press & (1 << 2)

void reset_stm32(){
    // set output pin
    gpio_init(STM32RESET_PIN);
    gpio_set_dir(STM32RESET_PIN, GPIO_OUT);
    // reset the stm32
    gpio_put(STM32RESET_PIN, 0);
    sleep_ms(10);
    gpio_put(STM32RESET_PIN, 1);
    sleep_ms(50);
}

void init_i2c_kbd() {
    reset_stm32();
    gpio_set_function(I2C_KBD_SCL, GPIO_FUNC_I2C);
    gpio_set_function(I2C_KBD_SDA, GPIO_FUNC_I2C);
    i2c_init(I2C_KBD_MOD, I2C_KBD_SPEED);
    gpio_pull_up(I2C_KBD_SCL);
    gpio_pull_up(I2C_KBD_SDA);

    i2c_inited = 1;
}

void deinit_i2c_kbd(){
    i2c_deinit(I2C_KBD_MOD);
    i2c_inited = 0;
    gpio_deinit(I2C_KBD_SCL);
    gpio_deinit(I2C_KBD_SDA);
    reset_stm32();
    gpio_deinit(STM32RESET_PIN);
}

int read_i2c_kbd() {
    int retval;
    ui_data_t buff;
    static bool enter = false;
    static bool page_up = false;
    static bool page_down = false;

    if (i2c_inited == 0) return -1;

    retval = i2c_read_timeout_us(I2C_KBD_MOD, I2C_KBD_ADDR, (unsigned char *) &buff, sizeof(ui_data_t), false, 500000);
    if (retval == PICO_ERROR_GENERIC || retval == PICO_ERROR_TIMEOUT) {
        DEBUG_PRINT("I2C read err\n");
        return -1;
    }

    // enter
    if (BTN_ENTER) {
        if (!enter){
            enter = true;
            return 0x0A;
        }
    }else{
        enter = false;
    }

    // page up
    if (BTN_PG_UP){
        if (!page_up){
            page_up = true;
            return 0xb3;
        }
    }
    else{
        page_up = false;
    }

    // page down
    if (BTN_PG_DOWN){
        if (!page_down){
            page_down = true;
            return 0xb4;
        }
    }
    else{
        page_down = false;
    }

    static uint16_t last_pot_position = 0;
    // Calculate circular difference
    int16_t diff = (int16_t)(buff.pot_positions[0] - last_pot_position);
    if (diff > 512) diff -= 1024;
    else if (diff < -512) diff += 1024;
    // up (increasing, including wrap)
    if (diff > 20) {
        last_pot_position = buff.pot_positions[0];
        return 0xb6;
    }
    // down (decreasing, including wrap)
    if (diff < -20) {
        last_pot_position = buff.pot_positions[0];
        return 0xb5;
    }


    return -1;
}

int read_battery() {
    return -1; // we don't have battery on this board

    int retval;
    uint16_t buff = 0;
    unsigned char msg[2];
    msg[0] = 0x0b;

    if (i2c_inited == 0) return -1;

    retval = i2c_write_timeout_us(I2C_KBD_MOD, I2C_KBD_ADDR, msg, 1, false, 500000);
    if (retval == PICO_ERROR_GENERIC || retval == PICO_ERROR_TIMEOUT) {
        DEBUG_PRINT("Batt I2C write err\n");
        return -1;
    }
    sleep_ms(16);
    retval = i2c_read_timeout_us(I2C_KBD_MOD, I2C_KBD_ADDR, (unsigned char *) &buff, 2, false, 500000);
    if (retval == PICO_ERROR_GENERIC || retval == PICO_ERROR_TIMEOUT) {
        DEBUG_PRINT("Batt I2C read err\n");
        return -1;
    }

    if (buff != 0) {
        return buff;
    }
    return -1;
}
