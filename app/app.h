/* SPDX-License-Identifier: MPL-2.0 */
/* PORXO, sobre fm1-base (Charles Vestal) */
#pragma once
#include <stdint.h>
#include "plat.h"
#define APP_NAME "PORXO"
#define APP_SPLASH_RGB RGB(238, 92, 40)
#define APP_BLOCK 256u
#define APP_TOUCH
#define APP_OVERLOAD
void app_overload(void);
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_TAPE_A, OBJ_TAPE_B, OBJ_NOBJ };       /* la cinta de l'estrofa i la de la tornada */
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u, 0xE5000u}
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
