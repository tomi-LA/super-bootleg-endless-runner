#include <lcom/lcf.h>
#include <lcom/proj.h>

#include <stdint.h>
#include <stdbool.h>

#include "lib/devices/timer/timer.h"
#include "lib/devices/keyboard/keyboard.h"
#include "lib/devices/mouse/mouse.h"
#include "lib/devices/graphics/graphics.h"

#include "src/app_state.h"
#include "src/game/game.h"
#include "src/menu/menu.h"
#include "src/font/font.h"

#define PROJECT_VIDEO_MODE VBE_1024p_DC

int main(int argc, char *argv[]){
    lcf_set_language("EN-US");

    if (lcf_start(argc, argv)){
        return 1;
    }
    return lcf_cleanup();
}

/* Starts here */
int (proj_main_loop)(int argc, char *argv[]){
    (void) argc;
    (void) argv;

    /* We'll set up the frame buffer and switch to graphic mode */
    if (set_frame_buffer(PROJECT_VIDEO_MODE)){
        return 1;
    }
    if (set_graphic_mode(PROJECT_VIDEO_MODE)){
        vg_exit();
        return 1;
    }
    if (font_init()){
        vg_exit();
        return 1;
    }

    /* Preload game assets to speed up first start/restarts */
    game_load_assets();

    /* ----------------------------- */
    /*      Subscribe interrupts     */
    /* ----------------------------- */
    uint8_t timer_bit, kbd_bit, mouse_bit;

    if (timer_subscribe_int(&timer_bit)){
        vg_exit();
        return 1;
    }

    if (keyboard_subscribe_interrupts(&kbd_bit)){
        timer_unsubscribe_int();
        vg_exit();
        return 1;
    }

    if (mouse_subscribe_int(&mouse_bit)){
        keyboard_unsubscribe_interrupts();
        timer_unsubscribe_int();
        vg_exit();
        return 1;
    }

    if (mouse_enable_stream_data_reporting()){
        mouse_unsubscribe_int();
        keyboard_unsubscribe_interrupts();
        timer_unsubscribe_int();
        vg_exit();
        return 1;
    }

    uint32_t timer_irq = BIT(timer_bit);
    uint32_t kbd_irq = BIT(kbd_bit);
    uint32_t mouse_irq = BIT(mouse_bit);

    /* ----------------------------- */
    /*       App State Initiate      */
    /* ----------------------------- */
    app_state_t state      = STATE_MENU;
    app_state_t prev_state = STATE_MENU;
    menu_init();

    bool running = true;
    int ipc_status;
    message msg;

    /* ----------------------------- */
    /*             Loop              */
    /* ----------------------------- */
    while (running){
        if (driver_receive(ANY, &msg, &ipc_status)){
            continue;
        }
        if (!is_ipc_notify(ipc_status)){
            continue;
        }
        if (_ENDPOINT_P(msg.m_source) != HARDWARE){
            continue;
        }

        if (msg.m_notify.interrupts & kbd_irq){
            kbc_ih();

            switch(state){
                case STATE_MENU:
                    menu_on_key(scancode, &state);
                    break;
                case STATE_GAME:
                case STATE_PAUSE:
                case STATE_GAMEOVER:
                    game_on_key(scancode, &state);
                    break;
                default:
                    break;
            }
        }

        if (msg.m_notify.interrupts & mouse_irq){
            /* One IRQ12 == one byte in the (single-byte, shared) KBC output
               buffer. Read exactly that byte and clear it. This can never jam
               the buffer (we always consume the byte that triggered us) and
               never starves the renderer, so it's both correct and cheap. */
            mouse_ih();

            if (mouse_byte_ready() && mouse_build_packet(&mouse_pkt, mouse_get_byte())){
                switch(state){
                    case STATE_MENU:
                        menu_on_mouse(&mouse_pkt, &state);
                        break;
                    case STATE_PAUSE:
                    case STATE_GAMEOVER:
                        game_on_mouse(&mouse_pkt, &state);
                        break;
                    default:
                        break;
                }
            }
        }

        if (msg.m_notify.interrupts & timer_irq){
            timer_int_handler();

            if (state != prev_state){
                if (state == STATE_GAME && prev_state == STATE_MENU){
                    menu_destroy();
                    game_destroy();
                    game_init();
                }
                else if (state == STATE_MENU){
                    game_destroy();
                    menu_init();
                }
                prev_state = state;
            }

            switch(state){
                case STATE_MENU:
                    menu_on_tick(&state);
                    break;
                case STATE_GAME:
                case STATE_PAUSE:
                case STATE_GAMEOVER:
                    game_on_tick(&state);
                    break;
                case STATE_EXIT:
                    running = false;
                    break;
            }
        }
    }

    /* ----------------------------- */
    /*             Undo              */
    /* ----------------------------- */
    mouse_disable_stream_data_reporting();
    mouse_unsubscribe_int();
    keyboard_unsubscribe_interrupts();
    timer_unsubscribe_int();
    game_destroy();
    game_unload_assets();
    font_destroy();
    vg_exit();

    return 0;
}
