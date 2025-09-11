#include <pico/stdio.h>
#include "i2ckbd.h"
#include "debug.h"

static uint8_t i2c_inited = 0;

typedef struct{
    uint16_t pot_adc_values[8]; // raw adc values
    // absolute positions of the pots, 0..1023
    uint16_t pot_positions[4]; // absolute position 0..1023
    // pot states, BIT0: fwd, BIT1: bwd, BIT2: fast (not implemented)
    uint8_t pot_states[4]; // BIT0: fwd, BIT1: bwd, BIT2: fast
    // step sequencer buttons
    uint16_t d_btns; // BIT0-15: D1-D16, buttons e.g. for step sequencer
    uint16_t d_btns_long_press; // BIT0-15: D1-D16
    // function buttons
    uint8_t f_btns; // BIT0: F1, BIT1: F2, BIT2: F3, BIT3: F4, BIT4: F5
    uint8_t f_btns_long_press; // BIT0: F1, BIT1: F2, BIT2: F3, BIT3: F4, BIT4: F5
    // system control buttons
    // 0: rec, 1: play, 2: stop, 3: page up, 4: page down, 5: up cursor, 6: left cursor, 7: down cursor, 8: right cursor, 9: endless pot 1 (leftmost), 10: endless pot 2, 11: endless pot 3, 12: endless pot 4 (rightmost)
    uint16_t mcl_btns;
    // BIT0: MCL1, BIT1: MCL2, BIT2: MCL3, BIT3: MCL4, BIT4: MCL5, BIT5: MCL6, BIT6: MCL7, BIT7: MCL8, BIT8: MCL9, BIT9: MCL10, BIT10: MCL11, BIT11: MCL12
    uint16_t mcl_btns_long_press;
    // BIT0: MCL1, BIT1: MCL2, BIT2: MCL3, BIT3: MCL4, BIT4: MCL5, BIT5: MCL6, BIT6: MCL7, BIT7: MCL8, BIT8: MCL9, BIT9: MCL10, BIT10: MCL11, BIT11: MCL12
    uint32_t systicks; // timestamp
} ui_data_t;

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
    if (buff.mcl_btns_long_press & (1 << 9)) {
        if (!enter){
            enter = true;
            return 0x0A;
        }
    }else{
        enter = false;
    }

    // page up
    if (buff.mcl_btns & (1 << 3)){
        if (!page_up){
            page_up = true;
            return 0xb3;
        }
    }
    else{
        page_up = false;
    }

    // page down
    if (buff.mcl_btns & (1 << 4)){
        if (!page_down){
            page_down = true;
            return 0xb4;
        }
    }
    else{
        page_down = false;
    }

    static uint16_t last_pot_position = 0;
    // up
    if (last_pot_position > buff.pot_positions[0] + 20){
        last_pot_position = buff.pot_positions[0];
        return 0xb5;
    }
    // down
    if (last_pot_position < buff.pot_positions[0] - 20){
        last_pot_position = buff.pot_positions[0];
        return 0xb6;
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
