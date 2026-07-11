/**
 * @file    menu.h
 * @brief   Parameter-edit menu with name-flash and idle-alternation.
 */

#ifndef MENU_H
#define MENU_H

void menu_init(void);
void menu_run(void);
void menu_enter(void);
void menu_exit(void);

unsigned char menu_is_active(void);

/* Parameter accessors — used by welder module */
unsigned int  menu_get_preweld(void);
unsigned int  menu_get_delay(void);
unsigned int  menu_get_weld(void);

#endif /* MENU_H */
