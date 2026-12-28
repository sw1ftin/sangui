#ifndef SANGUI_CONNECTIONS_H
#define SANGUI_CONNECTIONS_H
#include <stdint.h>
/* -1 hidden, 0 Wi-Fi, 1 Bluetooth. */
void sangui_shm_conn_enable(int kind);
void sangui_shm_conn_refresh(void);
void sangui_shm_conn_event(int kind);
uint32_t sangui_shm_conn_revision(void);
int sangui_shm_conn_status(void);
int sangui_shm_conn_count(void);
int sangui_shm_conn_discovering(void);
/* strength, connected, secured, actionable, battery, paired; optional observed device icon role (len >= 7). -1 unavailable. */
int sangui_shm_conn_row(int index,int32_t*out,uint64_t len);
/* Observed wired connection, primary flag, speed in Mbit/s, selected Wi-Fi primary flag; optional actual Wi-Fi radio state (len >= 5). */
int sangui_shm_conn_network(int32_t*out,uint64_t len);
int sangui_shm_conn_wired_label(uint8_t*out,uint64_t len);
int sangui_shm_conn_label(int index,uint8_t*out,uint64_t len);
/* 0 toggle selected connection; 1 explicit scan; 2 stop own discovery. */
int sangui_shm_conn_action(int index,int action,uint32_t revision);
#endif
