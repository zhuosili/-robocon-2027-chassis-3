#ifndef E8_LOG_H
#define E8_LOG_H

#include <stdbool.h>
#include <stdint.h>

#define E8_LINE_SIZE 64U

void E8Log_Init(uint32_t now);
void E8Log_Receive(const char *line, uint32_t received_ms);
void E8Log_Tick(uint32_t now);
void E8Log_DoneSent(uint32_t sent_ms);
bool E8Log_TakeDiscardTx(void);
bool E8Log_NextRecord(char line[E8_LINE_SIZE], bool *is_done);
bool E8Log_NextStatus(uint32_t now, bool tx_idle, char line[E8_LINE_SIZE]);

#endif
